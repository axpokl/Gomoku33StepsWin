#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <limits.h>

#define BS 15
#define CELLS 225
#define WORDS 4
#define MAGIC "G33STB2"
#define VERSION 2
#define KEY_BUF 16384
#define PATH_BUF 8192
#define SIDE_B 0
#define SIDE_W 1
#define MATE_BASE 30001
#define MATE_STAR 10000

#pragma pack(push, 1)
typedef struct {
    char magic[8];
    int version;
    int node_count;
    int edge_count;
    int root;
    int max_ply;
    int max_total_ply;
    int node_record_size;
    int edge_record_size;
    int reserved[6];
} TreeHdr;

typedef struct {
    uint64_t black[WORDS];
    uint64_t white[WORDS];
    int old_id;
    int source_index;
    int source_line;
    int parent;
    int move;
    int child_edges;
    int transpose_in;
    unsigned short ply;
    unsigned char side;
    unsigned char label;
    unsigned char bound;
    unsigned char terminal;
    int value;
    int depth;
    int duplicate_of;
    int canonical_of;
    int selected_child;
    int proof_size;
    int proof_fail_code;
    unsigned char proof_state;
    unsigned char proof_via_sym;
    unsigned char keep;
    unsigned char reserved0;
    int mate_steps;
    int total_ply_before;
    int total_ply_node;
} NodeDisk;

typedef struct {
    int old_edge_id;
    int parent;
    int child;
    int old_parent;
    int old_child;
    int move;
    unsigned char transpose;
    unsigned char reserved[3];
} EdgeDisk;
#pragma pack(pop)

typedef struct {
    int parent;
    int child;
    int move;
    unsigned char transpose;
    int old_edge_id;
    int old_parent;
    int old_child;
} EdgeOut;

static TreeHdr in_hdr;
static NodeDisk *nodes = NULL;
static EdgeDisk *edges = NULL;
static int node_n = 0, edge_n = 0, root_id = -1;
static int *exact_next = NULL, *sym_next = NULL;
static int *exact_rep = NULL, *sym_rep = NULL, *pu_id_of = NULL, *rep_old_of_pu = NULL;
static int *pu_exact_count = NULL, *pu_sym_count = NULL;
static uint64_t (*canon_b)[WORDS] = NULL, (*canon_w)[WORDS] = NULL;
static char **paths = NULL;
static unsigned char *path_state = NULL;
static EdgeOut *out_edges = NULL;
static int out_edge_n = 0, out_edge_cap = 0;
static int *new_child_edges = NULL, *new_transpose_in = NULL;

static void die(const char *s) { fprintf(stderr, "error: %s\n", s); exit(1); }
static void *xmalloc(size_t n) { void *p = malloc(n ? n : 1); if (!p) die("out of memory"); return p; }
static void *xcalloc(size_t n, size_t s) { void *p = calloc(n ? n : 1, s ? s : 1); if (!p) die("out of memory"); return p; }
static void *xrealloc(void *p, size_t n) { void *q = realloc(p, n ? n : 1); if (!q) die("out of memory"); return q; }
static int npow2(int x) { int p = 1; while (p < x && p < 0x40000000) p <<= 1; return p; }
static void copy_mask(uint64_t d[WORDS], const uint64_t s[WORDS]) { int i; for (i = 0; i < WORDS; i++) d[i] = s[i]; }
static int same_mask(const uint64_t a[WORDS], const uint64_t b[WORDS]) { int i; for (i = 0; i < WORDS; i++) if (a[i] != b[i]) return 0; return 1; }
static int has_bit(const uint64_t m[WORDS], int p) { return (int)((m[p >> 6] >> (p & 63)) & 1ULL); }
static void set_bit(uint64_t m[WORDS], int p) { m[p >> 6] |= (1ULL << (p & 63)); }
static void zero_mask(uint64_t m[WORDS]) { int i; for (i = 0; i < WORDS; i++) m[i] = 0; }

