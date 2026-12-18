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
/* v58: default compression uses a grouped-default node.
   At a W node, L defenses are grouped by the symmetry/canonical position after
   omitting the white defense and playing the selected black reply.  The largest
   group becomes one * default branch.  All L defenses in that group are removed
   at this layer; their descendant defenses are not discarded.  Instead, the
   black node after * represents the whole selected source group and expands the
   union of their later children.  Therefore paths such as h8 h12 g7 do not
   remain beside h8 * g7, but later nonmatching descendants are still kept below
   h8 * g7.  Each output path contains at most one star (*). */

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
static void clear_bit(uint64_t m[WORDS], int p) { if (p >= 0 && p < CELLS) m[p >> 6] &= ~(1ULL << (p & 63)); }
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
    if (p == -1) { strcpy(out, "*"); return; }
    if (p == -2) { strcpy(out, "@"); return; }
    if (p < 0) { strcpy(out, "?"); return; }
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

typedef struct { int p, c, m; } DEdge;
typedef struct { int n, e; DEdge *ed; int *rep; int *off; int *adj; const char *name; } DGraph;
typedef struct { int p, l, w, wm, bm, g; uint64_t sig; uint64_t kb[WORDS], kw[WORDS]; int side; } DBranch;
typedef struct { uint64_t kb[WORDS], kw[WORDS]; int side, cnt, rep; } DGroup;

static const char *mvstr(int mv, char b[16]) { pos_to_coord(mv, b); return b; }
static int drep(const DGraph *g, int x) { return (x >= 0 && x < g->n) ? (g->rep ? g->rep[x] : x) : -1; }
static int dlabel(const DGraph *g, int x) { int r = drep(g, x); return r >= 0 ? nodes[r].label : 0; }
static int dtotal(const DGraph *g, int x) { int r = drep(g, x); return r >= 0 ? total_before(nodes[r].ply, nodes[r].value) : -1; }
static const char *dpath(const DGraph *g, int x) { int r = drep(g, x); return r >= 0 ? build_path(r) : ""; }

static void dgraph_adj(DGraph *g)
{
    int i, *cur;
    g->off = (int *)xcalloc((size_t)g->n + 1, sizeof(int));
    for (i = 0; i < g->e; i++) if (g->ed[i].p >= 0 && g->ed[i].p < g->n) g->off[g->ed[i].p + 1]++;
    for (i = 1; i <= g->n; i++) g->off[i] += g->off[i - 1];
    g->adj = (int *)xmalloc(sizeof(int) * (size_t)(g->e ? g->e : 1));
    cur = (int *)xmalloc(sizeof(int) * (size_t)g->n);
    memcpy(cur, g->off, sizeof(int) * (size_t)g->n);
    for (i = 0; i < g->e; i++) if (g->ed[i].p >= 0 && g->ed[i].p < g->n) g->adj[cur[g->ed[i].p]++] = i;
    free(cur);
}

static DGraph make_dgraph_original(void)
{
    int i; DGraph g; memset(&g, 0, sizeof(g));
    g.name = "proof"; g.n = node_n; g.e = edge_n; g.ed = (DEdge *)xmalloc(sizeof(DEdge) * (size_t)(g.e ? g.e : 1));
    for (i = 0; i < edge_n; i++) { g.ed[i].p = edges[i].parent; g.ed[i].c = edges[i].child; g.ed[i].m = edges[i].move; }
    dgraph_adj(&g); return g;
}

static DGraph make_dgraph_pu(int pu_n)
{
    int i; DGraph g; memset(&g, 0, sizeof(g));
    g.name = "proof_pu"; g.n = pu_n; g.e = out_edge_n; g.rep = rep_old_of_pu; g.ed = (DEdge *)xmalloc(sizeof(DEdge) * (size_t)(g.e ? g.e : 1));
    for (i = 0; i < out_edge_n; i++) { g.ed[i].p = out_edges[i].parent; g.ed[i].c = out_edges[i].child; g.ed[i].m = out_edges[i].move; }
    dgraph_adj(&g); return g;
}

static void free_dgraph(DGraph *g) { free(g->ed); free(g->off); free(g->adj); memset(g, 0, sizeof(*g)); }

static int choose_d_w_child(const DGraph *g, int l)
{
    int k, best = -1, bt = INT_MAX, bs = INT_MAX;
    for (k = g->off[l]; k < g->off[l + 1]; k++) {
        int c = g->ed[g->adj[k]].c, r = drep(g, c), t, ps;
        if (dlabel(g, c) != 2) continue;
        t = dtotal(g, c); ps = r >= 0 ? nodes[r].proof_size : INT_MAX;
        if (best < 0 || t < bt || (t == bt && ps < bs) || (t == bt && ps == bs && c < best)) { best = c; bt = t; bs = ps; }
    }
    return best;
}

static int same_dgroup(const DGroup *g, const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{ return g->side == side && same_mask(g->kb, b) && same_mask(g->kw, w); }

static void default_key_mode(const DGraph *g, int parent_w, int black_move, int child_w, int use_canonical, uint64_t kb[WORDS], uint64_t kw[WORDS], int *side)
{
    int pr = drep(g, parent_w), cr = drep(g, child_w);
    uint64_t b[WORDS], w[WORDS];
    if (pr < 0) { zero_mask(kb); zero_mask(kw); *side = SIDE_W; return; }
    copy_mask(b, nodes[pr].black);
    copy_mask(w, nodes[pr].white);
    if (black_move >= 0 && black_move < CELLS) set_bit(b, black_move);
    *side = cr >= 0 ? nodes[cr].side : SIDE_W;
    if (use_canonical) canonical_masks(b, w, *side, kb, kw);
    else { copy_mask(kb, b); copy_mask(kw, w); }
}

static int add_group(DGroup **grp, int *gn, int *gc, DBranch *br, int bi)
{
    int i;
    for (i = 0; i < *gn; i++) if (same_dgroup(&(*grp)[i], br->kb, br->kw, br->side)) return i;
    if (*gn >= *gc) { *gc = *gc ? *gc * 2 : 8; *grp = (DGroup *)xrealloc(*grp, sizeof(DGroup) * (size_t)*gc); }
    copy_mask((*grp)[*gn].kb, br->kb); copy_mask((*grp)[*gn].kw, br->kw);
    (*grp)[*gn].side = br->side; (*grp)[*gn].cnt = 0; (*grp)[*gn].rep = bi;
    return (*gn)++;
}


static uint64_t mix64(uint64_t x)
{
    x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27; x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return x ? x : 0x9e3779b97f4a7c15ULL;
}

static int cmp_u64(const void *a, const void *b)
{
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return x < y ? -1 : (x > y ? 1 : 0);
}

typedef struct {
    const DGraph *g;
    uint64_t **memo;
    unsigned char **state;
} SigCtx;

static void sigctx_init(SigCtx *ctx, const DGraph *g)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->g = g;
    ctx->memo = (uint64_t **)xcalloc(CELLS + 1, sizeof(uint64_t *));
    ctx->state = (unsigned char **)xcalloc(CELLS + 1, sizeof(unsigned char *));
}

