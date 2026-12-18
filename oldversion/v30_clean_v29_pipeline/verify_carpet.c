#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <limits.h>

#define BS 15
#define CELLS 225
#define WORDS 4
#define LINE_BUF 16384
#define KEY_BUF 16384
#define PATH_BUF 8192
#define MAGIC "G33CLN1"
#define VERSION 1

#define SIDE_B 0
#define SIDE_W 1
#define LAB_NONE 0
#define LAB_NULL 1
#define LAB_W 2
#define LAB_L 3
#define LAB_OTHER 4
#define BND_NONE 0
#define BND_EXACT 1
#define BND_LOWER 2
#define BND_UPPER 3
#define TERM_NONE 0
#define TERM_BLACK 1
#define TERM_WHITE 2
#define KEEP_NO 0
#define KEEP_ROOT 1
#define KEEP_TARGET 2
#define KEEP_ANCESTOR 3

#define MATE_BASE 30001
#define MATE_STAR 10000

typedef struct {
    uint64_t black[WORDS], white[WORDS];
    int source_index;
    int source_line;
    int duplicate_of;
    int hash_next;
    int value;
    int depth;
    unsigned short ply;
    unsigned char side;
    unsigned char label;
    unsigned char bound;
    unsigned char terminal;
} Src;

typedef struct {
    uint64_t black[WORDS], white[WORDS];
    int src;
    int parent;
    int move;
    int first_edge;
    int last_edge;
    int hash_next;
    int child_edges;
    int transpose_in;
    unsigned short ply;
    unsigned char side;
    unsigned char label;
    unsigned char bound;
    unsigned char terminal;
    int value;
    int depth;
    unsigned char keep;
} Node;

typedef struct {
    int parent;
    int child;
    int move;
    int next;
    unsigned char transpose;
} Edge;

typedef struct {
    char magic[8];
    int version;
    int node_count;
    int edge_count;
    int root;
    int max_ply;
    int max_total_ply;
    int reserved[8];
} TreeHdr;

static Src *src = NULL;
static int src_n = 0, src_cap = 0;
static int *src_hash = NULL, src_hash_sz = 0;
static int src_dup_rows = 0, bad_csv_rows = 0, bad_key_rows = 0;

static Node *nodes = NULL;
static Edge *edges = NULL;
static int node_n = 0, node_cap = 0, edge_n = 0, edge_cap = 0;
static int *node_hash = NULL, node_hash_sz = 0;
static int root_id = -1, max_ply_seen = 0, transpose_edges = 0;

static void die(const char *s) { fprintf(stderr, "error: %s\n", s); exit(1); }
static void *xmalloc(size_t n) { void *p = malloc(n ? n : 1); if (!p) die("out of memory"); return p; }
static void *xrealloc(void *p, size_t n) { void *q = realloc(p, n ? n : 1); if (!q) die("out of memory"); return q; }
static int npow2(int x) { int p = 1; while (p < x && p < 0x40000000) p <<= 1; return p; }

static void zero_mask(uint64_t m[WORDS]) { int i; for (i = 0; i < WORDS; i++) m[i] = 0; }
static void copy_mask(uint64_t d[WORDS], const uint64_t s[WORDS]) { int i; for (i = 0; i < WORDS; i++) d[i] = s[i]; }
static int same_mask(const uint64_t a[WORDS], const uint64_t b[WORDS]) { int i; for (i = 0; i < WORDS; i++) if (a[i] != b[i]) return 0; return 1; }
static int has_bit(const uint64_t m[WORDS], int p) { return (int)((m[p >> 6] >> (p & 63)) & 1ULL); }
static void set_bit(uint64_t m[WORDS], int p) { m[p >> 6] |= (1ULL << (p & 63)); }
static int pop_mask(const uint64_t m[WORDS]) { int i, c = 0; for (i = 0; i < WORDS; i++) c += __builtin_popcountll(m[i]); return c; }
static int occ_bit(const uint64_t b[WORDS], const uint64_t w[WORDS], int p) { return has_bit(b, p) || has_bit(w, p); }