static int mate_steps_from_value(int value)
{
    int a = value < 0 ? -value : value;
    if (a <= MATE_STAR) return -1;
    return MATE_BASE - a;
}

static int total_before(int ply, int value)
{
    int m = mate_steps_from_value(value);
    if (m < 0) return -1;
    return (ply - 1) + m;
}

static uint64_t hash_pos(const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{
    int i;
    uint64_t h = 1469598103934665603ULL;
    for (i = 0; i < WORDS; i++) {
        h ^= b[i]; h *= 1099511628211ULL;
        h ^= w[i]; h *= 1099511628211ULL;
    }
    h ^= (uint64_t)side;
    h *= 1099511628211ULL;
    return h;
}

static int same_pos_node(int i, const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{
    return nodes[i].side == (unsigned char)side && same_mask(nodes[i].black, b) && same_mask(nodes[i].white, w);
}

static int same_pos_canon(int i, const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{
    return nodes[i].side == (unsigned char)side && same_mask(canon_b[i], b) && same_mask(canon_w[i], w);
}

static void pos_to_coord(int p, char *out)
{
    int r = p / BS, c = p % BS;
    out[0] = (char)('a' + c);
    if (r + 1 >= 10) {
        out[1] = (char)('0' + (r + 1) / 10);
        out[2] = (char)('0' + (r + 1) % 10);
        out[3] = 0;
    } else {
        out[1] = (char)('0' + (r + 1));
        out[2] = 0;
    }
}

static const char *side_s(int s) { return s == SIDE_B ? "b" : "w"; }
static const char *label_s(int x)
{
    if (x == 2) return "w";
    if (x == 3) return "l";
    if (x == 1) return "null";
    if (x == 4) return "other";
    return "none";
}
static const char *bound_s(int x)
{
    if (x == 1) return "exact";
    if (x == 2) return "lower";
    if (x == 3) return "upper";
    return "none";
}
static const char *term_s(int x)
{
    if (x == 1) return "black5";
    if (x == 2) return "white5";
    if (x == 3) return "both5";
    return "none";
}

static void append_trunc(char *out, size_t cap, const char *s)
{
    size_t n = strlen(out);
    if (n + 1 >= cap) return;
    while (*s && n + 1 < cap) out[n++] = *s++;
    out[n] = 0;
}

static void coord_list_from_mask(const uint64_t m[WORDS], char *out, size_t cap)
{
    int p;
    char c[16];
    out[0] = 0;
    for (p = 0; p < CELLS; p++) if (has_bit(m, p)) {
        pos_to_coord(p, c);
        append_trunc(out, cap, c);
    }
}

static void key_from_masks(const uint64_t b[WORDS], const uint64_t w[WORDS], int side, char *out, size_t cap)
{
    char bs[KEY_BUF], ws[KEY_BUF];
    coord_list_from_mask(b, bs, sizeof(bs));
    coord_list_from_mask(w, ws, sizeof(ws));
    out[0] = 0;
    append_trunc(out, cap, "f-15-15-");
    append_trunc(out, cap, bs);
    append_trunc(out, cap, "-");
    append_trunc(out, cap, ws);
    append_trunc(out, cap, "-");
    append_trunc(out, cap, side == SIDE_B ? "b" : "w");
}

static int sym_pos(int t, int p)
{
    int r = p / BS, c = p % BS, nr = r, nc = c;
    switch (t) {
        case 0: nr = r; nc = c; break;
        case 1: nr = c; nc = BS - 1 - r; break;
        case 2: nr = BS - 1 - r; nc = BS - 1 - c; break;
        case 3: nr = BS - 1 - c; nc = r; break;
        case 4: nr = r; nc = BS - 1 - c; break;
        case 5: nr = BS - 1 - r; nc = c; break;
        case 6: nr = c; nc = r; break;
        case 7: nr = BS - 1 - c; nc = BS - 1 - r; break;
    }
    return nr * BS + nc;
}

static void transform_mask(const uint64_t srcm[WORDS], uint64_t dstm[WORDS], int t)
{
    int p;
    zero_mask(dstm);
    for (p = 0; p < CELLS; p++) if (has_bit(srcm, p)) set_bit(dstm, sym_pos(t, p));
}

static void canonical_masks(const uint64_t b[WORDS], const uint64_t w[WORDS], int side, uint64_t ob[WORDS], uint64_t ow[WORDS])
{
    int t;
    char k[KEY_BUF], best[KEY_BUF];
    uint64_t tb[WORDS], tw[WORDS], bb[WORDS], bw[WORDS];
    best[0] = 0;
    zero_mask(bb); zero_mask(bw);
    for (t = 0; t < 8; t++) {
        transform_mask(b, tb, t);
        transform_mask(w, tw, t);
        key_from_masks(tb, tw, side, k, sizeof(k));
        if (t == 0 || strcmp(k, best) < 0) {
            strncpy(best, k, sizeof(best) - 1);
            best[sizeof(best) - 1] = 0;
            copy_mask(bb, tb);
            copy_mask(bw, tw);
        }
    }
    copy_mask(ob, bb);
    copy_mask(ow, bw);
}

static void load_tree(const char *fn)
{
    FILE *fp = fopen(fn, "rb");
    int i;
    if (!fp) die("cannot open input tree");
    if (fread(&in_hdr, sizeof(in_hdr), 1, fp) != 1) die("cannot read tree header");
    if (memcmp(in_hdr.magic, MAGIC, 7) != 0 || in_hdr.version != VERSION) die("unsupported tree format/version");
    if (in_hdr.node_record_size != (int)sizeof(NodeDisk) || in_hdr.edge_record_size != (int)sizeof(EdgeDisk)) die("tree record size mismatch");
    node_n = in_hdr.node_count;
    edge_n = in_hdr.edge_count;
    root_id = in_hdr.root;
    if (node_n <= 0 || edge_n < 0 || root_id < 0 || root_id >= node_n) die("bad tree header counts");
    nodes = (NodeDisk *)xmalloc(sizeof(NodeDisk) * (size_t)node_n);
    edges = (EdgeDisk *)xmalloc(sizeof(EdgeDisk) * (size_t)edge_n);
    if (fread(nodes, sizeof(NodeDisk), (size_t)node_n, fp) != (size_t)node_n) die("cannot read tree nodes");
    if (fread(edges, sizeof(EdgeDisk), (size_t)edge_n, fp) != (size_t)edge_n) die("cannot read tree edges");
    fclose(fp);
    for (i = 0; i < edge_n; i++) {
        if (edges[i].parent < 0 || edges[i].parent >= node_n || edges[i].child < 0 || edges[i].child >= node_n) die("bad edge endpoint");
    }
}

static char *dupstr(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *)xmalloc(n);
    memcpy(p, s, n);
    return p;
}

static const char *build_path(int id)
{
    char mv[16];
    char tmp[PATH_BUF];
    if (id < 0 || id >= node_n) return "";
    if (paths[id]) return paths[id];
    if (path_state[id] == 1) die("cycle while building paths");
    path_state[id] = 1;
    pos_to_coord(nodes[id].move, mv);
    if (nodes[id].parent >= 0 && nodes[id].parent < node_n) {
        const char *pp = build_path(nodes[id].parent);
        if (pp[0]) snprintf(tmp, sizeof(tmp), "%s %s", pp, mv);
        else snprintf(tmp, sizeof(tmp), "%s", mv);
    } else {
        snprintf(tmp, sizeof(tmp), "%s", mv);
    }
    paths[id] = dupstr(tmp);
    path_state[id] = 2;
    return paths[id];
}

static int classify_nodes(int *out_exact_classes, int *out_sym_classes)
{
    int i, cur, bucket, exact_classes = 0, sym_classes = 0;
    int hash_sz = npow2(node_n * 2 + 1024);
    int *exact_hash = (int *)xmalloc(sizeof(int) * (size_t)hash_sz);
    int *sym_hash = (int *)xmalloc(sizeof(int) * (size_t)hash_sz);
    for (i = 0; i < hash_sz; i++) { exact_hash[i] = -1; sym_hash[i] = -1; }
    exact_next = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    sym_next = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    exact_rep = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    sym_rep = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    pu_id_of = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    canon_b = (uint64_t (*)[WORDS])xmalloc(sizeof(uint64_t[WORDS]) * (size_t)node_n);
    canon_w = (uint64_t (*)[WORDS])xmalloc(sizeof(uint64_t[WORDS]) * (size_t)node_n);
    for (i = 0; i < node_n; i++) {
        exact_next[i] = sym_next[i] = -1;
        exact_rep[i] = sym_rep[i] = -1;
        pu_id_of[i] = -1;
    }
    for (i = 0; i < node_n; i++) {
        uint64_t h = hash_pos(nodes[i].black, nodes[i].white, nodes[i].side);
        bucket = (int)(h & (uint64_t)(hash_sz - 1));
        for (cur = exact_hash[bucket]; cur >= 0; cur = exact_next[cur]) {
            if (same_pos_node(cur, nodes[i].black, nodes[i].white, nodes[i].side)) break;
        }
        if (cur >= 0) exact_rep[i] = exact_rep[cur];
        else {
            exact_rep[i] = i;
            exact_next[i] = exact_hash[bucket];
            exact_hash[bucket] = i;
            exact_classes++;
        }
        canonical_masks(nodes[i].black, nodes[i].white, nodes[i].side, canon_b[i], canon_w[i]);
        h = hash_pos(canon_b[i], canon_w[i], nodes[i].side);
        bucket = (int)(h & (uint64_t)(hash_sz - 1));
        for (cur = sym_hash[bucket]; cur >= 0; cur = sym_next[cur]) {
            if (same_pos_canon(cur, canon_b[i], canon_w[i], nodes[i].side)) break;
        }
        if (cur >= 0) sym_rep[i] = sym_rep[cur];
        else {
            sym_rep[i] = i;
            sym_next[i] = sym_hash[bucket];
            sym_hash[bucket] = i;
            sym_classes++;
        }
    }
    free(exact_hash);
    free(sym_hash);
    *out_exact_classes = exact_classes;
    *out_sym_classes = sym_classes;
    return sym_classes;
}

static void assign_pu_ids(int pu_n)
{
    int i, k = 0;
    rep_old_of_pu = (int *)xmalloc(sizeof(int) * (size_t)pu_n);
    pu_exact_count = (int *)xcalloc((size_t)pu_n, sizeof(int));
    pu_sym_count = (int *)xcalloc((size_t)pu_n, sizeof(int));
    for (i = 0; i < node_n; i++) {
        if (sym_rep[i] == i) {
            pu_id_of[i] = k;
            rep_old_of_pu[k] = i;
            k++;
        }
    }
    for (i = 0; i < node_n; i++) {
        int pu = pu_id_of[sym_rep[i]];
        pu_id_of[i] = pu;
        pu_sym_count[pu]++;
        if (exact_rep[i] == i) pu_exact_count[pu]++;
    }
}

static void add_out_edge(int p, int c, int move, unsigned char transpose, int old_edge_id, int old_parent, int old_child)
{
    int i;
    if (p < 0 || c < 0 || p == c) return;
    for (i = 0; i < out_edge_n; i++) {
        if (out_edges[i].parent == p && out_edges[i].child == c) return;
    }
    if (out_edge_n >= out_edge_cap) {
        out_edge_cap = out_edge_cap ? out_edge_cap * 2 : 1024;
        out_edges = (EdgeOut *)xrealloc(out_edges, sizeof(EdgeOut) * (size_t)out_edge_cap);
    }
    out_edges[out_edge_n].parent = p;
    out_edges[out_edge_n].child = c;
    out_edges[out_edge_n].move = move;
    out_edges[out_edge_n].transpose = transpose;
    out_edges[out_edge_n].old_edge_id = old_edge_id;
    out_edges[out_edge_n].old_parent = old_parent;
    out_edges[out_edge_n].old_child = old_child;
    out_edge_n++;
}

static void build_edges(void)
{
    int i;
    for (i = 0; i < edge_n; i++) {
        int p = pu_id_of[edges[i].parent];
        int c = pu_id_of[edges[i].child];
        add_out_edge(p, c, edges[i].move, edges[i].transpose, i, edges[i].parent, edges[i].child);
    }
}

static int find_fallback_parent(int pu)
{
    int i;
    for (i = 0; i < out_edge_n; i++) if (out_edges[i].child == pu) return out_edges[i].parent;
    return -1;
}

static void compute_edge_degrees(int pu_n)
{
    int i;
    new_child_edges = (int *)xcalloc((size_t)pu_n, sizeof(int));
    new_transpose_in = (int *)xcalloc((size_t)pu_n, sizeof(int));
    for (i = 0; i < out_edge_n; i++) {
        new_child_edges[out_edges[i].parent]++;
        if (out_edges[i].transpose) new_transpose_in[out_edges[i].child]++;
    }
}

static void write_tree_out(const char *fn, int pu_n)
{
    FILE *fp = fopen(fn, "wb");
    TreeHdr h;
    int i;
    if (!fp) die("cannot write proof_pu.tree");
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, MAGIC, 7);
    h.version = VERSION;
    h.node_count = pu_n;
    h.edge_count = out_edge_n;
    h.root = pu_id_of[root_id];
    h.max_ply = in_hdr.max_ply;
    h.max_total_ply = in_hdr.max_total_ply;
    h.node_record_size = (int)sizeof(NodeDisk);
    h.edge_record_size = (int)sizeof(EdgeDisk);
    fwrite(&h, sizeof(h), 1, fp);
    for (i = 0; i < pu_n; i++) {
        int rep = rep_old_of_pu[i];
        NodeDisk d = nodes[rep];
        int old_parent = nodes[rep].parent;
        d.old_id = rep;
        d.parent = (old_parent >= 0) ? pu_id_of[old_parent] : -1;
        if (d.parent == i) d.parent = find_fallback_parent(i);
        if (i == h.root) d.parent = -1;
        d.child_edges = new_child_edges[i];
        d.transpose_in = new_transpose_in[i];
        d.duplicate_of = -1;
        d.canonical_of = i;
        d.selected_child = (nodes[rep].selected_child >= 0 && nodes[rep].selected_child < node_n) ? pu_id_of[nodes[rep].selected_child] : -1;
        if (d.selected_child == i) d.selected_child = -1;
        d.mate_steps = mate_steps_from_value(d.value);
        d.total_ply_before = total_before(d.ply, d.value);
        d.total_ply_node = d.mate_steps < 0 ? -1 : d.ply + d.mate_steps;
        fwrite(&d, sizeof(d), 1, fp);
    }
    for (i = 0; i < out_edge_n; i++) {
        EdgeDisk d;
        memset(&d, 0, sizeof(d));
        d.old_edge_id = out_edges[i].old_edge_id;
        d.parent = out_edges[i].parent;
        d.child = out_edges[i].child;
        d.old_parent = out_edges[i].old_parent;
        d.old_child = out_edges[i].old_child;
        d.move = out_edges[i].move;
        d.transpose = out_edges[i].transpose;
        fwrite(&d, sizeof(d), 1, fp);
    }
    fclose(fp);
}

static void csvq(FILE *fp, const char *s)
{
    const char *p;
    fputc('"', fp);
    for (p = s ? s : ""; *p; p++) {
        if (*p == '"') fputc('"', fp);
        fputc(*p, fp);
    }
    fputc('"', fp);
}

static void write_nodes_csv(const char *fn, int pu_n)
{
    FILE *fp = fopen(fn, "wb");
    int i;
    if (!fp) die("cannot write proof_pu.csv");
    fprintf(fp, "pu_id,rep_old_node_id,parent,move,ply,side,path,key,canonical_key,label,value,depth,bound,terminal,child_edges,transpose_in,mate_steps,total_ply_before,total_ply_node,proof_state,selected_child,proof_size,proof_fail_code,proof_via_sym,merged_exact_classes,merged_sym_nodes\n");
    for (i = 0; i < pu_n; i++) {
        int rep = rep_old_of_pu[i];
        NodeDisk *n = &nodes[rep];
        char mv[16], key[KEY_BUF], ckey[KEY_BUF];
        int parent = n->parent >= 0 ? pu_id_of[n->parent] : -1;
        int selected = n->selected_child >= 0 && n->selected_child < node_n ? pu_id_of[n->selected_child] : -1;
        if (parent == i) parent = find_fallback_parent(i);
        if (i == pu_id_of[root_id]) parent = -1;
        if (selected == i) selected = -1;
        pos_to_coord(n->move, mv);
        key_from_masks(n->black, n->white, n->side, key, sizeof(key));
        key_from_masks(canon_b[rep], canon_w[rep], n->side, ckey, sizeof(ckey));
        fprintf(fp, "%d,%d,%d,%s,%u,%s,", i, rep, parent, mv, (unsigned)n->ply, side_s(n->side));
        csvq(fp, build_path(rep));
        fprintf(fp, ","); csvq(fp, key);
        fprintf(fp, ","); csvq(fp, ckey);
        fprintf(fp, ",%s,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                label_s(n->label), n->value, n->depth, bound_s(n->bound), term_s(n->terminal),
                new_child_edges[i], new_transpose_in[i], mate_steps_from_value(n->value), total_before(n->ply, n->value),
                mate_steps_from_value(n->value) < 0 ? -1 : n->ply + mate_steps_from_value(n->value),
                n->proof_state, selected, n->proof_size, n->proof_fail_code, n->proof_via_sym,
                pu_exact_count[i], pu_sym_count[i]);
    }
    fclose(fp);
}

static void write_edges_csv(const char *fn)
{
    FILE *fp = fopen(fn, "wb");
    int i;
    if (!fp) die("cannot write proof_pu_edges.csv");
    fprintf(fp, "proof_pu_edge_id,parent,child,move,parent_path,child_path,parent_total,child_total,child_label,child_value,old_edge_id,old_parent,old_child\n");
    for (i = 0; i < out_edge_n; i++) {
        int p = out_edges[i].parent, c = out_edges[i].child;
        int rp = rep_old_of_pu[p], rc = rep_old_of_pu[c];
        char mv[16];
        pos_to_coord(out_edges[i].move, mv);
        fprintf(fp, "%d,%d,%d,%s,", i, p, c, mv);
        csvq(fp, build_path(rp));
        fprintf(fp, ","); csvq(fp, build_path(rc));
        fprintf(fp, ",%d,%d,%s,%d,%d,%d,%d\n", total_before(nodes[rp].ply, nodes[rp].value),
                total_before(nodes[rc].ply, nodes[rc].value), label_s(nodes[rc].label), nodes[rc].value,
                out_edges[i].old_edge_id, out_edges[i].old_parent, out_edges[i].old_child);
    }
    fclose(fp);
}

static void write_map_csv(const char *fn)
{
    FILE *fp = fopen(fn, "wb");
    int i;
    if (!fp) die("cannot write proof_pu_map.csv");
    fprintf(fp, "old_node_id,proof_pu_id,duplicate_kind,exact_rep_old_node_id,sym_rep_old_node_id,old_path,rep_path,old_key,old_canonical_key\n");
    for (i = 0; i < node_n; i++) {
        char key[KEY_BUF], ckey[KEY_BUF];
        const char *kind = "rep";
        int rep = sym_rep[i];
        if (i != exact_rep[i]) kind = "exact_duplicate";
        else if (i != sym_rep[i]) kind = "symmetry_duplicate";
        key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, key, sizeof(key));
        key_from_masks(canon_b[i], canon_w[i], nodes[i].side, ckey, sizeof(ckey));
        fprintf(fp, "%d,%d,%s,%d,%d,", i, pu_id_of[i], kind, exact_rep[i], sym_rep[i]);
        csvq(fp, build_path(i));
        fprintf(fp, ","); csvq(fp, build_path(rep));
        fprintf(fp, ","); csvq(fp, key);
        fprintf(fp, ","); csvq(fp, ckey);
        fprintf(fp, "\n");
    }
    fclose(fp);
}