static void sigctx_free(SigCtx *ctx)
{
    int i;
    if (!ctx) return;
    for (i = 0; i <= CELLS; i++) { free(ctx->memo ? ctx->memo[i] : NULL); free(ctx->state ? ctx->state[i] : NULL); }
    free(ctx->memo); free(ctx->state); memset(ctx, 0, sizeof(*ctx));
}

static uint64_t subtree_sig_rec(SigCtx *ctx, int x, int ignore_white)
{
    const DGraph *g = ctx->g;
    int idx = (ignore_white >= 0 && ignore_white < CELLS) ? ignore_white : CELLS;
    int r, k, cn = 0, cc = 0;
    uint64_t b[WORDS], w[WORDS], cb[WORDS], cw[WORDS], h, *ch = NULL;
    if (x < 0 || x >= g->n) return 0x123456789abcdefULL;
    if (!ctx->memo[idx]) { ctx->memo[idx] = (uint64_t *)xcalloc((size_t)g->n, sizeof(uint64_t)); ctx->state[idx] = (unsigned char *)xcalloc((size_t)g->n, sizeof(unsigned char)); }
    if (ctx->state[idx][x] == 2) return ctx->memo[idx][x];
    if (ctx->state[idx][x] == 1) return mix64((uint64_t)x ^ 0xdeadbeefULL);
    ctx->state[idx][x] = 1;
    r = drep(g, x);
    if (r < 0) { ctx->memo[idx][x] = 0xfeedfaceULL; ctx->state[idx][x] = 2; return ctx->memo[idx][x]; }
    copy_mask(b, nodes[r].black);
    copy_mask(w, nodes[r].white);
    clear_bit(w, ignore_white);
    canonical_masks(b, w, nodes[r].side, cb, cw);
    h = hash_pos(cb, cw, nodes[r].side);
    h ^= mix64((uint64_t)nodes[r].label + ((uint64_t)nodes[r].side << 8) + ((uint64_t)(nodes[r].terminal) << 16));
    for (k = g->off[x]; k < g->off[x + 1]; k++) {
        int c = g->ed[g->adj[k]].c;
        if (cn >= cc) { cc = cc ? cc * 2 : 8; ch = (uint64_t *)xrealloc(ch, sizeof(uint64_t) * (size_t)cc); }
        ch[cn++] = subtree_sig_rec(ctx, c, ignore_white);
    }
    if (cn > 1) qsort(ch, (size_t)cn, sizeof(uint64_t), cmp_u64);
    h ^= mix64((uint64_t)cn + 0x100000001b3ULL);
    for (k = 0; k < cn; k++) h = mix64(h ^ (ch[k] + 0x9e3779b97f4a7c15ULL + ((uint64_t)k << 32)));
    free(ch);
    ctx->memo[idx][x] = h;
    ctx->state[idx][x] = 2;
    return h;
}

static uint64_t branch_subtree_sig(SigCtx *ctx, const DBranch *br)
{
    if (!br || br->w < 0) return 0;
    return subtree_sig_rec(ctx, br->w, br->wm);
}

static int child_proof_size(const DGraph *g, int x);