static uint64_t hash_pos(const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{
    int i;
    uint64_t h = 1469598103934665603ULL;
    for (i = 0; i < WORDS; i++) { h ^= b[i]; h *= 1099511628211ULL; h ^= w[i]; h *= 1099511628211ULL; }
    h ^= (uint64_t)side;
    h *= 1099511628211ULL;
    return h;
}

static int same_pos_src(int i, const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{ return src[i].side == side && same_mask(src[i].black, b) && same_mask(src[i].white, w); }
static int same_pos_node(int i, const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{ return nodes[i].side == side && same_mask(nodes[i].black, b) && same_mask(nodes[i].white, w); }

static const char *label_s(int x)
{
    if (x == LAB_NONE) return "(none)";
    if (x == LAB_NULL) return "(null)";
    if (x == LAB_W) return "w";
    if (x == LAB_L) return "l";
    return "other";
}
static const char *bound_s(int x)
{
    if (x == BND_EXACT) return "exact";
    if (x == BND_LOWER) return "lower";
    if (x == BND_UPPER) return "upper";
    return "none";
}
static const char *keep_s(int x)
{
    if (x == KEEP_ROOT) return "root";
    if (x == KEEP_TARGET) return "target";
    if (x == KEEP_ANCESTOR) return "ancestor";
    return "no";
}
static const char *term_s(int x)
{
    if (x == TERM_BLACK) return "black5";
    if (x == TERM_WHITE) return "white5";
    if (x == (TERM_BLACK | TERM_WHITE)) return "both5";
    return "none";
}

static int parse_label(const char *s)
{
    if (strcmp(s, "w") == 0 || strcmp(s, "W") == 0) return LAB_W;
    if (strcmp(s, "l") == 0 || strcmp(s, "L") == 0) return LAB_L;
    if (strcmp(s, "(none)") == 0) return LAB_NONE;
    if (strcmp(s, "(null)") == 0) return LAB_NULL;
    return LAB_OTHER;
}
static int parse_bound(const char *s)
{
    if (strcmp(s, "exact") == 0) return BND_EXACT;
    if (strcmp(s, "lower") == 0) return BND_LOWER;
    if (strcmp(s, "upper") == 0) return BND_UPPER;
    return BND_NONE;
}

static void trim(char *s)
{
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = 0;
}

static int split_csv7(char *line, char *f[7])
{
    int i, n = 0, q = 0;
    f[0] = line;
    for (i = 0; line[i]; i++) {
        if (line[i] == '"') q = !q;
        else if (line[i] == ',' && !q && n < 6) { line[i] = 0; f[++n] = line + i + 1; }
    }
    if (n != 6) return 0;
    trim(f[6]);
    return 1;
}

static int coord_to_pos(const char *s, int *used)
{
    int col, row = 0, i = 1;
    if (!s[0] || s[0] < 'a' || s[0] > 'o') return -1;
    col = s[0] - 'a';
    if (!isdigit((unsigned char)s[i])) return -1;
    while (isdigit((unsigned char)s[i])) { row = row * 10 + (s[i] - '0'); i++; }
    if (row < 1 || row > BS) return -1;
    *used = i;
    return (row - 1) * BS + col;
}

static void pos_to_coord(int p, char *out)
{ snprintf(out, 16, "%c%d", (char)('a' + (p % BS)), 1 + p / BS); }

static int parse_coord_list(const char *s, uint64_t m[WORDS])
{
    int i = 0, used, p;
    zero_mask(m);
    while (s[i]) {
        p = coord_to_pos(s + i, &used);
        if (p < 0 || has_bit(m, p)) return 0;
        set_bit(m, p);
        i += used;
    }
    return 1;
}

static void coord_list_from_mask(const uint64_t m[WORDS], char *out, size_t cap)
{
    int p;
    char c[16];
    out[0] = 0;
    for (p = 0; p < CELLS; p++) if (has_bit(m, p)) {
        pos_to_coord(p, c);
        if (strlen(out) + strlen(c) + 1 < cap) strcat(out, c);
    }
}

static void append_trunc(char *out, size_t cap, const char *s)
{
    size_t n = strlen(out);
    if (n + 1 >= cap) return;
    while (*s && n + 1 < cap) out[n++] = *s++;
    out[n] = 0;
}

static void key_from_masks(const uint64_t b[WORDS], const uint64_t w[WORDS], int side, char *out, size_t cap)
{
    char bs[KEY_BUF], ws[KEY_BUF], one[2];
    coord_list_from_mask(b, bs, sizeof(bs));
    coord_list_from_mask(w, ws, sizeof(ws));
    out[0] = 0;
    append_trunc(out, cap, "f-15-15-");
    append_trunc(out, cap, bs);
    append_trunc(out, cap, "-");
    append_trunc(out, cap, ws);
    append_trunc(out, cap, "-");
    one[0] = side == SIDE_B ? 'b' : 'w';
    one[1] = 0;
    append_trunc(out, cap, one);
}

static int parse_key(const char *key, uint64_t b[WORDS], uint64_t w[WORDS], int *side)
{
    char tmp[KEY_BUF], *p1, *p2, *p3;
    size_t n = strlen(key);
    if (n >= sizeof(tmp)) return 0;
    strcpy(tmp, key);
    if (strncmp(tmp, "f-15-15-", 8) != 0) return 0;
    p1 = tmp + 8;
    p2 = strchr(p1, '-');
    if (!p2) return 0;
    *p2++ = 0;
    p3 = strchr(p2, '-');
    if (!p3) return 0;
    *p3++ = 0;
    if ((strcmp(p3, "b") != 0) && (strcmp(p3, "w") != 0)) return 0;
    if (!parse_coord_list(p1, b) || !parse_coord_list(p2, w)) return 0;
    if ((b[0] & w[0]) || (b[1] & w[1]) || (b[2] & w[2]) || (b[3] & w[3])) return 0;
    *side = (p3[0] == 'b') ? SIDE_B : SIDE_W;
    return 1;
}

static int has_five_one(const uint64_t m[WORDS])
{
    static const int dr[4] = {0, 1, 1, 1};
    static const int dc[4] = {1, 0, 1, -1};
    int r, c, d, k, rr, cc, ok;
    for (r = 0; r < BS; r++) for (c = 0; c < BS; c++) if (has_bit(m, r * BS + c)) {
        for (d = 0; d < 4; d++) {
            ok = 1;
            for (k = 1; k < 5; k++) {
                rr = r + dr[d] * k;
                cc = c + dc[d] * k;
                if (rr < 0 || rr >= BS || cc < 0 || cc >= BS || !has_bit(m, rr * BS + cc)) { ok = 0; break; }
            }
            if (ok) return 1;
        }
    }
    return 0;
}

static int terminal_of(const uint64_t b[WORDS], const uint64_t w[WORDS])
{
    int t = TERM_NONE;
    if (has_five_one(b)) t |= TERM_BLACK;
    if (has_five_one(w)) t |= TERM_WHITE;
    return t;
}

static int mate_steps(int value)
{
    int a = value < 0 ? -value : value;
    if (a <= MATE_STAR) return -1;
    return MATE_BASE - a;
}

static int total_before(int ply, int value)
{
    int m = mate_steps(value);
    if (m < 0) return -1;
    return (ply - 1) + m;
}

static void init_src_hash(int expected)
{
    int i;
    src_hash_sz = npow2(expected * 2 + 1024);
    src_hash = (int *)xmalloc(sizeof(int) * (size_t)src_hash_sz);
    for (i = 0; i < src_hash_sz; i++) src_hash[i] = -1;
}

static int find_src(const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{
    uint64_t h = hash_pos(b, w, side);
    int i = src_hash[(int)(h & (uint64_t)(src_hash_sz - 1))];
    while (i >= 0) { if (same_pos_src(i, b, w, side)) return i; i = src[i].hash_next; }
    return -1;
}

static void add_src(Src rec)
{
    uint64_t h;
    int bucket, old;
    if (src_n == src_cap) { src_cap = src_cap ? src_cap * 2 : 4096; src = (Src *)xrealloc(src, sizeof(Src) * (size_t)src_cap); }
    old = find_src(rec.black, rec.white, rec.side);
    rec.duplicate_of = old;
    if (old >= 0) src_dup_rows++;
    h = hash_pos(rec.black, rec.white, rec.side);
    bucket = (int)(h & (uint64_t)(src_hash_sz - 1));
    rec.hash_next = src_hash[bucket];
    src[src_n] = rec;
    src_hash[bucket] = src_n;
    src_n++;
}

static void load_source_csv(const char *csv)
{
    FILE *fp = fopen(csv, "rb");
    char line[LINE_BUF], *f[7];
    int line_no = 0;
    if (!fp) die("cannot open input csv");
    init_src_hash(1 << 22);
    while (fgets(line, sizeof(line), fp)) {
        Src r;
        line_no++;
        if (line_no == 1 && strstr(line, "index,key,label,value,depth,bound") != NULL) continue;
        if (!split_csv7(line, f)) { bad_csv_rows++; continue; }
        memset(&r, 0, sizeof(r));
        { int ps = 0; if (!parse_key(f[1], r.black, r.white, &ps)) { bad_key_rows++; continue; } r.side = (unsigned char)ps; }
        r.source_index = atoi(f[0]);
        r.source_line = line_no;
        r.label = (unsigned char)parse_label(f[2]);
        r.value = atoi(f[3]);
        r.depth = atoi(f[4]);
        r.bound = (unsigned char)parse_bound(f[5]);
        r.ply = (unsigned short)(pop_mask(r.black) + pop_mask(r.white));
        r.terminal = (unsigned char)terminal_of(r.black, r.white);
        add_src(r);
    }
    fclose(fp);
}

static void init_node_hash(void)
{
    int i;
    node_hash_sz = 1 << 20;
    node_hash = (int *)xmalloc(sizeof(int) * (size_t)node_hash_sz);
    for (i = 0; i < node_hash_sz; i++) node_hash[i] = -1;
}

static int find_node(const uint64_t b[WORDS], const uint64_t w[WORDS], int side)
{
    uint64_t h = hash_pos(b, w, side);
    int i = node_hash[(int)(h & (uint64_t)(node_hash_sz - 1))];
    while (i >= 0) { if (same_pos_node(i, b, w, side)) return i; i = nodes[i].hash_next; }
    return -1;
}

static int add_node(const uint64_t b[WORDS], const uint64_t w[WORDS], int side, int src_idx, int parent, int move)
{
    Node n;
    uint64_t h;
    int bucket;
    if (node_n == node_cap) { node_cap = node_cap ? node_cap * 2 : 4096; nodes = (Node *)xrealloc(nodes, sizeof(Node) * (size_t)node_cap); }
    memset(&n, 0, sizeof(n));
    copy_mask(n.black, b);
    copy_mask(n.white, w);
    n.side = (unsigned char)side;
    n.src = src_idx;
    n.parent = parent;
    n.move = move;
    n.first_edge = -1;
    n.last_edge = -1;
    n.ply = (unsigned short)(pop_mask(b) + pop_mask(w));
    n.terminal = (unsigned char)terminal_of(b, w);
    if (src_idx >= 0) {
        n.label = src[src_idx].label;
        n.bound = src[src_idx].bound;
        n.value = src[src_idx].value;
        n.depth = src[src_idx].depth;
    } else {
        n.label = LAB_NULL;
        n.bound = BND_NONE;
        n.value = 0;
        n.depth = 0;
    }
    h = hash_pos(b, w, side);
    bucket = (int)(h & (uint64_t)(node_hash_sz - 1));
    n.hash_next = node_hash[bucket];
    nodes[node_n] = n;
    node_hash[bucket] = node_n;
    if (n.ply > max_ply_seen) max_ply_seen = n.ply;
    return node_n++;
}

static void add_edge(int parent, int child, int move, int transpose)
{
    Edge e;
    if (edge_n == edge_cap) { edge_cap = edge_cap ? edge_cap * 2 : 8192; edges = (Edge *)xrealloc(edges, sizeof(Edge) * (size_t)edge_cap); }
    e.parent = parent;
    e.child = child;
    e.move = move;
    e.transpose = (unsigned char)transpose;
    e.next = -1;
    if (nodes[parent].last_edge >= 0) edges[nodes[parent].last_edge].next = edge_n;
    else nodes[parent].first_edge = edge_n;
    nodes[parent].last_edge = edge_n;
    nodes[parent].child_edges++;
    if (transpose) { nodes[child].transpose_in++; transpose_edges++; }
    edges[edge_n++] = e;
}

static void build_h8_graph(void)
{
    uint64_t b[WORDS], w[WORDS], cb[WORDS], cw[WORDS];
    int side, src_root, *queue, qh = 0, qt = 0, p, c, child_src, child_id, trans;
    zero_mask(b); zero_mask(w); set_bit(b, 7 * BS + 7); side = SIDE_W;
    src_root = find_src(b, w, side);
    init_node_hash();
    root_id = add_node(b, w, side, src_root, -1, 7 * BS + 7);
    queue = (int *)xmalloc(sizeof(int) * 1024);
    { int qcap = 1024; queue[qt++] = root_id;
      while (qh < qt) {
        int nid = queue[qh++];
        if (nodes[nid].terminal != TERM_NONE) continue;
        for (p = 0; p < CELLS; p++) {
            if (occ_bit(nodes[nid].black, nodes[nid].white, p)) continue;
            copy_mask(cb, nodes[nid].black); copy_mask(cw, nodes[nid].white);
            if (nodes[nid].side == SIDE_B) { set_bit(cb, p); side = SIDE_W; }
            else { set_bit(cw, p); side = SIDE_B; }
            child_src = find_src(cb, cw, side);
            if (child_src < 0) continue;
            child_id = find_node(cb, cw, side);
            trans = 0;
            if (child_id < 0) {
                child_id = add_node(cb, cw, side, child_src, nid, p);
                if (qt == qcap) { qcap *= 2; queue = (int *)xrealloc(queue, sizeof(int) * (size_t)qcap); }
                queue[qt++] = child_id;
            } else trans = 1;
            add_edge(nid, child_id, p, trans);
        }
      }
    }
    free(queue);
    for (c = 0; c < node_n; c++) nodes[c].keep = KEEP_NO;
}

static void make_path(int id, char *out, size_t cap)
{
    int stack[512], n = 0, x = id, i;
    char c[16];
    out[0] = 0;
    while (x >= 0 && n < 512) { stack[n++] = nodes[x].move; x = nodes[x].parent; }
    for (i = n - 1; i >= 0; i--) {
        if (stack[i] < 0) continue;
        pos_to_coord(stack[i], c);
        if (out[0] && strlen(out) + 2 < cap) strcat(out, " ");
        if (strlen(out) + strlen(c) + 1 < cap) strcat(out, c);
    }
}

static int legal_empty(int id) { return CELLS - (int)nodes[id].ply; }

static int is_wl(int id) { int v = nodes[id].value; return v >= MATE_STAR || v <= -MATE_STAR; }
static int is_finite_wl33(int id, int max_total)
{
    int v = nodes[id].value;
    int t;
    if (!(v > MATE_STAR || v < -MATE_STAR)) return 0;
    t = total_before(nodes[id].ply, v);
    return t >= 0 && t <= max_total;
}

static void clear_keep(void) { int i; for (i = 0; i < node_n; i++) nodes[i].keep = KEEP_NO; }

static void keep_ancestors(int id)
{
    int x = nodes[id].parent;
    while (x >= 0) {
        if (nodes[x].keep == KEEP_NO) nodes[x].keep = KEEP_ANCESTOR;
        x = nodes[x].parent;
    }
}

static int mark_wl_tree(int max_total, int wl33)
{
    int i, k = 0;
    clear_keep();
    nodes[root_id].keep = KEEP_ROOT;
    for (i = 0; i < node_n; i++) {
        int ok = wl33 ? is_finite_wl33(i, max_total) : is_wl(i);
        if (!ok) continue;
        if (i == root_id) nodes[i].keep = KEEP_ROOT;
        else nodes[i].keep = KEEP_TARGET;
        keep_ancestors(i);
        k++;
    }
    return k;
}

static int edge_kept(int e)
{ return nodes[edges[e].parent].keep != KEEP_NO && nodes[edges[e].child].keep != KEEP_NO; }

static void write_tree(const char *fn, int filtered, int max_total)
{
    FILE *fp = fopen(fn, "wb");
    TreeHdr h;
    int i, kept_n = 0, kept_e = 0;
    if (!fp) die("cannot write tree file");
    for (i = 0; i < node_n; i++) if (!filtered || nodes[i].keep != KEEP_NO) kept_n++;
    for (i = 0; i < edge_n; i++) if (!filtered || edge_kept(i)) kept_e++;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, MAGIC, 7);
    h.version = VERSION;
    h.node_count = kept_n;
    h.edge_count = kept_e;
    h.root = root_id;
    h.max_ply = max_ply_seen;
    h.max_total_ply = max_total;
    fwrite(&h, sizeof(h), 1, fp);
    for (i = 0; i < node_n; i++) if (!filtered || nodes[i].keep != KEEP_NO) fwrite(&nodes[i], sizeof(Node), 1, fp);
    for (i = 0; i < edge_n; i++) if (!filtered || edge_kept(i)) fwrite(&edges[i], sizeof(Edge), 1, fp);
    fclose(fp);
}

static void csv_quote(FILE *fp, const char *s) { fputc('"', fp); while (*s) { if (*s == '"') fputc('"', fp); fputc(*s++, fp); } fputc('"', fp); }

static void write_nodes_csv(const char *fn, int filtered)
{
    FILE *fp = fopen(fn, "wb");
    int i;
    char path[PATH_BUF], key[KEY_BUF], mv[16];
    if (!fp) die("cannot write node csv");
    fprintf(fp, "node_id,source_index,source_line,duplicate_source_of,parent,move,ply,side,path,key,label,value,depth,bound,terminal,legal_empty,child_edges,transpose_in,keep_reason,mate_steps,total_ply_before,total_ply_node\n");
    for (i = 0; i < node_n; i++) {
        int ms = mate_steps(nodes[i].value);
        int tb = total_before(nodes[i].ply, nodes[i].value);
        int tn = ms < 0 ? -1 : nodes[i].ply + ms;
        if (filtered && nodes[i].keep == KEEP_NO) continue;
        make_path(i, path, sizeof(path));
        key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, key, sizeof(key));
        if (nodes[i].move >= 0) pos_to_coord(nodes[i].move, mv); else strcpy(mv, "");
        fprintf(fp, "%d,%d,%d,%d,%d,%s,%u,%c,", i,
                nodes[i].src >= 0 ? src[nodes[i].src].source_index : -1,
                nodes[i].src >= 0 ? src[nodes[i].src].source_line : -1,
                nodes[i].src >= 0 ? src[nodes[i].src].duplicate_of : -1,
                nodes[i].parent, mv, (unsigned)nodes[i].ply, nodes[i].side == SIDE_B ? 'b' : 'w');
        csv_quote(fp, path); fputc(',', fp); csv_quote(fp, key);
        fprintf(fp, ",%s,%d,%d,%s,%s,%d,%d,%d,%s,%d,%d,%d\n",
                label_s(nodes[i].label), nodes[i].value, nodes[i].depth, bound_s(nodes[i].bound), term_s(nodes[i].terminal),
                legal_empty(i), nodes[i].child_edges, nodes[i].transpose_in, keep_s(nodes[i].keep), ms, tb, tn);
    }
    fclose(fp);
}

static void write_edges_csv(const char *fn, int filtered)
{
    FILE *fp = fopen(fn, "wb");
    int i;
    char pp[PATH_BUF], cp[PATH_BUF], ep[PATH_BUF], pk[KEY_BUF], ck[KEY_BUF], mv[16];
    if (!fp) die("cannot write edge csv");
    fprintf(fp, "edge_id,parent,child,move,is_transpose,parent_path,child_primary_path,edge_path,parent_key,child_key,parent_side,child_side,parent_ply,child_ply,child_label,child_value,child_depth,child_bound\n");
    for (i = 0; i < edge_n; i++) {
        int p = edges[i].parent, c = edges[i].child;
        if (filtered && !edge_kept(i)) continue;
        make_path(p, pp, sizeof(pp));
        make_path(c, cp, sizeof(cp));
        pos_to_coord(edges[i].move, mv);
        ep[0] = 0;
        append_trunc(ep, sizeof(ep), pp);
        if (pp[0]) append_trunc(ep, sizeof(ep), " ");
        append_trunc(ep, sizeof(ep), mv);
        key_from_masks(nodes[p].black, nodes[p].white, nodes[p].side, pk, sizeof(pk));
        key_from_masks(nodes[c].black, nodes[c].white, nodes[c].side, ck, sizeof(ck));
        fprintf(fp, "%d,%d,%d,%s,%d,", i, p, c, mv, edges[i].transpose ? 1 : 0);
        csv_quote(fp, pp); fputc(',', fp); csv_quote(fp, cp); fputc(',', fp); csv_quote(fp, ep); fputc(',', fp);
        csv_quote(fp, pk); fputc(',', fp); csv_quote(fp, ck);
        fprintf(fp, ",%c,%c,%u,%u,%s,%d,%d,%s\n", nodes[p].side == SIDE_B ? 'b' : 'w', nodes[c].side == SIDE_B ? 'b' : 'w',
                (unsigned)nodes[p].ply, (unsigned)nodes[c].ply, label_s(nodes[c].label), nodes[c].value, nodes[c].depth, bound_s(nodes[c].bound));
    }
    fclose(fp);
}

static void write_summary(const char *fn, int max_total, int wl_targets, int wl33_targets)
{
    FILE *fp = fopen(fn, "wb");
    int i, h8_wl = 0, h8_finite = 0, h8_star = 0, h8_over33 = 0;
    if (!fp) die("cannot write summary");
    for (i = 0; i < node_n; i++) {
        if (is_wl(i)) {
            h8_wl++;
            if (nodes[i].value == MATE_STAR || nodes[i].value == -MATE_STAR) h8_star++;
            else if (is_finite_wl33(i, max_total)) h8_finite++;
            else h8_over33++;
        }
    }
    fprintf(fp, "input_rows=%d\n", src_n);
    fprintf(fp, "duplicate_source_rows=%d\n", src_dup_rows);
    fprintf(fp, "bad_csv_rows=%d\n", bad_csv_rows);
    fprintf(fp, "bad_key_rows=%d\n", bad_key_rows);
    fprintf(fp, "h8_nodes=%d\n", node_n);
    fprintf(fp, "h8_edges=%d\n", edge_n);
    fprintf(fp, "h8_transpose_edges=%d\n", transpose_edges);
    fprintf(fp, "h8_max_ply=%d\n", max_ply_seen);
    fprintf(fp, "h8_wl_nodes=%d\n", h8_wl);
    fprintf(fp, "wl_targets=%d\n", wl_targets);
    fprintf(fp, "wl33_targets=%d\n", wl33_targets);
    fprintf(fp, "wl33_finite_kept=%d\n", h8_finite);
    fprintf(fp, "wl33_star_removed=%d\n", h8_star);
    fprintf(fp, "wl33_over_%d_removed=%d\n", max_total, h8_over33);
    fprintf(fp, "total_rule=total_ply_before=(ply-1)+(30001-abs(value)); depth_not_used\n");
    fclose(fp);
}

static void run_pipeline(const char *csv, int max_total)
{
    int wl_targets, wl33_targets;
    fprintf(stderr, "loading %s ...\n", csv);
    load_source_csv(csv);
    fprintf(stderr, "source rows=%d duplicates=%d bad_csv=%d bad_key=%d\n", src_n, src_dup_rows, bad_csv_rows, bad_key_rows);
    fprintf(stderr, "building H8 graph ...\n");
    build_h8_graph();
    fprintf(stderr, "h8 nodes=%d edges=%d transposes=%d max_ply=%d\n", node_n, edge_n, transpose_edges, max_ply_seen);
    write_tree("h8.tree", 0, max_total);
    write_nodes_csv("h8.csv", 0);
    write_edges_csv("h8_edges.csv", 0);
    wl_targets = mark_wl_tree(max_total, 0);
    write_tree("wl.tree", 1, max_total);
    write_nodes_csv("wl.csv", 1);
    write_edges_csv("wl_edges.csv", 1);
    wl33_targets = mark_wl_tree(max_total, 1);
    write_tree("wl33.tree", 1, max_total);
    write_nodes_csv("wl33.csv", 1);
    write_edges_csv("wl33_edges.csv", 1);
    write_summary("h8_pipeline_summary.txt", max_total, wl_targets, wl33_targets);
    fprintf(stderr, "done. outputs: h8.tree/csv, wl.tree/csv, wl33.tree/csv, h8_pipeline_summary.txt\n");
}

static void usage(const char *argv0)
{
    fprintf(stderr, "usage: %s rapfi_with_depth.csv [--max-total-ply 33]\n", argv0);
}

int main(int argc, char **argv)
{
    int max_total = 33;
    int i;
    if (argc < 2) { usage(argv[0]); return 2; }
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) max_total = atoi(argv[++i]);
        else { usage(argv[0]); return 2; }
    }
    if (max_total < 1 || max_total > 225) die("bad --max-total-ply");
    run_pipeline(argv[1], max_total);
    return 0;
}