static void write_summary(const char *fn, int exact_classes, int sym_classes, int pu_n, int input_edges)
{
    FILE *fp = fopen(fn, "wb");
    if (!fp) die("cannot write summary_proof_pu.txt");
    fprintf(fp, "proof_pu_input_tree=proof.tree\n");
    fprintf(fp, "proof_pu_input_nodes=%d\n", node_n);
    fprintf(fp, "proof_pu_input_edges=%d\n", input_edges);
    fprintf(fp, "proof_pu_exact_position_classes=%d\n", exact_classes);
    fprintf(fp, "proof_pu_exact_duplicate_nodes=%d\n", node_n - exact_classes);
    fprintf(fp, "proof_pu_symmetry_position_classes=%d\n", sym_classes);
    fprintf(fp, "proof_pu_symmetry_duplicate_nodes=%d\n", node_n - sym_classes);
    fprintf(fp, "proof_pu_symmetry_only_duplicate_classes=%d\n", exact_classes - sym_classes);
    fprintf(fp, "proof_pu_output_nodes=%d\n", pu_n);
    fprintf(fp, "proof_pu_output_edges=%d\n", out_edge_n);
    fprintf(fp, "proof_pu_removed_nodes=%d\n", node_n - pu_n);
    fprintf(fp, "proof_pu_removed_edges=%d\n", input_edges - out_edge_n);
    fprintf(fp, "proof_pu_root_old_node=%d\n", root_id);
    fprintf(fp, "proof_pu_root_new_node=%d\n", pu_id_of[root_id]);
    fprintf(fp, "proof_pu_rule=merge_nodes_with_identical_black_white_side; then_merge_8way_symmetry_canonical_black_white_side\n");
    fprintf(fp, "proof_pu_outputs=proof_pu.tree proof_pu.csv proof_pu_edges.csv proof_pu_map.csv summary_proof_pu.txt\n");
    fclose(fp);
}

int main(int argc, char **argv)
{
    const char *in = "proof.tree";
    int exact_classes, sym_classes, pu_n, i;
    if (argc >= 2) in = argv[1];
    load_tree(in);
    paths = (char **)xcalloc((size_t)node_n, sizeof(char *));
    path_state = (unsigned char *)xcalloc((size_t)node_n, sizeof(unsigned char));
    for (i = 0; i < node_n; i++) build_path(i);
    pu_n = classify_nodes(&exact_classes, &sym_classes);
    assign_pu_ids(pu_n);
    build_edges();
    compute_edge_degrees(pu_n);
    write_tree_out("proof_pu.tree", pu_n);
    write_nodes_csv("proof_pu.csv", pu_n);
    write_edges_csv("proof_pu_edges.csv");
    write_map_csv("proof_pu_map.csv");
    write_summary("summary_proof_pu.txt", exact_classes, sym_classes, pu_n, edge_n);
    fprintf(stderr, "proof_pu done: input_nodes=%d exact_classes=%d sym_classes=%d output_nodes=%d input_edges=%d output_edges=%d\n",
            node_n, exact_classes, sym_classes, pu_n, edge_n, out_edge_n);
    return 0;
}