static void write_def_for_graph(const DGraph *g, const char *prefix, int use_canonical)
{
    char f1[256], f2[256], f3[256]; FILE *rules, *branches, *sum;
    long long wnodes = 0, wwithl = 0, wdef = 0, wall = 0, ltot = 0, lcov = 0, lex = 0, lnw = 0, lshare = 0;
    int wid, rid = 0, bid = 0;
    SigCtx sigctx;
    sigctx_init(&sigctx, g);
    snprintf(f1, sizeof(f1), "%s.csv", prefix); snprintf(f2, sizeof(f2), "%s_edges.csv", prefix); snprintf(f3, sizeof(f3), "summary_%s.txt", prefix);
    rules = fopen(f1, "wb"); branches = fopen(f2, "wb"); sum = fopen(f3, "wb");
    if (!rules || !branches || !sum) die("cannot write default outputs");
    fprintf(rules, "rule_id,w_node,w_path,w_total,l_count,l_with_w,default_move,default_rep_l,default_rep_w,default_rep_l_path,default_rep_w_path,default_covered,shared_prefix_but_diverged,exception_count,coverage_ppm,rule_kind\n");
    fprintf(branches, "row_id,w_node,l_node,w_child,branch_kind,white_move,black_move,default_move,w_path,l_path,w_child_path,l_total,w_child_total,canonical_default_key,subtree_sig\n");
    for (wid = 0; wid < g->n; wid++) {
        DBranch *br = NULL; DGroup *gr = NULL; int bn = 0, bc = 0, gn = 0, gc = 0, k, best = -1, bestc = -1, bestrep = INT_MAX;
        if (dlabel(g, wid) != 2) continue;
        wnodes++;
        for (k = g->off[wid]; k < g->off[wid + 1]; k++) {
            int ei = g->adj[k], lid = g->ed[ei].c, lr = drep(g, lid); DBranch x;
            if (lr < 0 || nodes[lr].label != 3) continue;
            if (bn >= bc) { bc = bc ? bc * 2 : 8; br = (DBranch *)xrealloc(br, sizeof(DBranch) * (size_t)bc); }
            memset(&x, 0, sizeof(x)); x.l = lid; x.wm = g->ed[ei].m; x.w = choose_d_w_child(g, lid); x.bm = (x.w >= 0) ? nodes[drep(g, x.w)].move : -1; x.g = -1;
            if (x.w >= 0) { default_key_mode(g, wid, x.bm, x.w, use_canonical, x.kb, x.kw, &x.side); x.sig = branch_subtree_sig(&sigctx, &x); x.g = add_group(&gr, &gn, &gc, &x, bn); gr[x.g].cnt++; }
            br[bn++] = x;
        }
        if (!bn) { free(br); free(gr); continue; }
        wwithl++; ltot += bn;
        for (k = 0; k < gn; k++) if (best < 0 || gr[k].cnt > bestc || (gr[k].cnt == bestc && gr[k].rep < bestrep)) { best = k; bestc = gr[k].cnt; bestrep = gr[k].rep; }
        if (best < 0) {
            lnw += bn;
            fprintf(rules, "%d,%d,", rid++, wid); csvq(rules, dpath(g, wid));
            fprintf(rules, ",%d,%d,0,,,-1,-1,,,0,0,%d,0,no_default\n", dtotal(g, wid), bn, bn);
        } else {
            int cover = 0, exc = 0, now = 0, shared = 0, repb = -1, rep_l, rep_w, minps = INT_MAX; char dm[16], key[KEY_BUF]; uint64_t repsig = 0;
            for (k = 0; k < bn; k++) if (br[k].g == best && br[k].w >= 0) {
                int ps = child_proof_size(g, br[k].w);
                if (repb < 0 || ps < minps || (ps == minps && br[k].w < br[repb].w)) { repb = k; minps = ps; }
            }
            if (repb < 0) { free(br); free(gr); continue; }
            repsig = br[repb].sig; rep_l = br[repb].l; rep_w = br[repb].w;
            for (k = 0; k < bn; k++) {
                if (br[k].w < 0) now++;
                else if (br[k].g == best && br[k].sig == repsig) cover++;
                else { if (br[k].g == best) shared++; exc++; }
            }
            wdef++; if (exc == 0 && now == 0) wall++; lcov += cover; lex += exc; lnw += now; lshare += shared;
            mvstr(br[repb].bm, dm); key_from_masks(gr[best].kb, gr[best].kw, gr[best].side, key, sizeof(key));
            fprintf(rules, "%d,%d,", rid++, wid); csvq(rules, dpath(g, wid));
            fprintf(rules, ",%d,%d,%d,%s,%d,%d,", dtotal(g, wid), bn, bn - now, dm, rep_l, rep_w);
            csvq(rules, dpath(g, rep_l)); fprintf(rules, ","); csvq(rules, dpath(g, rep_w));
            fprintf(rules, ",%d,%d,%d,%d,%s\n", cover, shared, exc + now, bn ? (cover * 1000000 / bn) : 0, use_canonical ? "default_by_8way_canonical_prefix_and_subtree_signature" : "default_by_actual_prefix_and_subtree_signature");
            for (k = 0; k < bn; k++) {
                char wm[16], bm[16], bkey[KEY_BUF]; int lr = drep(g, br[k].l), wr = drep(g, br[k].w);
                const char *kind = br[k].w < 0 ? "no_w_child" : ((br[k].g == best && br[k].sig == repsig) ? "default" : (br[k].g == best ? "shared_prefix_exception" : "exception"));
                if (br[k].w >= 0) key_from_masks(br[k].kb, br[k].kw, br[k].side, bkey, sizeof(bkey)); else bkey[0] = 0;
                fprintf(branches, "%d,%d,%d,%d,%s,%s,%s,%s,", bid++, wid, br[k].l, br[k].w, kind, mvstr(br[k].wm, wm), mvstr(br[k].bm, bm), dm);
                csvq(branches, dpath(g, wid)); fprintf(branches, ","); csvq(branches, dpath(g, br[k].l)); fprintf(branches, ","); csvq(branches, br[k].w >= 0 ? dpath(g, br[k].w) : "");
                fprintf(branches, ",%d,%d,", lr >= 0 ? total_before(nodes[lr].ply, nodes[lr].value) : -1, wr >= 0 ? total_before(nodes[wr].ply, nodes[wr].value) : -1);
                csvq(branches, bkey); fprintf(branches, ",%llu\n", (unsigned long long)br[k].sig);
            }
        }
        free(br); free(gr);
    }
    fprintf(sum, "%s_input_graph=%s\n", prefix, g->name);
    fprintf(sum, "%s_input_nodes=%d\n", prefix, g->n);
    fprintf(sum, "%s_input_edges=%d\n", prefix, g->e);
    fprintf(sum, "%s_w_nodes=%lld\n", prefix, wnodes);
    fprintf(sum, "%s_w_nodes_with_l_children=%lld\n", prefix, wwithl);
    fprintf(sum, "%s_w_nodes_with_default=%lld\n", prefix, wdef);
    fprintf(sum, "%s_w_nodes_all_l_covered_by_default=%lld\n", prefix, wall);
    fprintf(sum, "%s_total_l_branches=%lld\n", prefix, ltot);
    fprintf(sum, "%s_default_covered_l_branches=%lld\n", prefix, lcov);
    fprintf(sum, "%s_exception_l_branches=%lld\n", prefix, lex);
    fprintf(sum, "%s_shared_prefix_but_diverged_l_branches=%lld\n", prefix, lshare);
    fprintf(sum, "%s_no_w_child_l_branches=%lld\n", prefix, lnw);
    fprintf(sum, "%s_default_coverage_ppm=%lld\n", prefix, ltot ? (lcov * 1000000LL / ltot) : 0LL);
    fprintf(sum, "%s_group_mode=%s\n", prefix, use_canonical ? "canonical_symmetry" : "actual_board");
    fprintf(sum, "%s_rule=for_each_W_node_group_L_children_after_white_is_omitted_and_selected_black_move_is_played; largest_canonical_group_selects_default_prefix; all branches in selected canonical group are covered at this layer; later descendants are preserved by grouped default expansion\n", prefix);
    fprintf(sum, "%s_note=default_outputs_are_strategy_csv_tables; star_is_encoded_in_default_move_rules_not_as_a_legal_board_node; v58_tree_uses_grouped_default_expansion\n", prefix);
    fclose(rules); fclose(branches); fclose(sum);
    sigctx_free(&sigctx);
}


typedef struct { NodeDisk d; int src_id; int rep_old; int is_star; int has_star; int group_id; } TNode;
typedef struct { int p, c, m, kind; } TEdge;
typedef struct { int *v; int n, c; } TSourceGroup;
typedef struct { TNode *n; int nn, nc; TEdge *e; int en, ec; TSourceGroup *grp; int gn, gc; int root; const char *name; } TGraph;
typedef struct { int source_nodes, source_edges, star_nodes, default_w_nodes, default_branches, exception_branches, no_w_branches; } TStats;

static void tadd_node(TGraph *tg, const NodeDisk *d, int src_id, int rep_old, int is_star, int has_star, int group_id)
{
    if (tg->nn >= tg->nc) { tg->nc = tg->nc ? tg->nc * 2 : 1024; tg->n = (TNode *)xrealloc(tg->n, sizeof(TNode) * (size_t)tg->nc); }
    tg->n[tg->nn].d = *d;
    tg->n[tg->nn].src_id = src_id;
    tg->n[tg->nn].rep_old = rep_old;
    tg->n[tg->nn].is_star = is_star;
    tg->n[tg->nn].has_star = has_star;
    tg->n[tg->nn].group_id = group_id;
    tg->nn++;
}

static int tadd_source_group(TGraph *tg, const int *src, int n)
{
    int i, j, gid;
    if (n <= 0) return -1;
    if (tg->gn >= tg->gc) { tg->gc = tg->gc ? tg->gc * 2 : 64; tg->grp = (TSourceGroup *)xrealloc(tg->grp, sizeof(TSourceGroup) * (size_t)tg->gc); }
    gid = tg->gn++;
    tg->grp[gid].v = NULL; tg->grp[gid].n = 0; tg->grp[gid].c = 0;
    for (i = 0; i < n; i++) {
        int x = src[i], seen = 0;
        if (x < 0) continue;
        for (j = 0; j < tg->grp[gid].n; j++) if (tg->grp[gid].v[j] == x) { seen = 1; break; }
        if (seen) continue;
        if (tg->grp[gid].n >= tg->grp[gid].c) { tg->grp[gid].c = tg->grp[gid].c ? tg->grp[gid].c * 2 : 8; tg->grp[gid].v = (int *)xrealloc(tg->grp[gid].v, sizeof(int) * (size_t)tg->grp[gid].c); }
        tg->grp[gid].v[tg->grp[gid].n++] = x;
    }
    return gid;
}

static void tadd_edge(TGraph *tg, int p, int c, int m, int kind)
{
    int i;
    if (p < 0 || c < 0 || p == c) return;
    for (i = 0; i < tg->en; i++) if (tg->e[i].p == p && tg->e[i].c == c && tg->e[i].m == m) return;
    if (tg->en >= tg->ec) { tg->ec = tg->ec ? tg->ec * 2 : 2048; tg->e = (TEdge *)xrealloc(tg->e, sizeof(TEdge) * (size_t)tg->ec); }
    tg->e[tg->en].p = p; tg->e[tg->en].c = c; tg->e[tg->en].m = m; tg->e[tg->en].kind = kind;
    tg->en++;
}

static int child_proof_size(const DGraph *g, int x)
{
    int r = drep(g, x);
    return r >= 0 ? nodes[r].proof_size : 0;
}



static void tadd_edge_pc(TGraph *tg, int p, int c, int m, int kind)
{
    if (p < 0 || c < 0 || p == c) return;
    if (tg->en >= tg->ec) { tg->ec = tg->ec ? tg->ec * 2 : 2048; tg->e = (TEdge *)xrealloc(tg->e, sizeof(TEdge) * (size_t)tg->ec); }
    tg->e[tg->en].p = p; tg->e[tg->en].c = c; tg->e[tg->en].m = m; tg->e[tg->en].kind = kind;
    tg->en++;
}

static int get_state_copy(TGraph *tg, const DGraph *g, int src, int has_star, int *copy0, int *copy1)
{
    int *arr = has_star ? copy1 : copy0;
    int r;
    NodeDisk d;
    if (src < 0 || src >= g->n) return -1;
    if (arr[src] >= 0) return arr[src];
    r = drep(g, src);
    if (r < 0) return -1;
    d = nodes[r];
    d.old_id = r;
    d.source_index = src;
    d.parent = -1;
    d.child_edges = 0;
    d.transpose_in = 0;
    d.duplicate_of = -1;
    d.canonical_of = src;
    d.selected_child = -1;
    d.mate_steps = mate_steps_from_value(d.value);
    d.total_ply_before = total_before(d.ply, d.value);
    d.total_ply_node = d.mate_steps < 0 ? -1 : d.ply + d.mate_steps;
    arr[src] = tg->nn;
    tadd_node(tg, &d, src, r, 0, has_star, -1);
    return arr[src];
}

static int choose_best_group(const DGroup *gr, int gn)
{
    int i, best = -1, bestc = -1, bestrep = INT_MAX;
    for (i = 0; i < gn; i++) {
        if (best < 0 || gr[i].cnt > bestc || (gr[i].cnt == bestc && gr[i].rep < bestrep)) {
            best = i;
            bestc = gr[i].cnt;
            bestrep = gr[i].rep;
        }
    }
    return best;
}

static int create_group_copy(TGraph *tg, const DGraph *g, int rep_src, int group_id, int has_star)
{
    int r;
    NodeDisk d;
    if (rep_src < 0 || rep_src >= g->n) return -1;
    r = drep(g, rep_src);
    if (r < 0) return -1;
    d = nodes[r];
    d.old_id = r;
    d.source_index = rep_src;
    d.parent = -1;
    d.child_edges = 0;
    d.transpose_in = 0;
    d.duplicate_of = -1;
    d.canonical_of = rep_src;
    d.selected_child = -1;
    d.mate_steps = mate_steps_from_value(d.value);
    d.total_ply_before = total_before(d.ply, d.value);
    d.total_ply_node = d.mate_steps < 0 ? -1 : d.ply + d.mate_steps;
    tadd_node(tg, &d, rep_src, r, 0, has_star, group_id);
    return tg->nn - 1;
}

static void push_queue(int **queue, int *qt, int *qcap, int x)
{
    if (x < 0) return;
    if (*qt >= *qcap) { *qcap = *qcap ? (*qcap * 2) : 1024; *queue = (int *)xrealloc(*queue, sizeof(int) * (size_t)(*qcap)); }
    (*queue)[(*qt)++] = x;
}

static TGraph build_def_graph(const DGraph *g, int src_root, const char *name, TStats *st, int use_canonical)
{
    TGraph tg;
    int *copy0, *copy1, *queue;
    int qh = 0, qt = 0, qcap = 0;
    int root_copy;
    SigCtx sigctx;
    memset(&tg, 0, sizeof(tg));
    memset(st, 0, sizeof(*st));
    tg.name = name;
    sigctx_init(&sigctx, g);
    st->source_nodes = g->n;
    st->source_edges = g->e;
    copy0 = (int *)xmalloc(sizeof(int) * (size_t)g->n);
    copy1 = (int *)xmalloc(sizeof(int) * (size_t)g->n);
    for (root_copy = 0; root_copy < g->n; root_copy++) { copy0[root_copy] = -1; copy1[root_copy] = -1; }
    queue = NULL;
    root_copy = get_state_copy(&tg, g, src_root, 0, copy0, copy1);
    tg.root = root_copy;
    push_queue(&queue, &qt, &qcap, root_copy);

    while (qh < qt) {
        int tid = queue[qh++];
        int src = tg.n[tid].src_id;
        int gid = tg.n[tid].group_id;
        int has_star = tg.n[tid].has_star;
        int lbl, k, si;
        int *src_list = NULL, src_count = 0;
        if (src < 0 || src >= g->n) continue;
        lbl = dlabel(g, src);
        if (gid >= 0 && gid < tg.gn && tg.grp[gid].n > 0) { src_list = tg.grp[gid].v; src_count = tg.grp[gid].n; }
        else { src_list = &src; src_count = 1; }

        if (lbl == 2) {
            DBranch *br = NULL;
            DGroup *gr = NULL;
            int bn = 0, bc = 0, gn = 0, gc = 0, best = -1, bestc = 0;
            for (si = 0; si < src_count; si++) {
                int ps = src_list[si];
                if (ps < 0 || ps >= g->n) continue;
                for (k = g->off[ps]; k < g->off[ps + 1]; k++) {
                    int ei = g->adj[k], lid = g->ed[ei].c, lr = drep(g, lid);
                    DBranch x;
                    if (lr < 0 || nodes[lr].label != 3) continue;
                    if (bn >= bc) { bc = bc ? bc * 2 : 8; br = (DBranch *)xrealloc(br, sizeof(DBranch) * (size_t)bc); }
                    memset(&x, 0, sizeof(x));
                    x.p = ps;
                    x.l = lid;
                    x.wm = g->ed[ei].m;
                    x.w = choose_d_w_child(g, lid);
                    x.bm = (x.w >= 0) ? nodes[drep(g, x.w)].move : -1;
                    x.g = -1;
                    if (x.w >= 0) {
                        default_key_mode(g, ps, x.bm, x.w, use_canonical, x.kb, x.kw, &x.side);
                        x.sig = branch_subtree_sig(&sigctx, &x);
                        x.g = add_group(&gr, &gn, &gc, &x, bn);
                        gr[x.g].cnt++;
                    }
                    br[bn++] = x;
                }
            }
            best = choose_best_group(gr, gn);
            bestc = best >= 0 ? gr[best].cnt : 0;
            if (!has_star && best >= 0 && bestc >= 2) {
                int repb = -1, bestps = INT_MAX, rep_l, rep_w, pr, lr, star_id;
                int *gs = NULL, gsn = 0, gsc = 0, group_id, wcopy;
                for (k = 0; k < bn; k++) if (br[k].g == best && br[k].w >= 0) {
                    int cps = child_proof_size(g, br[k].w);
                    if (repb < 0 || cps < bestps || (cps == bestps && br[k].w < br[repb].w)) { repb = k; bestps = cps; }
                    if (gsn >= gsc) { gsc = gsc ? gsc * 2 : 16; gs = (int *)xrealloc(gs, sizeof(int) * (size_t)gsc); }
                    gs[gsn++] = br[k].w;
                }
                if (repb < 0) { free(gs); free(br); free(gr); continue; }
                rep_l = br[repb].l;
                rep_w = br[repb].w;
                pr = drep(g, src);
                lr = drep(g, rep_l);
                if (pr >= 0 && lr >= 0 && rep_w >= 0) {
                    NodeDisk sd = nodes[lr];
                    copy_mask(sd.black, nodes[pr].black);
                    copy_mask(sd.white, nodes[pr].white);
                    sd.old_id = -1;
                    sd.source_index = src;
                    sd.source_line = -1;
                    sd.parent = tid;
                    sd.move = -1;
                    sd.child_edges = 1;
                    sd.transpose_in = 0;
                    sd.ply = (unsigned short)(nodes[pr].ply + 1);
                    sd.side = SIDE_B;
                    sd.label = 3;
                    sd.bound = nodes[lr].bound;
                    sd.terminal = 0;
                    sd.value = nodes[lr].value;
                    sd.depth = nodes[lr].depth;
                    sd.duplicate_of = -1;
                    sd.canonical_of = -1;
                    sd.selected_child = rep_w;
                    sd.proof_size = nodes[lr].proof_size;
                    sd.proof_fail_code = 0;
                    sd.proof_state = nodes[lr].proof_state;
                    sd.proof_via_sym = 0;
                    sd.keep = 1;
                    sd.mate_steps = mate_steps_from_value(sd.value);
                    sd.total_ply_before = total_before(sd.ply, sd.value);
                    sd.total_ply_node = sd.mate_steps < 0 ? -1 : sd.ply + sd.mate_steps;
                    star_id = tg.nn;
                    tadd_node(&tg, &sd, -1, lr, 1, 1, -1);
                    tadd_edge(&tg, tid, star_id, -1, 1);
                    group_id = tadd_source_group(&tg, gs, gsn);
                    wcopy = create_group_copy(&tg, g, rep_w, group_id, 1);
                    tadd_edge(&tg, star_id, wcopy, nodes[drep(g, rep_w)].move, 2);
                    push_queue(&queue, &qt, &qcap, wcopy);
                    st->star_nodes++;
                    st->default_w_nodes++;
                }
                free(gs);
            }
            for (k = 0; k < bn; k++) {
                int use_default = (!has_star && best >= 0 && bestc >= 2 && br[k].w >= 0 && br[k].g == best);
                if (use_default) { st->default_branches++; continue; }
                if (br[k].w >= 0) st->exception_branches++; else st->no_w_branches++;
                {
                    int lcopy = get_state_copy(&tg, g, br[k].l, has_star, copy0, copy1);
                    if (lcopy >= 0) {
                        tadd_edge(&tg, tid, lcopy, br[k].wm, 0);
                        push_queue(&queue, &qt, &qcap, lcopy);
                    }
                }
            }
            free(br);
            free(gr);
        } else if (lbl == 3) {
            int w = choose_d_w_child(g, src);
            if (w >= 0) {
                int wcopy = get_state_copy(&tg, g, w, has_star, copy0, copy1);
                int wr = drep(g, w);
                int bm = wr >= 0 ? nodes[wr].move : -1;
                tadd_edge(&tg, tid, wcopy, bm, 0);
                push_queue(&queue, &qt, &qcap, wcopy);
            }
        }
    }
    free(queue);
    free(copy0);
    free(copy1);
    sigctx_free(&sigctx);
    return tg;
}

static void reachable_tgraph(const TGraph *tg, int **out_map, int *out_n)
{
    int i, changed = 1, n = tg->nn;
    unsigned char *vis = (unsigned char *)xcalloc((size_t)n, sizeof(unsigned char));
    int *map = (int *)xmalloc(sizeof(int) * (size_t)n);
    for (i = 0; i < n; i++) map[i] = -1;
    if (tg->root >= 0 && tg->root < n) vis[tg->root] = 1;
    while (changed) {
        changed = 0;
        for (i = 0; i < tg->en; i++) if (vis[tg->e[i].p] && !vis[tg->e[i].c]) { vis[tg->e[i].c] = 1; changed = 1; }
    }
    *out_n = 0;
    for (i = 0; i < n; i++) if (vis[i]) map[i] = (*out_n)++;
    free(vis);
    *out_map = map;
}

static void compute_t_degrees(const TGraph *tg, const int *map, int newn, int **out_child, int **out_in, int **out_parent, int **out_pmove)
{
    int i;
    int *child = (int *)xcalloc((size_t)newn, sizeof(int));
    int *in = (int *)xcalloc((size_t)newn, sizeof(int));
    int *par = (int *)xmalloc(sizeof(int) * (size_t)newn);
    int *pmv = (int *)xmalloc(sizeof(int) * (size_t)newn);
    for (i = 0; i < newn; i++) { par[i] = -1; pmv[i] = -1; }
    for (i = 0; i < tg->en; i++) {
        int p = map[tg->e[i].p], c = map[tg->e[i].c];
        if (p < 0 || c < 0 || p == c) continue;
        child[p]++; in[c]++;
        if (par[c] < 0) { par[c] = p; pmv[c] = tg->e[i].m; }
    }
    *out_child = child; *out_in = in; *out_parent = par; *out_pmove = pmv;
}

static char **tpaths = NULL;
static unsigned char *tpath_state = NULL;
static int *tparent_tmp = NULL, *tmove_tmp = NULL;

static const char *build_tpath_rec(int id)
{
    char tmp[PATH_BUF], mv[16];
    if (tpaths[id]) return tpaths[id];
    if (tpath_state[id] == 1) die("cycle while building default paths");
    tpath_state[id] = 1;
    mvstr(tmove_tmp[id], mv);
    if (tparent_tmp[id] >= 0) {
        const char *pp = build_tpath_rec(tparent_tmp[id]);
        if (pp[0]) snprintf(tmp, sizeof(tmp), "%s %s", pp, mv); else snprintf(tmp, sizeof(tmp), "%s", mv);
    } else snprintf(tmp, sizeof(tmp), "%s", mv);
    tpaths[id] = dupstr(tmp);
    tpath_state[id] = 2;
    return tpaths[id];
}

static void write_tgraph_tree_csv(const TGraph *tg, const char *prefix, const TStats *st)
{
    char fn[256]; FILE *fp; TreeHdr h; int i, newn, newe = 0;
    int *map, *child, *in, *par, *pmv;
    reachable_tgraph(tg, &map, &newn);
    compute_t_degrees(tg, map, newn, &child, &in, &par, &pmv);
    if (tg->root >= 0 && tg->root < tg->nn && map[tg->root] >= 0 && tg->n[tg->root].d.move >= 0)
        pmv[map[tg->root]] = tg->n[tg->root].d.move;
    for (i = 0; i < tg->en; i++) { int p = map[tg->e[i].p], c = map[tg->e[i].c]; if (p >= 0 && c >= 0 && p != c) newe++; }
    snprintf(fn, sizeof(fn), "%s.tree", prefix);
    fp = fopen(fn, "wb"); if (!fp) die("cannot write default tree");
    memset(&h, 0, sizeof(h)); memcpy(h.magic, MAGIC, 7); h.version = VERSION; h.node_count = newn; h.edge_count = newe; h.root = map[tg->root];
    h.max_ply = in_hdr.max_ply; h.max_total_ply = in_hdr.max_total_ply; h.node_record_size = (int)sizeof(NodeDisk); h.edge_record_size = (int)sizeof(EdgeDisk);
    fwrite(&h, sizeof(h), 1, fp);
    for (i = 0; i < tg->nn; i++) if (map[i] >= 0) {
        NodeDisk d = tg->n[i].d; int ni = map[i];
        d.parent = par[ni]; d.move = pmv[ni]; d.child_edges = child[ni]; d.transpose_in = in[ni]; d.canonical_of = ni;
        d.mate_steps = mate_steps_from_value(d.value); d.total_ply_before = total_before(d.ply, d.value); d.total_ply_node = d.mate_steps < 0 ? -1 : d.ply + d.mate_steps;
        if (ni == h.root) d.parent = -1;
        fwrite(&d, sizeof(d), 1, fp);
    }
    for (i = 0; i < tg->en; i++) {
        int p = map[tg->e[i].p], c = map[tg->e[i].c]; EdgeDisk ed;
        if (p < 0 || c < 0 || p == c) continue;
        memset(&ed, 0, sizeof(ed)); ed.old_edge_id = i; ed.parent = p; ed.child = c; ed.old_parent = tg->e[i].p; ed.old_child = tg->e[i].c; ed.move = tg->e[i].m; ed.transpose = (unsigned char)(tg->e[i].kind == 0 ? 0 : 1);
        fwrite(&ed, sizeof(ed), 1, fp);
    }
    fclose(fp);

    tpaths = (char **)xcalloc((size_t)newn, sizeof(char *)); tpath_state = (unsigned char *)xcalloc((size_t)newn, sizeof(unsigned char)); tparent_tmp = par; tmove_tmp = pmv;
    for (i = 0; i < newn; i++) build_tpath_rec(i);
    snprintf(fn, sizeof(fn), "%s.csv", prefix); fp = fopen(fn, "wb"); if (!fp) die("cannot write default csv");
    fprintf(fp, "node_id,old_ref,source_id,is_star,parent,move,ply,side,path,key,canonical_key,label,value,depth,bound,terminal,child_edges,transpose_in,mate_steps,total_ply_before,proof_state,proof_size\n");
    for (i = 0; i < tg->nn; i++) if (map[i] >= 0) {
        int ni = map[i]; const NodeDisk *n = &tg->n[i].d; char mv[16], key[KEY_BUF], ckey[KEY_BUF], cb[WORDS], cw[WORDS];
        uint64_t kb[WORDS], kw[WORDS];
        canonical_masks(n->black, n->white, n->side, kb, kw);
        key_from_masks(n->black, n->white, n->side, key, sizeof(key)); key_from_masks(kb, kw, n->side, ckey, sizeof(ckey));
        (void)cb; (void)cw;
        fprintf(fp, "%d,%d,%d,%d,%d,%s,%u,%s,", ni, tg->n[i].rep_old, tg->n[i].src_id, tg->n[i].is_star, par[ni], mvstr(pmv[ni], mv), (unsigned)n->ply, side_s(n->side));
        csvq(fp, tpaths[ni]); fprintf(fp, ","); csvq(fp, key); fprintf(fp, ","); csvq(fp, ckey);
        fprintf(fp, ",%s,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d\n", label_s(n->label), n->value, n->depth, bound_s(n->bound), term_s(n->terminal), child[ni], in[ni], mate_steps_from_value(n->value), total_before(n->ply, n->value), n->proof_state, n->proof_size);
    }
    fclose(fp);
    snprintf(fn, sizeof(fn), "%s_edges.csv", prefix); fp = fopen(fn, "wb"); if (!fp) die("cannot write default edges csv");
    fprintf(fp, "edge_id,parent,child,move,edge_kind,parent_path,child_path,parent_total,child_total,child_label,child_value,old_parent,old_child\n");
    newe = 0;
    for (i = 0; i < tg->en; i++) {
        int p = map[tg->e[i].p], c = map[tg->e[i].c]; char mv[16]; const char *kind;
        if (p < 0 || c < 0 || p == c) continue;
        kind = tg->e[i].kind == 1 ? "default_star" : (tg->e[i].kind == 2 ? "default_black" : "actual");
        fprintf(fp, "%d,%d,%d,%s,%s,", newe++, p, c, mvstr(tg->e[i].m, mv), kind);
        csvq(fp, tpaths[p]); fprintf(fp, ","); csvq(fp, tpaths[c]);
        fprintf(fp, ",%d,%d,%s,%d,%d,%d\n", total_before(tg->n[tg->e[i].p].d.ply, tg->n[tg->e[i].p].d.value), total_before(tg->n[tg->e[i].c].d.ply, tg->n[tg->e[i].c].d.value), label_s(tg->n[tg->e[i].c].d.label), tg->n[tg->e[i].c].d.value, tg->e[i].p, tg->e[i].c);
    }
    fclose(fp);
    snprintf(fn, sizeof(fn), "summary_%s.txt", prefix); fp = fopen(fn, "wb"); if (!fp) die("cannot write default summary");
    fprintf(fp, "%s_input_graph=%s\n", prefix, tg->name ? tg->name : "proof");
    fprintf(fp, "%s_source_nodes=%d\n", prefix, st ? st->source_nodes : tg->nn);
    fprintf(fp, "%s_source_edges=%d\n", prefix, st ? st->source_edges : tg->en);
    fprintf(fp, "%s_default_star_nodes=%d\n", prefix, st ? st->star_nodes : 0);
    fprintf(fp, "%s_w_nodes_with_default=%d\n", prefix, st ? st->default_w_nodes : 0);
    fprintf(fp, "%s_default_branches_merged=%d\n", prefix, st ? st->default_branches : 0);
    fprintf(fp, "%s_exception_branches_kept=%d\n", prefix, st ? st->exception_branches : 0);
    fprintf(fp, "%s_no_w_branches=%d\n", prefix, st ? st->no_w_branches : 0);
    fprintf(fp, "%s_output_nodes=%d\n", prefix, newn);
    fprintf(fp, "%s_output_edges=%d\n", prefix, newe);
    fprintf(fp, "%s_removed_nodes=%d\n", prefix, (st ? st->source_nodes : tg->nn) - newn);
    fprintf(fp, "%s_removed_edges=%d\n", prefix, (st ? st->source_edges : tg->en) - newe);
    fprintf(fp, "%s_rule=v58_grouped_default_tree; each_output_path_has_at_most_one_star; selected_canonical_default_group_is_replaced_by_one_star_branch; the_black_node_after_star_represents_all_source_W_nodes_in_that_group; later nonmatching descendant defenses are expanded below the default branch instead of keeping same-layer actual default-prefix branches\n", prefix);
    fprintf(fp, "%s_star_limit_per_path=1\n", prefix);
    fprintf(fp, "%s_star_encoding=white_default_move_minus_1_path_star; black_default_edge_uses_representative_actual_coordinate; descendants_of_all_covered_default_sources_are_union-expanded_under_the_default_black_node\n", prefix);
    fclose(fp);
    for (i = 0; i < newn; i++) free(tpaths[i]);
    free(tpaths);
    free(tpath_state);
    tpaths = NULL;
    tpath_state = NULL;
    tparent_tmp = NULL;
    tmove_tmp = NULL;
    free(child); free(in); free(par); free(pmv); free(map);
}


static TGraph compact_reachable_tgraph(const TGraph *src, const char *name)
{
    int i, newn, *map;
    TGraph out;
    memset(&out, 0, sizeof(out));
    out.name = name;
    reachable_tgraph(src, &map, &newn);
    for (i = 0; i < src->nn; i++) {
        if (map[i] >= 0) {
            tadd_node(&out, &src->n[i].d, src->n[i].src_id, src->n[i].rep_old, src->n[i].is_star, src->n[i].has_star, src->n[i].group_id);
        }
    }
    for (i = 0; i < src->en; i++) {
        int p = map[src->e[i].p], c = map[src->e[i].c];
        if (p >= 0 && c >= 0 && p != c) tadd_edge(&out, p, c, src->e[i].m, src->e[i].kind);
    }
    out.root = map[src->root];
    free(map);
    return out;
}

static int same_tcanon(const TGraph *tg, int cur, int i, const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{
    uint64_t cb[WORDS], cw[WORDS];
    if (tg->n[cur].is_star != tg->n[i].is_star) return 0;
    if (tg->n[cur].has_star != tg->n[i].has_star) return 0;
    canonical_masks(tg->n[cur].d.black, tg->n[cur].d.white, tg->n[cur].d.side, cb, cw);
    return side == tg->n[cur].d.side && same_mask(cb, b) && same_mask(cw, w);
}


static int cmp_tedge_key(const void *a, const void *b)
{
    const TEdge *x = (const TEdge *)a, *y = (const TEdge *)b;
    if (x->p != y->p) return x->p < y->p ? -1 : 1;
    if (x->c != y->c) return x->c < y->c ? -1 : 1;
    if (x->m != y->m) return x->m < y->m ? -1 : 1;
    if (x->kind != y->kind) return x->kind < y->kind ? -1 : 1;
    return 0;
}
static TGraph make_tgraph_pu(const TGraph *src, const char *name, TStats *st)
{
    int i, cur, bucket, reps = 0, hash_sz = npow2(src->nn * 2 + 1024);
    int *hash = (int *)xmalloc(sizeof(int) * (size_t)hash_sz), *next = (int *)xmalloc(sizeof(int) * (size_t)src->nn), *rep = (int *)xmalloc(sizeof(int) * (size_t)src->nn), *rid = (int *)xmalloc(sizeof(int) * (size_t)src->nn);
    TGraph out; memset(&out, 0, sizeof(out)); memset(st, 0, sizeof(*st)); out.name = name;
    for (i = 0; i < hash_sz; i++) hash[i] = -1;
    for (i = 0; i < src->nn; i++) { next[i] = -1; rep[i] = -1; rid[i] = -1; }
    for (i = 0; i < src->nn; i++) {
        uint64_t cb[WORDS], cw[WORDS], h;
        canonical_masks(src->n[i].d.black, src->n[i].d.white, src->n[i].d.side, cb, cw);
        h = hash_pos(cb, cw, src->n[i].d.side); bucket = (int)(mix64(h) & (uint64_t)(hash_sz - 1));
        for (cur = hash[bucket]; cur >= 0; cur = next[cur]) if (same_tcanon(src, cur, i, cb, cw, src->n[i].d.side)) break;
        if (cur >= 0) rep[i] = rep[cur]; else { rep[i] = i; next[i] = hash[bucket]; hash[bucket] = i; }
    }
    for (i = 0; i < src->nn; i++) if (rep[i] == i) { rid[i] = reps++; tadd_node(&out, &src->n[i].d, src->n[i].src_id, src->n[i].rep_old, src->n[i].is_star, src->n[i].has_star, src->n[i].group_id); }
    for (i = 0; i < src->nn; i++) rid[i] = rid[rep[i]];
    {
        TEdge *tmp = (TEdge *)xmalloc(sizeof(TEdge) * (size_t)(src->en ? src->en : 1));
        int tn = 0, j;
        for (i = 0; i < src->en; i++) {
            int p = rid[src->e[i].p], c = rid[src->e[i].c];
            if (p < 0 || c < 0 || p == c) continue;
            tmp[tn].p = p; tmp[tn].c = c; tmp[tn].m = src->e[i].m; tmp[tn].kind = src->e[i].kind; tn++;
        }
        if (tn > 1) qsort(tmp, (size_t)tn, sizeof(TEdge), cmp_tedge_key);
        for (j = 0; j < tn; j++) {
            if (j > 0 && cmp_tedge_key(&tmp[j - 1], &tmp[j]) == 0) continue;
            tadd_edge_pc(&out, tmp[j].p, tmp[j].c, tmp[j].m, tmp[j].kind);
        }
        free(tmp);
    }
    out.root = rid[src->root];
    st->source_nodes = src->nn; st->source_edges = src->en;
    st->star_nodes = 0; for (i = 0; i < out.nn; i++) if (out.n[i].is_star) st->star_nodes++;
    free(hash); free(next); free(rep); free(rid);
    return out;
}

static void free_tgraph(TGraph *tg)
{
    int i;
    if (!tg) return;
    for (i = 0; i < tg->gn; i++) free(tg->grp[i].v);
    free(tg->grp);
    free(tg->n);
    free(tg->e);
    memset(tg, 0, sizeof(*tg));
}

static void write_default_strategy_outputs(int pu_n)
{
    DGraph g1 = make_dgraph_original();
    DGraph g2 = make_dgraph_pu(pu_n);
    TStats s1, s3;
    TGraph d1, d1c, d2, d3;
    write_def_for_graph(&g1, "proof_def_rules", 1);
    write_def_for_graph(&g2, "proof_pu_def_rules", 1);

    /* proof_def: build default strategy on the original actual proof graph. */
    d1 = build_def_graph(&g1, root_id, "proof", &s1, 1);
    write_tgraph_tree_csv(&d1, "proof_def", &s1);

    /* proof_def_pu: first build proof_def from the non-PU proof graph, then PU it. */
    d1c = compact_reachable_tgraph(&d1, "proof_def");
    d3 = make_tgraph_pu(&d1c, "proof_def", &s3);
    write_tgraph_tree_csv(&d3, "proof_def_pu", &s3);

    /* proof_pu_def is the same canonical default graph.  This avoids keeping a
       second independent default-selection route that can disagree in displayed
       representative moves even when the canonical structure is equivalent. */
    write_tgraph_tree_csv(&d3, "proof_pu_def", &s3);

    memset(&d2, 0, sizeof(d2));
    free_tgraph(&d1); free_tgraph(&d1c); free_tgraph(&d2); free_tgraph(&d3);
    free_dgraph(&g1); free_dgraph(&g2);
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
    write_default_strategy_outputs(pu_n);
    fprintf(stderr, "proof_pu and default strategy done: input_nodes=%d exact_classes=%d sym_classes=%d output_nodes=%d input_edges=%d output_edges=%d\n",
            node_n, exact_classes, sym_classes, pu_n, edge_n, out_edge_n);
    return 0;
}
