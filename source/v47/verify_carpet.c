#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <limits.h>
#include <time.h>

#define BS 15
#define CELLS 225
#define WORDS 4
#define LINE_BUF 16384
#define KEY_BUF 16384
#define PATH_BUF 8192
#define MAGIC "G33STB2"
#define VERSION 2
#if defined(__GNUC__)
#define UNUSED_FN __attribute__((unused))
#else
#define UNUSED_FN
#endif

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
#define KEEP_PROOF 4
#define PROOF_UNKNOWN 0
#define PROOF_VISITING 1
#define PROOF_OK 2
#define PROOF_FAIL 3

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
    unsigned char proof_state;
    unsigned char proof_via_sym;
    int duplicate_of;
    int canonical_of;
    int selected_child;
    int proof_size;
    int proof_fail_code;
    uint64_t canon_hash;
} Node;

typedef struct {
    int parent;
    int child;
    int move;
    int next;
    unsigned char transpose;
} Edge;

typedef struct {
    int nodes;
    int exact_classes;
    int exact_duplicates;
    int symmetry_classes;
    int symmetry_duplicates;
} Audit;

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

static Src *src = NULL;
static int src_n = 0, src_cap = 0;
static int *src_hash = NULL, src_hash_sz = 0;
static int src_dup_rows = 0, bad_csv_rows = 0, bad_key_rows = 0;

static Node *nodes = NULL;
static Edge *edges = NULL;
static int node_n = 0, node_cap = 0, edge_n = 0, edge_cap = 0;
static int *node_hash = NULL, node_hash_sz = 0;
static int root_id = -1, max_ply_seen = 0, transpose_edges = 0;
static unsigned char *wl33p_keep = NULL, *wl33w_keep = NULL;
static int *rep_of = NULL, *class_next = NULL, *class_head = NULL;
static int symmetry_classes = 0;
static Audit audit_h8, audit_wl, audit_wl33, audit_wl33p, audit_wl33w;
static int proofdir_removed = 0, wl33p_targets = 0;
static int l_leaf_removed = 0, l_leaf_prune_rounds = 0;
static int proof_nodes = 0, proof_edges_count = 0, proof_failures = 0, proof_root_ok = 0;
static int proof_w_nodes = 0, proof_l_nodes = 0, proof_w_leaf_ok = 0;
static int proof_sym_candidate_edges = 0, proof_direct_candidate_edges = 0;
static int proof_l_total_violation = 0, proof_l_equal_violation = 0;
static int proof_l_total_eq_parent = 0, proof_l_total_gt_parent = 0;
static int proof_ignore_bad_leaf_w = 0;
static int proof_strict_parent_total_budget = 1; /* v46: total budget is strict. child_total must never exceed parent_total. */
static int proof_over_parent_l_repaired = 0;
static int proof_over_l_w_repaired = 0;
static int bw_wl_strict_invalid_l_seen = 0;
static int bw_wl_strict_invalid_w_removed = 0;
static int bw_wl_strict_root_w_invalid = 0; /* v47: should stay 0; we no longer invalidate parent W. */
static int bw_wl_bad_lw_pairs_seen = 0;
static int bw_wl_bad_wl_edges_seen = 0;
static int bw_wl_bad_wl_edges_removed = 0;
static int bw_wl_removed_selected_w_shared_kept = 0;
static int prune_rounds = 0;
static int prune_removed_l_total = 0;
static int prune_removed_w_total = 0;
static int prune_removed_unreachable_total = 0;
static int prune_final_nodes = 0;
static int prune_final_edges = 0;
static int proof_use_symmetry_candidates = 0; /* v41+: proof must use actual parent->child edges only. */
static unsigned char *edge_keep_override = NULL;
static int bw_removed_w_edges = 0;
static int bw_l_nodes_with_w = 0;
static int bw_l_nodes_without_w = 0;
static int bw_final_nodes = 0;
static int bw_final_edges = 0;
static int bw_wl_rounds = 0;
static int bw_wl_removed_l_total = 0;
static int bw_wl_removed_w_total = 0;
static int bw_wl_removed_unreachable_total = 0;
static int bw_wl_final_nodes = 0;
static int bw_wl_final_edges = 0;
static int proof_ignored_l_defenses = 0;
static int proof_ignored_l_due_slow_w = 0;
static int proof_ignored_l_no_w = 0;
static int h8_direct_source_hits = 0, h8_sym_source_hits = 0, h8_missing_source_children = 0;
static unsigned char *wl33_keep = NULL, *wl33ws_keep = NULL;
static int csv_h8_rows = 0, csv_wl_rows = 0;
static int csv_wl33_source_rows = 0, csv_wl33_variant_nodes = 0, csv_wl33_variant_duplicates = 0;
static int wl33ws_targets = 0, wl33ws_sym_duplicates_removed = 0;
static int csv_wl33_reachable_nodes = 0, csv_wl33_reachable_edges = 0;
static int csv_wl33_unreachable_nodes = 0;
static time_t progress_last = 0;

static void progress_msg(const char *stage, int done, int total);
static void write_tree(const char *fn, int filtered, int max_total);
static void write_nodes_csv(const char *fn, int filtered);
static void write_edges_csv(const char *fn, int filtered);
static void load_tree_file(const char *fn);
static void proof_current_tree(const char *tree_name, int max_total);
static void die(const char *s) { fprintf(stderr, "error: %s\n", s); exit(1); }
static void *xmalloc(size_t n) { void *p = malloc(n ? n : 1); if (!p) die("out of memory"); return p; }
static void *xrealloc(void *p, size_t n) { void *q = realloc(p, n ? n : 1); if (!q) die("out of memory"); return q; }
static int npow2(int x) { int p = 1; while (p < x && p < 0x40000000) p <<= 1; return p; }

static void zero_mask(uint64_t m[WORDS]) { int i; for (i = 0; i < WORDS; i++) m[i] = 0; }
static void copy_mask(uint64_t d[WORDS], const uint64_t s[WORDS]) { int i; for (i = 0; i < WORDS; i++) d[i] = s[i]; }
static int same_mask(const uint64_t a[WORDS], const uint64_t b[WORDS]) { int i; for (i = 0; i < WORDS; i++) if (a[i] != b[i]) return 0; return 1; }
static int has_bit(const uint64_t m[WORDS], int p) { return (int)((m[p >> 6] >> (p & 63)) & 1ULL); }
static void set_bit(uint64_t m[WORDS], int p) { m[p >> 6] |= (1ULL << (p & 63)); }
static void clear_bit(uint64_t m[WORDS], int p) { m[p >> 6] &= ~(1ULL << (p & 63)); }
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
    if (x == KEEP_PROOF) return "proof";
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


static int sym_pos(int t, int p)
{
    int r = p / BS, c = p % BS, nr = r, nc = c;
    switch (t) {
        case 0: nr = r; nc = c; break;                 /* identity */
        case 1: nr = c; nc = BS - 1 - r; break;         /* rot90 */
        case 2: nr = BS - 1 - r; nc = BS - 1 - c; break;/* rot180 */
        case 3: nr = BS - 1 - c; nc = r; break;         /* rot270 */
        case 4: nr = r; nc = BS - 1 - c; break;         /* mirror vertical */
        case 5: nr = BS - 1 - r; nc = c; break;         /* mirror horizontal */
        case 6: nr = c; nc = r; break;                  /* main diagonal */
        case 7: nr = BS - 1 - c; nc = BS - 1 - r; break;/* anti diagonal */
    }
    return nr * BS + nc;
}


static void transform_mask(const uint64_t srcm[WORDS], uint64_t dstm[WORDS], int t)
{
    int p;
    zero_mask(dstm);
    for (p = 0; p < CELLS; p++) if (has_bit(srcm, p)) set_bit(dstm, sym_pos(t, p));
}

static void transform_pos_masks(const uint64_t b[WORDS], const uint64_t w[WORDS], int t, uint64_t ob[WORDS], uint64_t ow[WORDS])
{
    transform_mask(b, ob, t);
    transform_mask(w, ow, t);
}

static uint64_t fnv1a_str(const char *s)
{
    uint64_t h = 1469598103934665603ULL;
    while (*s) { h ^= (unsigned char)*s++; h *= 1099511628211ULL; }
    return h;
}

static void canonical_key_from_masks(const uint64_t b[WORDS], const uint64_t w[WORDS], int side, char *out, size_t cap, int *best_t)
{
    char k[KEY_BUF], best[KEY_BUF];
    uint64_t tb[WORDS], tw[WORDS];
    int t;
    best[0] = 0;
    if (best_t) *best_t = 0;
    for (t = 0; t < 8; t++) {
        transform_pos_masks(b, w, t, tb, tw);
        key_from_masks(tb, tw, side, k, sizeof(k));
        if (t == 0 || strcmp(k, best) < 0) {
            strncpy(best, k, sizeof(best) - 1);
            best[sizeof(best) - 1] = 0;
            if (best_t) *best_t = t;
        }
    }
    strncpy(out, best, cap - 1);
    out[cap - 1] = 0;
}


static int stage_selected(int i, const unsigned char *mask, int current_keep)
{
    if (mask) return mask[i] ? 1 : 0;
    if (current_keep) return nodes[i].keep != KEEP_NO;
    return 1;
}

static void audit_stage(Audit *a, const unsigned char *mask, int current_keep)
{
    int i, pass, bucket, sz, cur;
    int *hash_exact, *next_exact, *hash_sym, *next_sym;
    char key[KEY_BUF], key2[KEY_BUF];
    uint64_t h;
    memset(a, 0, sizeof(*a));
    sz = npow2(node_n * 2 + 1024);
    hash_exact = (int *)xmalloc(sizeof(int) * (size_t)sz);
    next_exact = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    hash_sym = (int *)xmalloc(sizeof(int) * (size_t)sz);
    next_sym = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    for (i = 0; i < sz; i++) { hash_exact[i] = -1; hash_sym[i] = -1; }
    for (i = 0; i < node_n; i++) { next_exact[i] = -1; next_sym[i] = -1; }

    for (i = 0; i < node_n; i++) if (stage_selected(i, mask, current_keep)) {
        a->nodes++;
        key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, key, sizeof(key));
        h = fnv1a_str(key);
        bucket = (int)(h & (uint64_t)(sz - 1));
        pass = 0;
        for (cur = hash_exact[bucket]; cur >= 0; cur = next_exact[cur]) {
            key_from_masks(nodes[cur].black, nodes[cur].white, nodes[cur].side, key2, sizeof(key2));
            if (strcmp(key, key2) == 0) { pass = 1; break; }
        }
        if (pass) a->exact_duplicates++;
        else { next_exact[i] = hash_exact[bucket]; hash_exact[bucket] = i; a->exact_classes++; }

        canonical_key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, key, sizeof(key), NULL);
        h = fnv1a_str(key);
        bucket = (int)(h & (uint64_t)(sz - 1));
        pass = 0;
        for (cur = hash_sym[bucket]; cur >= 0; cur = next_sym[cur]) {
            canonical_key_from_masks(nodes[cur].black, nodes[cur].white, nodes[cur].side, key2, sizeof(key2), NULL);
            if (strcmp(key, key2) == 0) { pass = 1; break; }
        }
        if (pass) a->symmetry_duplicates++;
        else { next_sym[i] = hash_sym[bucket]; hash_sym[bucket] = i; a->symmetry_classes++; }
    }
    free(hash_exact); free(next_exact); free(hash_sym); free(next_sym);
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


static int node_total(int id)
{
    return total_before(nodes[id].ply, nodes[id].value);
}

static int is_finite_w(int id) { return nodes[id].value < -MATE_STAR && node_total(id) >= 0; }
static int is_finite_l(int id) { return nodes[id].value >  MATE_STAR && node_total(id) >= 0; }

/* Proof direction for black win:
   side=w means black has just moved, so only W is meaningful.
   side=b means white has just moved, so only L is meaningful.
   Reverse finite nodes, side=w+L and side=b+W, are removed before L-leaf pruning. */
static int is_proof_direction_node(int id)
{
    if (is_finite_w(id)) return nodes[id].side == SIDE_W;
    if (is_finite_l(id)) return nodes[id].side == SIDE_B;
    return 1;
}

static int is_reverse_finite_node(int id)
{
    return (is_finite_l(id) && nodes[id].side == SIDE_W) ||
           (is_finite_w(id) && nodes[id].side == SIDE_B);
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

static int source_score_for_actual(int src_idx, int actual_ply)
{
    int v, ms;
    if (src_idx < 0) return INT_MAX;
    v = src[src_idx].value;
    ms = mate_steps(v);
    if (ms < 0) return INT_MAX / 2;
    return (actual_ply - 1) + ms;
}

static int better_sym_source(int best, int cand, int best_t, int cand_t, int actual_ply)
{
    int bs, cs;
    if (cand < 0) return best;
    if (best < 0) return cand;
    /* Prefer finite values with smaller total budget. If equal, prefer exact orientation. */
    bs = source_score_for_actual(best, actual_ply);
    cs = source_score_for_actual(cand, actual_ply);
    if (cs != bs) return (cs < bs) ? cand : best;
    if (cand_t == 0 && best_t != 0) return cand;
    return best;
}

static int find_src_sym(const uint64_t b[WORDS], const uint64_t w[WORDS], int side, int *out_transform)
{
    int t, idx, best = -1, best_t = -1;
    uint64_t tb[WORDS], tw[WORDS];
    int actual_ply = pop_mask(b) + pop_mask(w);
    for (t = 0; t < 8; t++) {
        transform_pos_masks(b, w, t, tb, tw);
        idx = find_src(tb, tw, side);
        if (idx >= 0) {
            if (best < 0) {
                best = idx;
                best_t = t;
            } else if (idx != best) {
                int chosen = better_sym_source(best, idx, best_t, t, actual_ply);
                if (chosen == idx) { best = idx; best_t = t; }
            }
        }
    }
    if (out_transform) *out_transform = best_t;
    return best;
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
    n.duplicate_of = -1;
    n.canonical_of = -1;
    n.selected_child = -1;
    n.proof_size = 0;
    n.proof_fail_code = 0;
    n.canon_hash = 0;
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


static int better_node_src(int old_node, int cand_src, int cand_transform)
{
    int old_src = nodes[old_node].src;
    int ply = nodes[old_node].ply;
    int old_score, cand_score;
    if (cand_src < 0) return 0;
    if (old_src < 0) return 1;
    old_score = source_score_for_actual(old_src, ply);
    cand_score = source_score_for_actual(cand_src, ply);
    if (cand_score != old_score) return cand_score < old_score;
    if (cand_transform == 0 && nodes[old_node].proof_via_sym) return 1;
    if (src[cand_src].bound == BND_EXACT && nodes[old_node].bound != BND_EXACT) return 1;
    if (src[cand_src].source_line < src[old_src].source_line) return 1;
    return 0;
}

static int add_or_update_node_from_src(const uint64_t b[WORDS], const uint64_t w[WORDS], int side, int src_idx, int transform_id)
{
    int id = find_node(b, w, side);
    if (id >= 0) {
        csv_wl33_variant_duplicates++;
        if (better_node_src(id, src_idx, transform_id)) {
            nodes[id].src = src_idx;
            nodes[id].label = src[src_idx].label;
            nodes[id].bound = src[src_idx].bound;
            nodes[id].value = src[src_idx].value;
            nodes[id].depth = src[src_idx].depth;
            nodes[id].proof_via_sym = (transform_id == 0) ? 0 : 1;
        }
        return id;
    }
    id = add_node(b, w, side, src_idx, -1, -1);
    nodes[id].proof_via_sym = (transform_id == 0) ? 0 : 1;
    csv_wl33_variant_nodes++;
    return id;
}

static int is_finite_wl33(int id, int max_total);

static int src_is_finite_wl33(int si, int max_total)
{
    int v = src[si].value;
    int t;
    if (!(v > MATE_STAR || v < -MATE_STAR)) return 0;
    t = total_before(src[si].ply, v);
    return t >= 0 && t <= max_total;
}

static void reset_graph_storage(void)
{
    int i;
    node_n = edge_n = 0;
    max_ply_seen = 0;
    transpose_edges = 0;
    root_id = -1;
    if (node_hash) { free(node_hash); node_hash = NULL; node_hash_sz = 0; }
    init_node_hash();
    for (i = 0; i < edge_cap; i++) { ; }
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

static void UNUSED_FN build_h8_graph(void)
{
    uint64_t b[WORDS], w[WORDS], cb[WORDS], cw[WORDS];
    int side, src_root, *queue, qh = 0, qt = 0, p, c, child_src, child_id, trans, tf;
    zero_mask(b); zero_mask(w); set_bit(b, 7 * BS + 7); side = SIDE_W;
    src_root = find_src_sym(b, w, side, &tf);
    init_node_hash();
    root_id = add_node(b, w, side, src_root, -1, 7 * BS + 7);
    if (tf == 0) h8_direct_source_hits++; else if (tf > 0) h8_sym_source_hits++;
    queue = (int *)xmalloc(sizeof(int) * 1024);
    { int qcap = 1024; queue[qt++] = root_id;
      while (qh < qt) {
        int nid = queue[qh++];
        if ((qh % 20000) == 0) progress_msg("build_h8_sym", qh, qt);
        if (nodes[nid].terminal != TERM_NONE) continue;
        for (p = 0; p < CELLS; p++) {
            if (occ_bit(nodes[nid].black, nodes[nid].white, p)) continue;
            copy_mask(cb, nodes[nid].black); copy_mask(cw, nodes[nid].white);
            if (nodes[nid].side == SIDE_B) { set_bit(cb, p); side = SIDE_W; }
            else { set_bit(cw, p); side = SIDE_B; }
            child_src = find_src_sym(cb, cw, side, &tf);
            if (child_src < 0) { h8_missing_source_children++; continue; }
            child_id = find_node(cb, cw, side);
            trans = 0;
            if (child_id < 0) {
                child_id = add_node(cb, cw, side, child_src, nid, p);
                if (tf == 0) h8_direct_source_hits++; else if (tf > 0) h8_sym_source_hits++;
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



static void filter_wl33_nodes_from_csv(int max_total)
{
    uint64_t b[WORDS], w[WORDS], tb[WORDS], tw[WORDS];
    int i, t, side, src_root;

    reset_graph_storage();
    csv_wl33_source_rows = csv_wl33_variant_nodes = csv_wl33_variant_duplicates = 0;
    csv_wl33_reachable_nodes = csv_wl33_reachable_edges = csv_wl33_unreachable_nodes = 0;
    h8_direct_source_hits = h8_sym_source_hits = h8_missing_source_children = 0;

    /* Root H8. */
    zero_mask(b); zero_mask(w); set_bit(b, 7 * BS + 7); side = SIDE_W;
    src_root = find_src_sym(b, w, side, &t);
    if (src_root < 0) die("H8 root not found in source csv");
    root_id = add_or_update_node_from_src(b, w, side, src_root, t < 0 ? 0 : t);
    nodes[root_id].move = 7 * BS + 7;
    nodes[root_id].parent = -1;

    /* CSV-only filter: strict finite W/L within max_total; expand each hit by 8 symmetries.
       No tree edges are built here. This avoids the expensive full H8 graph. */
    for (i = 0; i < src_n; i++) {
        if ((i % 200000) == 0) progress_msg("filter_csv_wl33", i, src_n);
        if (!has_bit(src[i].black, 7 * BS + 7)) continue;
        if (!src_is_finite_wl33(i, max_total)) continue;
        csv_wl33_source_rows++;
        for (t = 0; t < 8; t++) {
            transform_pos_masks(src[i].black, src[i].white, t, tb, tw);
            add_or_update_node_from_src(tb, tw, src[i].side, i, t);
        }
    }

    if (!wl33_keep) wl33_keep = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) {
        wl33_keep[i] = is_finite_wl33(i, max_total) ? 1 : 0;
        nodes[i].keep = wl33_keep[i] ? ((i == root_id) ? KEEP_ROOT : KEEP_TARGET) : KEEP_NO;
        nodes[i].parent = -2;
        nodes[i].move = -1;
    }
    if (wl33_keep[root_id]) { nodes[root_id].parent = -1; nodes[root_id].move = 7 * BS + 7; nodes[root_id].keep = KEEP_ROOT; }
}


static void mark_l_nodes_with_valid_w_child(const unsigned char *mask, unsigned char *has_w_child)
{
    uint64_t pb[WORDS], pw[WORDS];
    int i, p, par;
    for (i = 0; i < node_n; i++) has_w_child[i] = 0;
    if (!mask) return;

    /* A W node has side=w, so the last move was black.  Any parent L is obtained by
       removing one black stone and setting side=b.  This is much faster than enumerating
       all empty moves from every L node. */
    for (i = 0; i < node_n; i++) {
        if (!mask[i] || !is_finite_w(i)) continue;
        for (p = 0; p < CELLS; p++) if (has_bit(nodes[i].black, p)) {
            copy_mask(pb, nodes[i].black);
            copy_mask(pw, nodes[i].white);
            clear_bit(pb, p);
            par = find_node(pb, pw, SIDE_B);
            if (par >= 0 && mask[par] && is_finite_l(par)) has_w_child[par] = 1;
        }
    }
}

static int filter_wl33p_nodes(int max_total)
{
    int i, targets = 0;
    proofdir_removed = 0;
    if (!wl33p_keep) wl33p_keep = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) {
        unsigned char keep = 0;
        if (wl33_keep && wl33_keep[i] && is_finite_wl33(i, max_total)) {
            if (is_reverse_finite_node(i)) proofdir_removed++;
            else if (is_proof_direction_node(i)) keep = 1;
        }
        wl33p_keep[i] = keep;
        nodes[i].keep = keep ? ((i == root_id) ? KEEP_ROOT : KEEP_TARGET) : KEEP_NO;
        if (keep) targets++;
    }
    wl33p_targets = targets;
    return targets;
}

static int filter_wl33w_nodes(int max_total)
{
    int i, removed = 0, targets = 0;
    unsigned char *has_w_child;
    (void)max_total;
    if (!wl33p_keep) filter_wl33p_nodes(max_total);
    if (!wl33w_keep) wl33w_keep = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) wl33w_keep[i] = wl33p_keep[i];

    has_w_child = (unsigned char *)xmalloc((size_t)node_n);
    mark_l_nodes_with_valid_w_child(wl33p_keep, has_w_child);

    /* CSV-level L-leaf removal: an L node survives only if at least one finite W child
       exists in the current wl33p set. */
    for (i = 0; i < node_n; i++) {
        if (!wl33w_keep[i]) continue;
        if (is_finite_l(i) && !has_w_child[i]) {
            wl33w_keep[i] = 0;
            removed++;
        }
    }
    free(has_w_child);
    l_leaf_removed = removed;
    l_leaf_prune_rounds = removed ? 1 : 0;
    for (i = 0; i < node_n; i++) {
        nodes[i].keep = wl33w_keep[i] ? ((i == root_id) ? KEEP_ROOT : KEEP_TARGET) : KEEP_NO;
        if (wl33w_keep[i]) targets++;
    }
    return targets;
}

static int better_rep_for_ws(int old_id, int cand_id)
{
    int ot = total_before(nodes[old_id].ply, nodes[old_id].value);
    int ct = total_before(nodes[cand_id].ply, nodes[cand_id].value);
    if (ot < 0) return 1;
    if (ct < 0) return 0;
    if (ct != ot) return ct < ot;
    if (!nodes[cand_id].proof_via_sym && nodes[old_id].proof_via_sym) return 1;
    if (nodes[cand_id].depth != nodes[old_id].depth) return nodes[cand_id].depth > nodes[old_id].depth;
    return cand_id < old_id;
}

static int filter_wl33ws_nodes(void)
{
    int i, cur, bucket, sz, targets = 0;
    int *hash, *next;
    char key[KEY_BUF], key2[KEY_BUF];
    uint64_t h;
    if (!wl33w_keep) die("wl33w missing before ws");
    if (!wl33ws_keep) wl33ws_keep = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) { wl33ws_keep[i] = 0; nodes[i].canonical_of = -1; }
    sz = npow2(node_n * 2 + 1024);
    hash = (int *)xmalloc(sizeof(int) * (size_t)sz);
    next = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    for (i = 0; i < sz; i++) hash[i] = -1;
    for (i = 0; i < node_n; i++) next[i] = -1;

    for (i = 0; i < node_n; i++) if (wl33w_keep[i]) {
        int rep = -1;
        canonical_key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, key, sizeof(key), NULL);
        h = fnv1a_str(key);
        bucket = (int)(h & (uint64_t)(sz - 1));
        for (cur = hash[bucket]; cur >= 0; cur = next[cur]) {
            canonical_key_from_masks(nodes[cur].black, nodes[cur].white, nodes[cur].side, key2, sizeof(key2), NULL);
            if (strcmp(key, key2) == 0) { rep = cur; break; }
        }
        if (rep < 0) {
            next[i] = hash[bucket];
            hash[bucket] = i;
            wl33ws_keep[i] = 1;
            nodes[i].canonical_of = i;
            targets++;
        } else if (better_rep_for_ws(rep, i)) {
            wl33ws_keep[rep] = 0;
            nodes[rep].canonical_of = i;
            next[i] = hash[bucket];
            hash[bucket] = i;
            wl33ws_keep[i] = 1;
            nodes[i].canonical_of = i;
            wl33ws_sym_duplicates_removed++;
        } else {
            nodes[i].canonical_of = rep;
            wl33ws_sym_duplicates_removed++;
        }
    }
    for (i = 0; i < node_n; i++) {
        nodes[i].keep = wl33ws_keep[i] ? ((i == root_id) ? KEEP_ROOT : KEEP_TARGET) : KEEP_NO;
    }
    free(hash); free(next);
    wl33ws_targets = targets;
    return targets;
}

static void clear_edges_and_adjacency(void)
{
    int i;
    edge_n = 0;
    transpose_edges = 0;
    edge_keep_override = NULL;
    for (i = 0; i < node_n; i++) {
        nodes[i].first_edge = -1;
        nodes[i].last_edge = -1;
        nodes[i].child_edges = 0;
        nodes[i].transpose_in = 0;
        nodes[i].parent = -2;
        nodes[i].move = -1;
    }
}

static void add_parent_edges_from_children(const unsigned char *mask)
{
    uint64_t pb[WORDS], pw[WORDS];
    int i, p, par, move;
    for (i = 0; i < node_n; i++) {
        if ((i % 20000) == 0) progress_msg("build_edges_from_children", i, node_n);
        if (!mask[i]) continue;
        if (i == root_id) continue;
        if (nodes[i].side == SIDE_W) {
            /* Last move was black; parent side is b. */
            for (p = 0; p < CELLS; p++) if (has_bit(nodes[i].black, p)) {
                copy_mask(pb, nodes[i].black); copy_mask(pw, nodes[i].white);
                clear_bit(pb, p);
                par = find_node(pb, pw, SIDE_B);
                if (par >= 0 && mask[par]) { move = p; add_edge(par, i, move, 0); }
            }
        } else {
            /* Last move was white; parent side is w. */
            for (p = 0; p < CELLS; p++) if (has_bit(nodes[i].white, p)) {
                copy_mask(pb, nodes[i].black); copy_mask(pw, nodes[i].white);
                clear_bit(pw, p);
                par = find_node(pb, pw, SIDE_W);
                if (par >= 0 && mask[par]) { move = p; add_edge(par, i, move, 0); }
            }
        }
    }
}

static void build_wl33w_tree_from_filter(void)
{
    int i;
    int *queue, qh = 0, qt = 0, qcap = 1024;
    unsigned char *reachable;

    clear_edges_and_adjacency();
    if (!wl33w_keep) die("wl33w filter missing");

    add_parent_edges_from_children(wl33w_keep);

    reachable = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) { reachable[i] = 0; nodes[i].keep = KEEP_NO; }
    if (!wl33w_keep[root_id]) die("root not in wl33w filter");
    queue = (int *)xmalloc(sizeof(int) * (size_t)qcap);
    reachable[root_id] = 1;
    nodes[root_id].parent = -1;
    nodes[root_id].move = 7 * BS + 7;
    queue[qt++] = root_id;
    while (qh < qt) {
        int id = queue[qh++], e;
        for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) {
            int c = edges[e].child;
            if (!wl33w_keep[c]) continue;
            if (!reachable[c]) {
                reachable[c] = 1;
                nodes[c].parent = id;
                nodes[c].move = edges[e].move;
                if (qt == qcap) { qcap *= 2; queue = (int *)xrealloc(queue, sizeof(int) * (size_t)qcap); }
                queue[qt++] = c;
            } else {
                edges[e].transpose = 1;
                nodes[c].transpose_in++;
                transpose_edges++;
            }
        }
    }
    free(queue);

    csv_wl33_reachable_nodes = csv_wl33_reachable_edges = csv_wl33_unreachable_nodes = 0;
    for (i = 0; i < node_n; i++) {
        if (reachable[i]) {
            nodes[i].keep = (i == root_id) ? KEEP_ROOT : KEEP_TARGET;
            csv_wl33_reachable_nodes++;
        } else {
            nodes[i].keep = KEEP_NO;
            if (wl33w_keep[i]) csv_wl33_unreachable_nodes++;
        }
        wl33w_keep[i] = reachable[i];
    }
    for (i = 0; i < edge_n; i++) if (nodes[edges[i].parent].keep != KEEP_NO && nodes[edges[i].child].keep != KEEP_NO) csv_wl33_reachable_edges++;
    free(reachable);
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

static int keep_ancestors_if_old_kept(int id, const unsigned char *old)
{
    int stack[512], n = 0, x = nodes[id].parent, i;
    while (x >= 0 && n < 512) {
        if (old && old[x] == KEEP_NO) return 0;
        stack[n++] = x;
        x = nodes[x].parent;
    }
    if (x >= 0) return 0;
    for (i = n - 1; i >= 0; i--) {
        x = stack[i];
        if (x == root_id) nodes[x].keep = KEEP_ROOT;
        else if (nodes[x].keep == KEEP_NO) nodes[x].keep = KEEP_ANCESTOR;
    }
    return 1;
}

static int UNUSED_FN mark_wl_tree(int max_total, int wl33)
{
    int i, k = 0;
    clear_keep();
    for (i = 0; i < node_n; i++) {
        int ok = wl33 ? is_finite_wl33(i, max_total) : is_wl(i);
        if (!ok) continue;
        nodes[i].keep = (i == root_id) ? KEEP_ROOT : KEEP_TARGET;
        if (!wl33) keep_ancestors(i); /* wl keeps context; wl33 is strict: no >33 ancestors. */
        k++;
    }
    return k;
}

static int kept_child_count(int id)
{
    int e, c = 0;
    for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) if (nodes[edges[e].child].keep != KEEP_NO) c++;
    return c;
}

static int UNUSED_FN mark_wl33_proof_direction(int max_total)
{
    int i, targets = 0;
    clear_keep();
    proofdir_removed = 0;
    for (i = 0; i < node_n; i++) {
        if (wl33_keep && !wl33_keep[i]) continue;
        if (!is_finite_wl33(i, max_total)) continue;
        if (is_reverse_finite_node(i)) { proofdir_removed++; continue; }
        if (!is_proof_direction_node(i)) continue;
        nodes[i].keep = (i == root_id) ? KEEP_ROOT : KEEP_TARGET;
        targets++;
    }
    if (!wl33p_keep) wl33p_keep = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) wl33p_keep[i] = (nodes[i].keep != KEEP_NO) ? 1 : 0;
    wl33p_targets = targets;
    return targets;
}

static int UNUSED_FN mark_wl33_no_l_leaves(int max_total)
{
    int i, changed, removed_total = 0, targets = 0;
    if (!wl33p_keep) mark_wl33_proof_direction(max_total);
    for (i = 0; i < node_n; i++) nodes[i].keep = (wl33p_keep && wl33p_keep[i]) ? KEEP_TARGET : KEEP_NO;
    if (nodes[root_id].keep != KEEP_NO) nodes[root_id].keep = KEEP_ROOT;

    do {
        changed = 0;
        for (i = 0; i < node_n; i++) {
            if (nodes[i].keep == KEEP_NO) continue;
            if (is_finite_l(i) && kept_child_count(i) == 0) {
                nodes[i].keep = KEEP_NO;
                removed_total++;
                changed = 1;
            }
        }
        if (changed) l_leaf_prune_rounds++;
    } while (changed);

    /* Rebuild ancestor closure from remaining finite proof-direction targets,
       but never revive nodes removed by wl33p or by L-leaf pruning. */
    {
        unsigned char *old = (unsigned char *)xmalloc((size_t)node_n);
        for (i = 0; i < node_n; i++) old[i] = nodes[i].keep;
        clear_keep();
        if (old[root_id] != KEEP_NO) nodes[root_id].keep = KEEP_ROOT;
        for (i = 0; i < node_n; i++) {
            if (old[i] == KEEP_NO) continue;
            if (!is_finite_wl33(i, max_total)) continue;
            if (!is_proof_direction_node(i)) continue;
            if (!keep_ancestors_if_old_kept(i, old)) continue;
            nodes[i].keep = (i == root_id) ? KEEP_ROOT : KEEP_TARGET;
            targets++;
        }
        free(old);
    }
    l_leaf_removed = removed_total;
    if (!wl33w_keep) wl33w_keep = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) wl33w_keep[i] = (nodes[i].keep != KEEP_NO) ? 1 : 0;
    return targets;
}

static int build_symmetry_classes_for_wl33w(void)
{
    int i, bucket, sz, classes = 0;
    int *hash, *next;
    char key[KEY_BUF], key2[KEY_BUF];
    uint64_t h;
    sz = npow2(node_n * 2 + 1024);
    hash = (int *)xmalloc(sizeof(int) * (size_t)sz);
    next = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    rep_of = (int *)xrealloc(rep_of, sizeof(int) * (size_t)node_n);
    class_next = (int *)xrealloc(class_next, sizeof(int) * (size_t)node_n);
    class_head = (int *)xrealloc(class_head, sizeof(int) * (size_t)node_n);
    for (i = 0; i < sz; i++) hash[i] = -1;
    for (i = 0; i < node_n; i++) {
        next[i] = -1; rep_of[i] = -1; class_next[i] = -1; class_head[i] = -1;
        nodes[i].canonical_of = -1;
        nodes[i].duplicate_of = -1;
        nodes[i].canon_hash = 0;
    }

    for (i = 0; i < node_n; i++) if (wl33w_keep && wl33w_keep[i]) {
        int rep = -1, cur;
        canonical_key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, key, sizeof(key), NULL);
        h = fnv1a_str(key);
        nodes[i].canon_hash = h;
        bucket = (int)(h & (uint64_t)(sz - 1));
        cur = hash[bucket];
        while (cur >= 0) {
            canonical_key_from_masks(nodes[cur].black, nodes[cur].white, nodes[cur].side, key2, sizeof(key2), NULL);
            if (strcmp(key, key2) == 0) { rep = cur; break; }
            cur = next[cur];
        }
        if (rep < 0) {
            rep = i;
            next[i] = hash[bucket];
            hash[bucket] = i;
            classes++;
        }
        rep_of[i] = rep;
        nodes[i].canonical_of = rep;
    }

    for (i = 0; i < node_n; i++) if (wl33w_keep && wl33w_keep[i] && rep_of[i] >= 0) {
        int r = rep_of[i];
        class_next[i] = class_head[r];
        class_head[r] = i;
    }
    free(hash); free(next);
    symmetry_classes = classes;
    return classes;
}

typedef struct { int id; int direct; } Cand;
static void csv_quote(FILE *fp, const char *s);
static int proof_visit_counter = 0;

static int add_cand(Cand *cs, int *n, int id, int direct)
{
    int i;
    if (id < 0) return 0;
    for (i = 0; i < *n; i++) if (cs[i].id == id) { if (direct) cs[i].direct = 1; return 0; }
    if (*n >= CELLS * 8) return 0;
    cs[*n].id = id; cs[*n].direct = direct ? 1 : 0; (*n)++;
    return 1;
}

static int virtual_children(int id, Cand *cs, int want_label)
{
    int n = 0, e;
    (void)proof_use_symmetry_candidates;
    /* v41+: Do NOT mix symmetry-class children in proof.
       The CSV prefilter already expands 8-way symmetric positions into actual H8-oriented
       positions. Proof must therefore follow only real graph edges from this actual parent.
       Symmetry/rotation is allowed when creating CSV candidates, but not when attaching a
       child to a different actual parent during proof. */
    if (id < 0 || id >= node_n) return 0;
    for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) {
        int c = edges[e].child;
        if (edge_keep_override && !edge_keep_override[e]) continue;
        if (!wl33w_keep || !wl33w_keep[c]) continue;
        if (nodes[c].keep == KEEP_NO) continue;
        if (want_label == LAB_W && !is_finite_w(c)) continue;
        if (want_label == LAB_L && !is_finite_l(c)) continue;
        if (add_cand(cs, &n, c, 1)) proof_direct_candidate_edges++;
    }
    return n;
}

static void progress_msg(const char *stage, int done, int total)
{
    time_t now = time(NULL);
    if (progress_last == 0 || now - progress_last >= 5) {
        fprintf(stderr, "%s progress: %d/%d nodes\n", stage, done, total);
        progress_last = now;
    }
}

static int prove_node(int id);

static void mark_proof_node(int id)
{
    if (nodes[id].keep != KEEP_PROOF) { nodes[id].keep = KEEP_PROOF; proof_nodes++; }
}

static int is_ignored_l_defense(int id)
{
    return id >= 0 && id < node_n && nodes[id].proof_fail_code >= 30 && nodes[id].proof_fail_code <= 39;
}

static int prove_w_like(int id, int has_total)
{
    Cand cs[CELLS * 8];
    int n, i, total = has_total ? node_total(id) : INT_MAX / 4;
    int size = 1;
    n = virtual_children(id, cs, LAB_L);
    mark_proof_node(id);
    if (n == 0) {
        if (is_finite_w(id)) { nodes[id].proof_size = 1; proof_w_leaf_ok++; return 1; }
        nodes[id].proof_fail_code = 12;
        return 0;
    }
    for (i = 0; i < n; i++) {
        int c = cs[i].id, ct = node_total(c);
        int over_parent = (has_total && ct > total);
        if (ct == total) { proof_l_total_eq_parent++; }
        if (over_parent) {
            proof_l_total_violation++;
            proof_l_total_gt_parent++;
            if (proof_strict_parent_total_budget) { nodes[id].proof_fail_code = 10; nodes[id].selected_child = c; return 0; }
        }
        if (!prove_node(c)) { nodes[id].proof_fail_code = over_parent ? 13 : 11; nodes[id].selected_child = c; return 0; }
        if (is_ignored_l_defense(c)) { proof_ignored_l_defenses++; continue; }
        if (over_parent) proof_over_parent_l_repaired++;
        size += nodes[c].proof_size;
        mark_proof_node(c);
    }
    nodes[id].proof_size = size;
    return 1;
}

static int prove_l_like(int id, int require_equal)
{
    Cand cs[CELLS * 8];
    int n, i, best_total = INT_MAX, first_best = -1, best = -1, best_size = INT_MAX, best_direct = -1;
    int lt = node_total(id);
    int over_l_budget = 0;
    n = virtual_children(id, cs, LAB_W);
    mark_proof_node(id);
    if (n == 0) {
        if (proof_ignore_bad_leaf_w) {
            nodes[id].proof_fail_code = 30;
            nodes[id].proof_size = 0;
            proof_ignored_l_no_w++;
            return 1;
        }
        nodes[id].proof_fail_code = 20; return 0;
    }
    for (i = 0; i < n; i++) {
        int c = cs[i].id, ct = node_total(c);
        if (ct >= 0 && ct < best_total) { best_total = ct; first_best = c; }
    }
    if (require_equal && lt >= 0 && best_total > lt) {
        over_l_budget = 1;
        proof_l_equal_violation++;
        nodes[id].selected_child = first_best;
        nodes[id].proof_fail_code = 21;
        return 0;
    }
    for (i = 0; i < n; i++) {
        int c = cs[i].id, ct = node_total(c);
        if (ct != best_total) continue;
        if (!prove_node(c)) continue;
        if (nodes[c].proof_size < best_size || (nodes[c].proof_size == best_size && cs[i].direct > best_direct) ||
            (nodes[c].proof_size == best_size && cs[i].direct == best_direct && c < best)) {
            best = c; best_size = nodes[c].proof_size; best_direct = cs[i].direct;
        }
    }
    if (best < 0) {
        nodes[id].selected_child = first_best;
        if (over_l_budget && proof_ignore_bad_leaf_w) {
            nodes[id].proof_fail_code = 31;
            nodes[id].proof_size = 0;
            proof_ignored_l_due_slow_w++;
            return 1;
        }
        nodes[id].proof_fail_code = over_l_budget ? 21 : 22;
        return 0;
    }
    nodes[id].selected_child = best;
    nodes[id].proof_via_sym = best_direct ? 0 : 1;
    nodes[id].proof_size = 1 + nodes[best].proof_size;
    if (over_l_budget) proof_over_l_w_repaired++;
    mark_proof_node(best);
    return 1;
}

static int prove_node(int id)
{
    if (id < 0 || nodes[id].keep == KEEP_NO) return 0;
    if (nodes[id].proof_state == PROOF_OK) return 1;
    if (nodes[id].proof_state == PROOF_FAIL) return 0;
    if (nodes[id].proof_state == PROOF_VISITING) { nodes[id].proof_fail_code = 99; return 0; }
    nodes[id].proof_state = PROOF_VISITING;
    proof_visit_counter++;
    progress_msg("proof", proof_visit_counter, symmetry_classes);
    nodes[id].selected_child = -1;
    nodes[id].proof_size = 0;
    nodes[id].proof_fail_code = 0;
    if (is_finite_w(id)) { proof_w_nodes++; if (prove_w_like(id, 1)) { nodes[id].proof_state = PROOF_OK; return 1; } }
    else if (is_finite_l(id)) { proof_l_nodes++; if (prove_l_like(id, 1)) { nodes[id].proof_state = PROOF_OK; return 1; } }
    else if (nodes[id].side == SIDE_W) { if (prove_w_like(id, 0)) { nodes[id].proof_state = PROOF_OK; return 1; } }
    else { if (prove_l_like(id, 0)) { nodes[id].proof_state = PROOF_OK; return 1; } }
    nodes[id].proof_state = PROOF_FAIL;
    proof_failures++;
    return 0;
}

static void reset_proof_state(void)
{
    int i;
    for (i = 0; i < node_n; i++) {
        nodes[i].proof_state = PROOF_UNKNOWN;
        nodes[i].proof_via_sym = 0;
        nodes[i].selected_child = -1;
        nodes[i].proof_size = 0;
        nodes[i].proof_fail_code = 0;
        if (nodes[i].keep != KEEP_NO) nodes[i].keep = KEEP_TARGET;
    }
    if (nodes[root_id].keep != KEEP_NO) nodes[root_id].keep = KEEP_ROOT;
    proof_nodes = proof_edges_count = proof_failures = proof_root_ok = 0;
    proof_w_nodes = proof_l_nodes = proof_w_leaf_ok = 0;
    proof_sym_candidate_edges = proof_direct_candidate_edges = 0;
    proof_l_total_violation = proof_l_equal_violation = 0;
    proof_l_total_eq_parent = proof_l_total_gt_parent = 0;
    proof_over_parent_l_repaired = 0;
    proof_over_l_w_repaired = 0;
    proof_ignored_l_defenses = proof_ignored_l_due_slow_w = proof_ignored_l_no_w = 0;
}

static int run_proof(void)
{
    int ok;
    reset_proof_state();
    ok = prove_node(root_id);
    proof_root_ok = ok ? 1 : 0;
    return ok;
}

static void write_proof_edges_csv(const char *fn)
{
    FILE *fp = fopen(fn, "wb");
    int i, eid = 0;
    char pp[PATH_BUF], cp[PATH_BUF];
    if (!fp) die("cannot write proof edge csv");
    fprintf(fp, "proof_edge_id,parent,child,edge_kind,parent_path,child_path,parent_total,child_total,child_label,child_value,via_symmetry\n");
    for (i = 0; i < node_n; i++) if (nodes[i].keep == KEEP_PROOF) {
        if (is_finite_l(i) || (!is_finite_w(i) && nodes[i].side == SIDE_B)) {
            int c = nodes[i].selected_child;
            if (c >= 0 && nodes[c].keep == KEEP_PROOF) {
                make_path(i, pp, sizeof(pp)); make_path(c, cp, sizeof(cp));
                fprintf(fp, "%d,%d,%d,selected_w,", eid++, i, c); csv_quote(fp, pp); fputc(',', fp); csv_quote(fp, cp);
                fprintf(fp, ",%d,%d,%s,%d,%d\n", node_total(i), node_total(c), label_s(nodes[c].label), nodes[c].value, nodes[i].proof_via_sym ? 1 : 0);
            }
        } else {
            Cand cs[CELLS * 8]; int n = virtual_children(i, cs, LAB_L), k;
            for (k = 0; k < n; k++) {
                int c = cs[k].id;
                if (nodes[c].keep != KEEP_PROOF || nodes[c].proof_state != PROOF_OK || is_ignored_l_defense(c)) continue;
                make_path(i, pp, sizeof(pp)); make_path(c, cp, sizeof(cp));
                fprintf(fp, "%d,%d,%d,all_l,", eid++, i, c); csv_quote(fp, pp); fputc(',', fp); csv_quote(fp, cp);
                fprintf(fp, ",%d,%d,%s,%d,%d\n", node_total(i), node_total(c), label_s(nodes[c].label), nodes[c].value, cs[k].direct ? 0 : 1);
            }
        }
    }
    proof_edges_count = eid;
    fclose(fp);
}

static int edge_kept(int e)
{
    if (edge_keep_override && !edge_keep_override[e]) return 0;
    return nodes[edges[e].parent].keep != KEEP_NO && nodes[edges[e].child].keep != KEEP_NO;
}

static int active_edge_kept(int e, const unsigned char *active)
{
    if (edge_keep_override && !edge_keep_override[e]) return 0;
    return active[edges[e].parent] && active[edges[e].child];
}

static int active_graph_edge_kept(int e, const unsigned char *active, const unsigned char *edge_active)
{ return edge_active[e] && active[edges[e].parent] && active[edges[e].child]; }

static int count_active_nodes(const unsigned char *active)
{
    int i, c = 0;
    for (i = 0; i < node_n; i++) if (active[i]) c++;
    return c;
}

static int count_active_edges(const unsigned char *active)
{
    int i, c = 0;
    for (i = 0; i < edge_n; i++) if (active_edge_kept(i, active)) c++;
    return c;
}

static int active_w_leaf(int id, const unsigned char *active)
{
    int e;
    if (!active[id] || !is_finite_w(id)) return 0;
    for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) {
        int c = edges[e].child;
        if (edge_keep_override && !edge_keep_override[e]) continue;
        if (active[c] && is_finite_l(c)) return 0;
    }
    return 1;
}

static int best_active_w_child(int id, const unsigned char *active, int *out_total)
{
    int e, best = -1, best_total = INT_MAX;
    for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) {
        int c = edges[e].child;
        if (edge_keep_override && !edge_keep_override[e]) continue;
        int ct;
        if (!active[c] || !is_finite_w(c)) continue;
        ct = node_total(c);
        if (ct >= 0 && (ct < best_total || (ct == best_total && c < best))) {
            best = c;
            best_total = ct;
        }
    }
    if (out_total) *out_total = best_total;
    return best;
}

static int prune_unreachable_nodes(unsigned char *active)
{
    unsigned char *reach;
    int *queue;
    int qh = 0, qt = 0, qcap = 1024;
    int i, removed = 0;
    if (!active[root_id]) return 0;
    reach = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) reach[i] = 0;
    queue = (int *)xmalloc(sizeof(int) * (size_t)qcap);
    reach[root_id] = 1;
    queue[qt++] = root_id;
    while (qh < qt) {
        int id = queue[qh++], e;
        for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) {
            int c = edges[e].child;
            if (!active[c] || reach[c]) continue;
            reach[c] = 1;
            if (qt == qcap) { qcap *= 2; queue = (int *)xrealloc(queue, sizeof(int) * (size_t)qcap); }
            queue[qt++] = c;
        }
    }
    for (i = 0; i < node_n; i++) if (active[i] && !reach[i]) { active[i] = 0; removed++; }
    free(queue);
    free(reach);
    return removed;
}

static void apply_active_keep(const unsigned char *active)
{
    int i;
    wl33w_keep = (unsigned char *)xrealloc(wl33w_keep, (size_t)node_n);
    for (i = 0; i < node_n; i++) {
        wl33w_keep[i] = active[i] ? 1 : 0;
        nodes[i].keep = active[i] ? ((i == root_id) ? KEEP_ROOT : KEEP_TARGET) : KEEP_NO;
    }
}

static void write_prune_summary(const char *fn, const char *base_tree)
{
    FILE *fp = fopen(fn, "wb");
    if (!fp) die("cannot write prune summary");
    fprintf(fp, "prune_base_tree=%s\n", base_tree);
    fprintf(fp, "prune_rule=if_L_best_W_child_is_W_leaf_and_best_W_total>L_total_remove_that_W_leaf_and_the_L; repeat_until_stable\n");
    fprintf(fp, "prune_rounds=%d\n", prune_rounds);
    fprintf(fp, "prune_removed_l_total=%d\n", prune_removed_l_total);
    fprintf(fp, "prune_removed_w_total=%d\n", prune_removed_w_total);
    fprintf(fp, "prune_removed_unreachable_total=%d\n", prune_removed_unreachable_total);
    fprintf(fp, "prune_final_nodes=%d\n", prune_final_nodes);
    fprintf(fp, "prune_final_edges=%d\n", prune_final_edges);
    fprintf(fp, "prune_output_final_tree=wl33w_pruned.tree\n");
    fprintf(fp, "prune_output_final_csv=wl33w_pruned.csv\n");
    fprintf(fp, "prune_output_final_edges=wl33w_pruned_edges.csv\n");
    fclose(fp);
}

static void write_pruned_round_outputs(int round_no, int max_total)
{
    char fn[128];
    snprintf(fn, sizeof(fn), "wl33w_pruned_round_%03d.tree", round_no);
    write_tree(fn, 1, max_total);
    snprintf(fn, sizeof(fn), "wl33w_pruned_round_%03d.csv", round_no);
    write_nodes_csv(fn, 1);
    snprintf(fn, sizeof(fn), "wl33w_pruned_round_%03d_edges.csv", round_no);
    write_edges_csv(fn, 1);
}

static int prune_wl33w_leaf_budget_round(unsigned char *active, int *removed_l, int *removed_w)
{
    unsigned char *remove_l, *want_remove_w;
    int *safe_parent_count;
    int i, changed = 0;
    remove_l = (unsigned char *)xmalloc((size_t)node_n);
    want_remove_w = (unsigned char *)xmalloc((size_t)node_n);
    safe_parent_count = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    for (i = 0; i < node_n; i++) { remove_l[i] = 0; want_remove_w[i] = 0; safe_parent_count[i] = 0; }

    for (i = 0; i < node_n; i++) if (active[i] && is_finite_l(i)) {
        int lt = node_total(i), wt = INT_MAX;
        int w = best_active_w_child(i, active, &wt);
        if (w >= 0 && lt >= 0 && wt > lt && active_w_leaf(w, active)) {
            remove_l[i] = 1;
            want_remove_w[w] = 1;
        }
    }

    /* If a W leaf is shared by another active L parent that is not removed in this round,
       keep the W node. This avoids over-pruning transposed positions. */
    for (i = 0; i < edge_n; i++) {
        int p = edges[i].parent, c = edges[i].child;
        if (!active[p] || !active[c]) continue;
        if (is_finite_l(p) && is_finite_w(c) && !remove_l[p]) safe_parent_count[c]++;
    }

    *removed_l = 0;
    *removed_w = 0;
    for (i = 0; i < node_n; i++) {
        if (remove_l[i] && active[i]) { active[i] = 0; (*removed_l)++; changed = 1; }
        if (want_remove_w[i] && safe_parent_count[i] == 0 && active[i]) { active[i] = 0; (*removed_w)++; changed = 1; }
    }
    free(remove_l);
    free(want_remove_w);
    free(safe_parent_count);
    return changed;
}

static void prune_wl33w_tree_iterative(const char *base_tree, int max_total)
{
    unsigned char *active;
    int i, round_no = 0;
    prune_rounds = prune_removed_l_total = prune_removed_w_total = prune_removed_unreachable_total = 0;
    active = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) active[i] = (nodes[i].keep != KEEP_NO) ? 1 : 0;
    apply_active_keep(active);
    write_pruned_round_outputs(0, max_total);
    for (;;) {
        int removed_l = 0, removed_w = 0, removed_unreachable = 0;
        if (!prune_wl33w_leaf_budget_round(active, &removed_l, &removed_w)) break;
        removed_unreachable = prune_unreachable_nodes(active);
        prune_rounds++;
        prune_removed_l_total += removed_l;
        prune_removed_w_total += removed_w;
        prune_removed_unreachable_total += removed_unreachable;
        apply_active_keep(active);
        round_no++;
        write_pruned_round_outputs(round_no, max_total);
        fprintf(stderr, "prune round %d: removed_l=%d removed_w=%d removed_unreachable=%d active_nodes=%d active_edges=%d\n",
                round_no, removed_l, removed_w, removed_unreachable, count_active_nodes(active), count_active_edges(active));
        if (round_no >= 999) die("too many prune rounds");
    }
    prune_final_nodes = count_active_nodes(active);
    prune_final_edges = count_active_edges(active);
    apply_active_keep(active);
    write_tree("wl33w_pruned.tree", 1, max_total);
    write_nodes_csv("wl33w_pruned.csv", 1);
    write_edges_csv("wl33w_pruned_edges.csv", 1);
    write_prune_summary("summary_prune_wl33w.txt", base_tree);
    free(active);
}



static int count_graph_edges_active(const unsigned char *active, const unsigned char *edge_active)
{
    int i, c = 0;
    for (i = 0; i < edge_n; i++) if (active_graph_edge_kept(i, active, edge_active)) c++;
    return c;
}

static void update_active_edge_counts(const unsigned char *active, const unsigned char *edge_active)
{
    int i;
    transpose_edges = 0;
    for (i = 0; i < node_n; i++) {
        nodes[i].child_edges = 0;
        nodes[i].transpose_in = 0;
    }
    for (i = 0; i < edge_n; i++) if (active_graph_edge_kept(i, active, edge_active)) {
        nodes[edges[i].parent].child_edges++;
        if (edges[i].transpose) { nodes[edges[i].child].transpose_in++; transpose_edges++; }
    }
}

static void apply_active_graph_keep(const unsigned char *active, unsigned char *edge_active)
{
    int i;
    wl33w_keep = (unsigned char *)xrealloc(wl33w_keep, (size_t)node_n);
    edge_keep_override = edge_active;
    update_active_edge_counts(active, edge_active);
    for (i = 0; i < node_n; i++) {
        wl33w_keep[i] = active[i] ? 1 : 0;
        nodes[i].keep = active[i] ? ((i == root_id) ? KEEP_ROOT : KEEP_TARGET) : KEEP_NO;
    }
}

static int recompute_reachable_primary_parents(unsigned char *active, unsigned char *edge_active)
{
    unsigned char *reach;
    int *queue;
    int qh = 0, qt = 0, qcap = 1024;
    int i, removed = 0;
    if (!active[root_id]) return 0;
    reach = (unsigned char *)xmalloc((size_t)node_n);
    for (i = 0; i < node_n; i++) {
        reach[i] = 0;
        nodes[i].parent = -2;
        nodes[i].move = -1;
    }
    queue = (int *)xmalloc(sizeof(int) * (size_t)qcap);
    reach[root_id] = 1;
    nodes[root_id].parent = -1;
    nodes[root_id].move = 7 * BS + 7;
    queue[qt++] = root_id;
    while (qh < qt) {
        int id = queue[qh++], e;
        for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) {
            int c = edges[e].child;
            if (!active_graph_edge_kept(e, active, edge_active) || reach[c]) continue;
            reach[c] = 1;
            nodes[c].parent = id;
            nodes[c].move = edges[e].move;
            if (qt == qcap) { qcap *= 2; queue = (int *)xrealloc(queue, sizeof(int) * (size_t)qcap); }
            queue[qt++] = c;
        }
    }
    for (i = 0; i < node_n; i++) if (active[i] && !reach[i]) { active[i] = 0; removed++; }
    for (i = 0; i < edge_n; i++) if (!active[edges[i].parent] || !active[edges[i].child]) edge_active[i] = 0;
    free(queue);
    free(reach);
    return removed;
}

static int better_bw_w_edge(int old_e, int cand_e)
{
    int old_c, cand_c, old_t, cand_t;
    char old_key[KEY_BUF], cand_key[KEY_BUF];
    if (cand_e < 0) return 0;
    if (old_e < 0) return 1;
    old_c = edges[old_e].child;
    cand_c = edges[cand_e].child;
    old_t = node_total(old_c);
    cand_t = node_total(cand_c);
    if (cand_t != old_t) return cand_t >= 0 && (old_t < 0 || cand_t < old_t);
    canonical_key_from_masks(nodes[old_c].black, nodes[old_c].white, nodes[old_c].side, old_key, sizeof(old_key), NULL);
    canonical_key_from_masks(nodes[cand_c].black, nodes[cand_c].white, nodes[cand_c].side, cand_key, sizeof(cand_key), NULL);
    if (strcmp(cand_key, old_key) != 0) return strcmp(cand_key, old_key) < 0;
    return cand_c < old_c;
}

static void write_bw_summary(const char *fn, const char *base_tree)
{
    FILE *fp = fopen(fn, "wb");
    if (!fp) die("cannot write bw summary");
    fprintf(fp, "bw_base_tree=%s\n", base_tree);
    fprintf(fp, "bw_rule=for_each_L_node_keep_only_one_actual_W_child; choose_min_total_W; tie_by_symmetry_canonical_key_then_node_id\n");
    fprintf(fp, "bw_l_nodes_with_w=%d\n", bw_l_nodes_with_w);
    fprintf(fp, "bw_l_nodes_without_w=%d\n", bw_l_nodes_without_w);
    fprintf(fp, "bw_removed_w_edges=%d\n", bw_removed_w_edges);
    fprintf(fp, "bw_final_nodes=%d\n", bw_final_nodes);
    fprintf(fp, "bw_final_edges=%d\n", bw_final_edges);
    fprintf(fp, "bw_output_tree=wl33w_bw.tree\n");
    fprintf(fp, "bw_output_csv=wl33w_bw.csv\n");
    fprintf(fp, "bw_output_edges=wl33w_bw_edges.csv\n");
    fclose(fp);
}

static void write_bw_wl_summary(const char *fn, const char *base_tree)
{
    FILE *fp = fopen(fn, "wb");
    if (!fp) die("cannot write bw wl summary");
    fprintf(fp, "bw_wl_base_tree=%s\n", base_tree);
    fprintf(fp, "bw_wl_rule=v47_local_pair_prune_after_bw; remove_bad_L_and_its_selected_W_not_parent_W; bad_W_to_L_edge_removed_only; repeat_until_stable\n");
    fprintf(fp, "bw_wl_bad_lw_pairs_seen=%d\n", bw_wl_bad_lw_pairs_seen);
    fprintf(fp, "bw_wl_bad_wl_edges_seen=%d\n", bw_wl_bad_wl_edges_seen);
    fprintf(fp, "bw_wl_bad_wl_edges_removed=%d\n", bw_wl_bad_wl_edges_removed);
    fprintf(fp, "bw_wl_strict_invalid_l_seen=%d\n", bw_wl_strict_invalid_l_seen);
    fprintf(fp, "bw_wl_strict_invalid_w_removed=%d\n", bw_wl_strict_invalid_w_removed);
    fprintf(fp, "bw_wl_removed_selected_w_shared_kept=%d\n", bw_wl_removed_selected_w_shared_kept);
    fprintf(fp, "bw_wl_strict_root_w_invalid=%d\n", bw_wl_strict_root_w_invalid);
    fprintf(fp, "bw_wl_rounds=%d\n", bw_wl_rounds);
    fprintf(fp, "bw_wl_removed_l_total=%d\n", bw_wl_removed_l_total);
    fprintf(fp, "bw_wl_removed_w_total=%d\n", bw_wl_removed_w_total);
    fprintf(fp, "bw_wl_removed_unreachable_total=%d\n", bw_wl_removed_unreachable_total);
    fprintf(fp, "bw_wl_final_nodes=%d\n", bw_wl_final_nodes);
    fprintf(fp, "bw_wl_final_edges=%d\n", bw_wl_final_edges);
    fprintf(fp, "bw_wl_output_tree=wl33w_bw_wl.tree\n");
    fprintf(fp, "bw_wl_output_csv=wl33w_bw_wl.csv\n");
    fprintf(fp, "bw_wl_output_edges=wl33w_bw_wl_edges.csv\n");
    fclose(fp);
}

static void write_bw_wl_round_outputs(int round_no, int max_total)
{
    char fn[128];
    snprintf(fn, sizeof(fn), "wl33w_bw_wl_round_%03d.tree", round_no);
    write_tree(fn, 1, max_total);
    snprintf(fn, sizeof(fn), "wl33w_bw_wl_round_%03d.csv", round_no);
    write_nodes_csv(fn, 1);
    snprintf(fn, sizeof(fn), "wl33w_bw_wl_round_%03d_edges.csv", round_no);
    write_edges_csv(fn, 1);
}

static int best_active_w_edge_for_l(int id, const unsigned char *active, const unsigned char *edge_active)
{
    int e, best_e = -1;
    for (e = nodes[id].first_edge; e >= 0; e = edges[e].next) {
        int c = edges[e].child;
        if (!active_graph_edge_kept(e, active, edge_active) || !is_finite_w(c)) continue;
        if (better_bw_w_edge(best_e, e)) best_e = e;
    }
    return best_e;
}

static void build_wl33w_bw_tree(const char *base_tree, unsigned char *active, unsigned char *edge_active, int max_total)
{
    int i;
    bw_removed_w_edges = bw_l_nodes_with_w = bw_l_nodes_without_w = 0;
    for (i = 0; i < node_n; i++) if (active[i] && is_finite_l(i)) {
        int e, best_e = best_active_w_edge_for_l(i, active, edge_active);
        if (best_e < 0) { bw_l_nodes_without_w++; continue; }
        bw_l_nodes_with_w++;
        for (e = nodes[i].first_edge; e >= 0; e = edges[e].next) {
            int c = edges[e].child;
            if (!active_graph_edge_kept(e, active, edge_active) || !is_finite_w(c)) continue;
            if (e != best_e) { edge_active[e] = 0; bw_removed_w_edges++; }
        }
    }
    recompute_reachable_primary_parents(active, edge_active);
    apply_active_graph_keep(active, edge_active);
    bw_final_nodes = count_active_nodes(active);
    bw_final_edges = count_graph_edges_active(active, edge_active);
    write_tree("wl33w_bw.tree", 1, max_total);
    write_nodes_csv("wl33w_bw.csv", 1);
    write_edges_csv("wl33w_bw_edges.csv", 1);
    write_bw_summary("summary_wl33w_bw.txt", base_tree);
}

static int count_active_w_parents_after_bad_edges(int l, const unsigned char *active, const unsigned char *edge_active, const unsigned char *bad_edge)
{
    int e, c = 0;
    for (e = 0; e < edge_n; e++) {
        if (bad_edge && bad_edge[e]) continue;
        if (!active_graph_edge_kept(e, active, edge_active)) continue;
        if (edges[e].child == l && is_finite_w(edges[e].parent)) c++;
    }
    return c;
}

static int prune_bw_wl_round(unsigned char *active, unsigned char *edge_active, int *removed_l, int *removed_w)
{
    unsigned char *remove_l, *want_remove_w, *bad_edge;
    int *safe_parent_count;
    int i, changed = 0;
    remove_l = (unsigned char *)xmalloc((size_t)node_n);
    want_remove_w = (unsigned char *)xmalloc((size_t)node_n);
    safe_parent_count = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    bad_edge = (unsigned char *)xmalloc((size_t)edge_n);
    for (i = 0; i < node_n; i++) { remove_l[i] = 0; want_remove_w[i] = 0; safe_parent_count[i] = 0; }
    for (i = 0; i < edge_n; i++) bad_edge[i] = 0;

    /* v47 local pair-prune rule.
       Do NOT invalidate the parent W when one L defense is over budget.
       A bad L defense is removed together with its selected W child.
       This keeps W-node semantics: all remaining L defenses must be considered,
       but an over-budget L child is not allowed to destroy the parent W subtree. */

    /* 1) W -> L edge budget check: if L_total > parent_W_total, remove that
       edge. If the L then has no remaining active W parent, remove the L and
       its selected W child. */
    for (i = 0; i < edge_n; i++) if (active_graph_edge_kept(i, active, edge_active)) {
        int p = edges[i].parent, l = edges[i].child;
        int wt, lt;
        if (!is_finite_w(p) || !is_finite_l(l)) continue;
        wt = node_total(p); lt = node_total(l);
        if (wt >= 0 && lt >= 0 && lt > wt) {
            bad_edge[i] = 1;
            bw_wl_bad_wl_edges_seen++;
        }
    }
    for (i = 0; i < edge_n; i++) if (bad_edge[i]) {
        int l = edges[i].child;
        if (count_active_w_parents_after_bad_edges(l, active, edge_active, bad_edge) == 0) {
            int se = best_active_w_edge_for_l(l, active, edge_active);
            remove_l[l] = 1;
            bw_wl_strict_invalid_l_seen++;
            if (se >= 0) want_remove_w[edges[se].child] = 1;
        }
    }

    /* 2) L -> selected W budget check.  After bw each L has at most one active
       W child. If that selected W exceeds the L budget, remove the pair. */
    for (i = 0; i < node_n; i++) if (active[i] && is_finite_l(i) && !remove_l[i]) {
        int e = best_active_w_edge_for_l(i, active, edge_active);
        int lt = node_total(i);
        if (e < 0) {
            remove_l[i] = 1;
            bw_wl_strict_invalid_l_seen++;
        } else {
            int w = edges[e].child;
            int wt = node_total(w);
            if (lt >= 0 && wt >= 0 && wt > lt) {
                remove_l[i] = 1;
                want_remove_w[w] = 1;
                bw_wl_strict_invalid_l_seen++;
                bw_wl_bad_lw_pairs_seen++;
            }
        }
    }

    /* Preserve a W node if another active L parent that is not removed still uses it.
       This is only for transposed/shared nodes; the edge from the removed L still goes away. */
    for (i = 0; i < edge_n; i++) {
        int p = edges[i].parent, c = edges[i].child;
        if (!active_graph_edge_kept(i, active, edge_active)) continue;
        if (is_finite_l(p) && is_finite_w(c) && !remove_l[p]) safe_parent_count[c]++;
    }

    *removed_l = 0;
    *removed_w = 0;
    for (i = 0; i < edge_n; i++) if (bad_edge[i] && edge_active[i]) {
        edge_active[i] = 0;
        bw_wl_bad_wl_edges_removed++;
        changed = 1;
    }
    for (i = 0; i < node_n; i++) {
        if (remove_l[i] && active[i]) { active[i] = 0; (*removed_l)++; changed = 1; }
        if (want_remove_w[i] && active[i]) {
            if (safe_parent_count[i] == 0) {
                if (i == root_id) { bw_wl_strict_root_w_invalid++; }
                else { active[i] = 0; (*removed_w)++; bw_wl_strict_invalid_w_removed++; changed = 1; }
            } else {
                bw_wl_removed_selected_w_shared_kept++;
            }
        }
    }
    for (i = 0; i < edge_n; i++) if (!active[edges[i].parent] || !active[edges[i].child]) edge_active[i] = 0;
    free(remove_l);
    free(want_remove_w);
    free(safe_parent_count);
    free(bad_edge);
    return changed;
}

static void build_wl33w_bw_wl_tree(const char *base_tree, unsigned char *active, unsigned char *edge_active, int max_total)
{
    int round_no = 0;
    bw_wl_rounds = bw_wl_removed_l_total = bw_wl_removed_w_total = bw_wl_removed_unreachable_total = 0;
    bw_wl_bad_lw_pairs_seen = bw_wl_bad_wl_edges_seen = bw_wl_bad_wl_edges_removed = 0;
    bw_wl_strict_invalid_l_seen = bw_wl_strict_invalid_w_removed = bw_wl_strict_root_w_invalid = 0;
    bw_wl_removed_selected_w_shared_kept = 0;
    apply_active_graph_keep(active, edge_active);
    write_bw_wl_round_outputs(0, max_total);
    for (;;) {
        int removed_l = 0, removed_w = 0, removed_unreachable = 0;
        if (!prune_bw_wl_round(active, edge_active, &removed_l, &removed_w)) break;
        removed_unreachable = recompute_reachable_primary_parents(active, edge_active);
        bw_wl_rounds++;
        bw_wl_removed_l_total += removed_l;
        bw_wl_removed_w_total += removed_w;
        bw_wl_removed_unreachable_total += removed_unreachable;
        apply_active_graph_keep(active, edge_active);
        round_no++;
        write_bw_wl_round_outputs(round_no, max_total);
        fprintf(stderr, "bw_wl round %d: removed_l=%d removed_w=%d removed_unreachable=%d active_nodes=%d active_edges=%d\n",
                round_no, removed_l, removed_w, removed_unreachable, count_active_nodes(active), count_graph_edges_active(active, edge_active));
        if (round_no >= 999) die("too many bw_wl prune rounds");
    }
    bw_wl_final_nodes = count_active_nodes(active);
    bw_wl_final_edges = count_graph_edges_active(active, edge_active);
    apply_active_graph_keep(active, edge_active);
    write_tree("wl33w_bw_wl.tree", 1, max_total);
    write_nodes_csv("wl33w_bw_wl.csv", 1);
    write_edges_csv("wl33w_bw_wl_edges.csv", 1);
    write_bw_wl_summary("summary_wl33w_bw_wl.txt", base_tree);
}

static void run_process_wl33w_tree(const char *tree_fn, int max_total, int proof_after)
{
    unsigned char *active, *edge_active;
    int i;
    fprintf(stderr, "process-wl33w-tree mode: loading %s ...\n", tree_fn);
    load_tree_file(tree_fn);
    fprintf(stderr, "loaded tree: nodes=%d edges=%d root=%d max_ply=%d transposes=%d\n", node_n, edge_n, root_id, max_ply_seen, transpose_edges);
    active = (unsigned char *)xmalloc((size_t)node_n);
    edge_active = (unsigned char *)xmalloc((size_t)edge_n);
    for (i = 0; i < node_n; i++) active[i] = (nodes[i].keep != KEEP_NO) ? 1 : 0;
    for (i = 0; i < edge_n; i++) edge_active[i] = active[edges[i].parent] && active[edges[i].child] ? 1 : 0;
    fprintf(stderr, "stage bw: keep best W child for every L node ...\n");
    build_wl33w_bw_tree(tree_fn, active, edge_active, max_total);
    fprintf(stderr, "bw done: removed_w_edges=%d final_nodes=%d final_edges=%d\n", bw_removed_w_edges, bw_final_nodes, bw_final_edges);
    fprintf(stderr, "stage bw_wl: v47 local pair-prune after bw, iteratively ...\n");
    build_wl33w_bw_wl_tree("wl33w_bw.tree", active, edge_active, max_total);
    fprintf(stderr, "bw_wl done: rounds=%d removed_l=%d removed_w=%d removed_unreachable=%d final_nodes=%d final_edges=%d\n",
            bw_wl_rounds, bw_wl_removed_l_total, bw_wl_removed_w_total, bw_wl_removed_unreachable_total, bw_wl_final_nodes, bw_wl_final_edges);
    free(active);
    free(edge_active);
    edge_keep_override = NULL;
    if (proof_after) {
        fprintf(stderr, "proofing final wl33w_bw_wl.tree ...\n");
        load_tree_file("wl33w_bw_wl.tree");
        proof_current_tree("wl33w_bw_wl.tree", max_total);
        fprintf(stderr, "done. outputs: wl33w_bw*, wl33w_bw_wl*, proof.tree/proof.csv/proof_edges.csv/proof_failures.csv/summary_*.txt\n");
    } else {
        fprintf(stderr, "done. outputs: wl33w_bw.tree/csv/edges and wl33w_bw_wl.tree/csv/edges\n");
    }
}

static void write_tree(const char *fn, int filtered, int max_total)
{
    FILE *fp = fopen(fn, "wb");
    TreeHdr h;
    int i, kept_n = 0, kept_e = 0, max_kept_ply = 0;
    int *old_to_new;
    int *new_child_edges;
    int *new_transpose_in;
    if (!fp) die("cannot write tree file");

    old_to_new = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    new_child_edges = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    new_transpose_in = (int *)xmalloc(sizeof(int) * (size_t)node_n);
    for (i = 0; i < node_n; i++) {
        old_to_new[i] = -1;
        new_child_edges[i] = 0;
        new_transpose_in[i] = 0;
    }

    for (i = 0; i < node_n; i++) {
        if (!filtered || nodes[i].keep != KEEP_NO) {
            old_to_new[i] = kept_n++;
            if ((int)nodes[i].ply > max_kept_ply) max_kept_ply = (int)nodes[i].ply;
        }
    }
    for (i = 0; i < edge_n; i++) {
        int p = edges[i].parent, c = edges[i].child;
        if (old_to_new[p] >= 0 && old_to_new[c] >= 0 && (!filtered || edge_kept(i))) {
            kept_e++;
            new_child_edges[p]++;
            if (edges[i].transpose) new_transpose_in[c]++;
        }
    }

    memset(&h, 0, sizeof(h));
    memcpy(h.magic, MAGIC, 7);
    h.version = VERSION;
    h.node_count = kept_n;
    h.edge_count = kept_e;
    h.root = (root_id >= 0 && root_id < node_n) ? old_to_new[root_id] : -1;
    h.max_ply = max_kept_ply;
    h.max_total_ply = max_total;
    h.node_record_size = (int)sizeof(NodeDisk);
    h.edge_record_size = (int)sizeof(EdgeDisk);
    fwrite(&h, sizeof(h), 1, fp);

    for (i = 0; i < node_n; i++) if (old_to_new[i] >= 0) {
        NodeDisk d;
        int ms = mate_steps(nodes[i].value);
        memset(&d, 0, sizeof(d));
        copy_mask(d.black, nodes[i].black);
        copy_mask(d.white, nodes[i].white);
        d.old_id = i;
        d.source_index = nodes[i].src >= 0 ? src[nodes[i].src].source_index : -1;
        d.source_line = nodes[i].src >= 0 ? src[nodes[i].src].source_line : -1;
        d.parent = (nodes[i].parent >= 0 && nodes[i].parent < node_n) ? old_to_new[nodes[i].parent] : -1;
        d.move = nodes[i].move;
        d.child_edges = new_child_edges[i];
        d.transpose_in = new_transpose_in[i];
        d.ply = nodes[i].ply;
        d.side = nodes[i].side;
        d.label = nodes[i].label;
        d.bound = nodes[i].bound;
        d.terminal = nodes[i].terminal;
        d.value = nodes[i].value;
        d.depth = nodes[i].depth;
        d.duplicate_of = (nodes[i].duplicate_of >= 0 && nodes[i].duplicate_of < node_n) ? old_to_new[nodes[i].duplicate_of] : -1;
        d.canonical_of = (nodes[i].canonical_of >= 0 && nodes[i].canonical_of < node_n) ? old_to_new[nodes[i].canonical_of] : -1;
        d.selected_child = (nodes[i].selected_child >= 0 && nodes[i].selected_child < node_n) ? old_to_new[nodes[i].selected_child] : -1;
        d.proof_size = nodes[i].proof_size;
        d.proof_fail_code = nodes[i].proof_fail_code;
        d.proof_state = nodes[i].proof_state;
        d.proof_via_sym = nodes[i].proof_via_sym;
        d.keep = nodes[i].keep;
        d.mate_steps = ms;
        d.total_ply_before = total_before(nodes[i].ply, nodes[i].value);
        d.total_ply_node = ms < 0 ? -1 : nodes[i].ply + ms;
        fwrite(&d, sizeof(d), 1, fp);
    }
    for (i = 0; i < edge_n; i++) {
        int p = edges[i].parent, c = edges[i].child;
        if (old_to_new[p] >= 0 && old_to_new[c] >= 0 && (!filtered || edge_kept(i))) {
            EdgeDisk d;
            memset(&d, 0, sizeof(d));
            d.old_edge_id = i;
            d.parent = old_to_new[p];
            d.child = old_to_new[c];
            d.old_parent = p;
            d.old_child = c;
            d.move = edges[i].move;
            d.transpose = edges[i].transpose;
            fwrite(&d, sizeof(d), 1, fp);
        }
    }
    fclose(fp);
    free(old_to_new);
    free(new_child_edges);
    free(new_transpose_in);
}

static void csv_quote(FILE *fp, const char *s) { fputc('"', fp); while (*s) { if (*s == '"') fputc('"', fp); fputc(*s++, fp); } fputc('"', fp); }

static void write_nodes_csv(const char *fn, int filtered)
{
    FILE *fp = fopen(fn, "wb");
    int i;
    char path[PATH_BUF], key[KEY_BUF], ckey[KEY_BUF], mv[16];
    if (!fp) die("cannot write node csv");
    fprintf(fp, "node_id,source_index,source_line,duplicate_source_of,parent,move,ply,side,path,key,canonical_key,duplicate_of,canonical_of,label,value,depth,bound,terminal,legal_empty,child_edges,transpose_in,keep_reason,mate_steps,total_ply_before,total_ply_node,proof_state,selected_child,proof_size,proof_fail_code,proof_via_sym\n");
    for (i = 0; i < node_n; i++) {
        int ms = mate_steps(nodes[i].value);
        int tb = total_before(nodes[i].ply, nodes[i].value);
        int tn = ms < 0 ? -1 : nodes[i].ply + ms;
        if (filtered && nodes[i].keep == KEEP_NO) continue;
        make_path(i, path, sizeof(path));
        key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, key, sizeof(key));
        canonical_key_from_masks(nodes[i].black, nodes[i].white, nodes[i].side, ckey, sizeof(ckey), NULL);
        if (nodes[i].move >= 0) pos_to_coord(nodes[i].move, mv); else strcpy(mv, "");
        fprintf(fp, "%d,%d,%d,%d,%d,%s,%u,%c,", i,
                nodes[i].src >= 0 ? src[nodes[i].src].source_index : -1,
                nodes[i].src >= 0 ? src[nodes[i].src].source_line : -1,
                nodes[i].src >= 0 ? src[nodes[i].src].duplicate_of : -1,
                nodes[i].parent, mv, (unsigned)nodes[i].ply, nodes[i].side == SIDE_B ? 'b' : 'w');
        csv_quote(fp, path); fputc(',', fp); csv_quote(fp, key); fputc(',', fp); csv_quote(fp, ckey);
        fprintf(fp, ",%d,%d,%s,%d,%d,%s,%s,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d\n",
                nodes[i].duplicate_of, nodes[i].canonical_of, label_s(nodes[i].label), nodes[i].value, nodes[i].depth, bound_s(nodes[i].bound), term_s(nodes[i].terminal),
                legal_empty(i), nodes[i].child_edges, nodes[i].transpose_in, keep_s(nodes[i].keep), ms, tb, tn,
                nodes[i].proof_state, nodes[i].selected_child, nodes[i].proof_size, nodes[i].proof_fail_code, nodes[i].proof_via_sym);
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

static void write_audit(FILE *fp, const char *name, const Audit *a)
{
    fprintf(fp, "audit_%s_nodes=%d\n", name, a->nodes);
    fprintf(fp, "audit_%s_exact_classes=%d\n", name, a->exact_classes);
    fprintf(fp, "audit_%s_exact_duplicates=%d\n", name, a->exact_duplicates);
    fprintf(fp, "audit_%s_symmetry_classes=%d\n", name, a->symmetry_classes);
    fprintf(fp, "audit_%s_symmetry_duplicates=%d\n", name, a->symmetry_duplicates);
}

static void write_summary(const char *fn, int max_total, int wl_targets, int wl33_targets, int wl33w_targets)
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
    fprintf(fp, "graph_nodes_total=%d\n", node_n);
    fprintf(fp, "graph_edges_total=%d\n", edge_n);
    fprintf(fp, "graph_transpose_edges=%d\n", transpose_edges);
    fprintf(fp, "graph_max_ply=%d\n", max_ply_seen);
    fprintf(fp, "build_mode=csv_filters_h8_wl_wl33_wl33p_wl33w_wl33ws_then_build_wl33w_tree; h8_tree_skipped=1; wl_tree_skipped=1; wl33_tree_skipped=1; wl33p_tree_skipped=1; wl33ws_tree_skipped=1\n");
    fprintf(fp, "csv_h8_rows=%d\n", csv_h8_rows);
    fprintf(fp, "csv_wl_rows=%d\n", csv_wl_rows);
    fprintf(fp, "csv_wl33_source_rows=%d\n", csv_wl33_source_rows);
    fprintf(fp, "csv_wl33_variant_nodes=%d\n", csv_wl33_variant_nodes);
    fprintf(fp, "csv_wl33_variant_duplicates=%d\n", csv_wl33_variant_duplicates);
    fprintf(fp, "final_wl33w_tree_reachable_nodes=%d\n", csv_wl33_reachable_nodes);
    fprintf(fp, "final_wl33w_tree_reachable_edges=%d\n", csv_wl33_reachable_edges);
    fprintf(fp, "final_wl33w_filter_unreachable_nodes=%d\n", csv_wl33_unreachable_nodes);
    fprintf(fp, "h8_direct_source_hits=not_used_in_csv_prefilter_mode\n");
    fprintf(fp, "h8_sym_source_hits=not_used_in_csv_prefilter_mode\n");
    fprintf(fp, "h8_missing_source_children=not_used_in_csv_prefilter_mode\n");
    fprintf(fp, "all_loaded_wl_nodes_after_sym_expand=%d\n", h8_wl);
    fprintf(fp, "wl_targets=%d\n", wl_targets);
    fprintf(fp, "wl33_targets=%d\n", wl33_targets);
    fprintf(fp, "wl33p_targets=%d\n", wl33p_targets);
    fprintf(fp, "wl33p_reverse_nodes_removed=%d\n", proofdir_removed);
    fprintf(fp, "wl33_finite_kept=%d\n", h8_finite);
    fprintf(fp, "wl33_star_removed=%d\n", h8_star);
    fprintf(fp, "wl33_over_%d_removed=%d\n", max_total, h8_over33);
    fprintf(fp, "wl33w_targets=%d\n", wl33w_targets);
    fprintf(fp, "wl33w_l_leaf_removed=%d\n", l_leaf_removed);
    fprintf(fp, "wl33w_l_leaf_prune_rounds=%d\n", l_leaf_prune_rounds);
    fprintf(fp, "wl33ws_output=csv_only_no_tree_written\n");
    fprintf(fp, "wl33ws_targets=%d\n", wl33ws_targets);
    fprintf(fp, "wl33ws_symmetry_duplicates_removed=%d\n", wl33ws_sym_duplicates_removed);
    fprintf(fp, "proof_symmetry_classes=%d\n", symmetry_classes);
    write_audit(fp, "h8", &audit_h8);
    write_audit(fp, "wl", &audit_wl);
    write_audit(fp, "wl33", &audit_wl33);
    write_audit(fp, "wl33p", &audit_wl33p);
    write_audit(fp, "wl33w", &audit_wl33w);
    fprintf(fp, "proof_root_ok=%d\n", proof_root_ok);
    fprintf(fp, "proof_nodes=%d\n", proof_nodes);
    fprintf(fp, "proof_edges=%d\n", proof_edges_count);
    fprintf(fp, "proof_failures=%d\n", proof_failures);
    fprintf(fp, "proof_w_nodes_visited=%d\n", proof_w_nodes);
    fprintf(fp, "proof_l_nodes_visited=%d\n", proof_l_nodes);
    fprintf(fp, "proof_w_leaf_ok=%d\n", proof_w_leaf_ok);
    fprintf(fp, "proof_direct_candidate_edges=%d\n", proof_direct_candidate_edges);
    fprintf(fp, "proof_sym_candidate_edges=%d\n", proof_sym_candidate_edges);
    fprintf(fp, "proof_candidate_mode=actual_edges_only_no_symmetry_class_mixing\n");
    fprintf(fp, "proof_strict_parent_total_budget=%d\n", proof_strict_parent_total_budget);
    fprintf(fp, "proof_over_parent_l_repaired=%d\n", proof_over_parent_l_repaired);
    fprintf(fp, "proof_over_l_w_repaired=%d\n", proof_over_l_w_repaired);
    fprintf(fp, "proof_child_l_total_eq_parent_w_total=%d\n", proof_l_total_eq_parent);
    fprintf(fp, "proof_child_l_total_gt_parent_w_total=%d\n", proof_l_total_gt_parent);
    fprintf(fp, "proof_child_l_total_ge_parent_w_total=%d\n", proof_l_total_violation);
    fprintf(fp, "proof_l_min_w_total_gt_l_total=%d\n", proof_l_equal_violation);
    fprintf(fp, "proof_ignore_bad_leaf_w=%d\n", proof_ignore_bad_leaf_w);
    fprintf(fp, "proof_ignored_l_defenses=%d\n", proof_ignored_l_defenses);
    fprintf(fp, "proof_ignored_l_due_slow_w=%d\n", proof_ignored_l_due_slow_w);
    fprintf(fp, "proof_ignored_l_no_w=%d\n", proof_ignored_l_no_w);
    fprintf(fp, "total_rule=total_ply_before=(ply-1)+(30001-abs(value)); depth_not_used\n");
    fprintf(fp, "proof_rule_w_node=all_existing_L_children_must_verify; strict: every_child_L_total_must_be<=parent_W_total\n");
    fprintf(fp, "proof_rule_l_node=choose_min_total_W_only; strict: selected_W_total_must_be<=L_total; if_min_total_W_fails_do_not_fallback_to_slower_W; tie: smaller_proof_size\n");
    fclose(fp);
}


static void write_source_filtered_csvs(void)
{
    FILE *fh = fopen("h8.csv", "wb");
    FILE *fw = fopen("wl.csv", "wb");
    int i;
    char key[KEY_BUF];
    if (!fh || !fw) die("cannot write h8/wl csv");
    fprintf(fh, "source_index,source_line,key,label,value,depth,bound,ply,side,mate_steps,total_ply_before,total_ply_node\n");
    fprintf(fw, "source_index,source_line,key,label,value,depth,bound,ply,side,mate_steps,total_ply_before,total_ply_node\n");
    csv_h8_rows = csv_wl_rows = 0;
    for (i = 0; i < src_n; i++) {
        int ms, tb, tn;
        if (!has_bit(src[i].black, 7 * BS + 7)) continue;
        key_from_masks(src[i].black, src[i].white, src[i].side, key, sizeof(key));
        ms = mate_steps(src[i].value);
        tb = total_before(src[i].ply, src[i].value);
        tn = ms < 0 ? -1 : (int)src[i].ply + ms;
        fprintf(fh, "%d,%d,", src[i].source_index, src[i].source_line);
        csv_quote(fh, key);
        fprintf(fh, ",%s,%d,%d,%s,%u,%c,%d,%d,%d\n", label_s(src[i].label), src[i].value, src[i].depth, bound_s(src[i].bound), (unsigned)src[i].ply, src[i].side == SIDE_B ? 'b' : 'w', ms, tb, tn);
        csv_h8_rows++;
        if (src[i].value >= MATE_STAR || src[i].value <= -MATE_STAR) {
            fprintf(fw, "%d,%d,", src[i].source_index, src[i].source_line);
            csv_quote(fw, key);
            fprintf(fw, ",%s,%d,%d,%s,%u,%c,%d,%d,%d\n", label_s(src[i].label), src[i].value, src[i].depth, bound_s(src[i].bound), (unsigned)src[i].ply, src[i].side == SIDE_B ? 'b' : 'w', ms, tb, tn);
            csv_wl_rows++;
        }
    }
    fclose(fh); fclose(fw);
}

static int count_mask_nodes(const unsigned char *mask)
{
    int i, c = 0;
    if (!mask) return 0;
    for (i = 0; i < node_n; i++) if (mask[i]) c++;
    return c;
}

static void run_pipeline(const char *csv, int max_total)
{
    int wl33_targets, wl33p_targets_local, wl33w_filter_targets, wl33w_tree_targets, wl33ws_targets_local, i;
    fprintf(stderr, "loading %s ...\n", csv);
    load_source_csv(csv);
    fprintf(stderr, "source rows=%d duplicates=%d bad_csv=%d bad_key=%d\n", src_n, src_dup_rows, bad_csv_rows, bad_key_rows);

    fprintf(stderr, "stage 0: csv-only exporting h8.csv and wl.csv from source rows ...\n");
    write_source_filtered_csvs();
    fprintf(stderr, "h8 csv rows=%d wl csv rows=%d\n", csv_h8_rows, csv_wl_rows);

    fprintf(stderr, "stage 1: csv-only filtering wl33 nodes, with 8-way symmetry expansion ...\n");
    progress_last = 0;
    filter_wl33_nodes_from_csv(max_total);
    wl33_targets = count_mask_nodes(wl33_keep);
    fprintf(stderr, "wl33 csv nodes=%d source_hits=%d variants=%d duplicate_variants=%d max_ply=%d\n",
            wl33_targets, csv_wl33_source_rows, csv_wl33_variant_nodes, csv_wl33_variant_duplicates, max_ply_seen);
    write_nodes_csv("wl33.csv", 1);
    audit_stage(&audit_wl33, wl33_keep, 0);

    fprintf(stderr, "stage 2: csv-only filtering wl33p nodes: remove reverse proof-direction nodes ...\n");
    wl33p_targets_local = filter_wl33p_nodes(max_total);
    write_nodes_csv("wl33p.csv", 1);
    fprintf(stderr, "wl33p csv nodes=%d reverse_removed=%d\n", wl33p_targets_local, proofdir_removed);
    audit_stage(&audit_wl33p, wl33p_keep, 0);

    fprintf(stderr, "stage 3: csv-only filtering wl33w nodes: remove L leaves by child-to-parent lookup, no graph yet ...\n");
    wl33w_filter_targets = filter_wl33w_nodes(max_total);
    write_nodes_csv("wl33w_filter.csv", 1);
    fprintf(stderr, "wl33w filter csv nodes=%d removed_l_leaves=%d rounds=%d\n", wl33w_filter_targets, l_leaf_removed, l_leaf_prune_rounds);

    fprintf(stderr, "stage 3b: csv-only filtering wl33ws representatives by exact/symmetry canonical position ...\n");
    wl33ws_targets_local = filter_wl33ws_nodes();
    write_nodes_csv("wl33ws.csv", 1);
    fprintf(stderr, "wl33ws csv representatives=%d sym_duplicates_removed=%d\n", wl33ws_targets_local, wl33ws_sym_duplicates_removed);

    fprintf(stderr, "stage 4: build wl33w.tree only from wl33w_filter nodes ...\n");
    progress_last = 0;
    build_wl33w_tree_from_filter();
    wl33w_tree_targets = count_mask_nodes(wl33w_keep);
    write_tree("wl33w.tree", 1, max_total);
    write_nodes_csv("wl33w.csv", 1);
    write_edges_csv("wl33w_edges.csv", 1);
    fprintf(stderr, "wl33w tree reachable=%d unreachable_filter_nodes=%d edges=%d reachable_edges=%d transposes=%d\n",
            wl33w_tree_targets, csv_wl33_unreachable_nodes, edge_n, csv_wl33_reachable_edges, transpose_edges);
    audit_stage(&audit_wl33w, wl33w_keep, 0);

    fprintf(stderr, "building in-memory symmetry classes for wl33w proof; wl33ws is csv-only ...\n");
    build_symmetry_classes_for_wl33w();
    fprintf(stderr, "wl33w symmetry classes=%d\n", symmetry_classes);

    fprintf(stderr, "proving from H8 on wl33w ...\n");
    progress_last = 0;
    run_proof();
    write_proof_edges_csv("proof_edges.csv");
    for (i = 0; i < node_n; i++) if (nodes[i].keep != KEEP_PROOF) nodes[i].keep = KEEP_NO;
    write_tree("proof.tree", 1, max_total);
    write_nodes_csv("proof.csv", 1);
    fprintf(stderr, "proof root_ok=%d nodes=%d edges=%d failures=%d\n", proof_root_ok, proof_nodes, proof_edges_count, proof_failures);

    write_summary("summary_h8_pipeline.txt", max_total, csv_wl_rows, wl33_targets, wl33w_tree_targets);
    write_summary("summary_proof.txt", max_total, csv_wl_rows, wl33_targets, wl33w_tree_targets);
    fprintf(stderr, "done. outputs: h8.csv/wl.csv/wl33.csv/wl33p.csv/wl33w_filter.csv/wl33ws.csv, wl33w tree+csv+edges, proof, and summary_*.txt\n");
}


static void write_proof_failures_csv(const char *fn);
static void write_proof_only_summary(const char *fn, const char *tree_fn, int max_total);

static int split_csv_fields(char *line, char **f, int maxf)
{
    int i, n = 0, q = 0;
    char *dst, *srcp;
    if (maxf <= 0) return 0;
    f[n++] = line;
    for (i = 0; line[i]; i++) {
        if (line[i] == '"') q = !q;
        else if (line[i] == ',' && !q) {
            line[i] = 0;
            if (n < maxf) f[n++] = line + i + 1;
        }
    }
    trim(f[n - 1]);
    /* unquote in-place. Handles doubled quotes in the simple CSV style emitted here. */
    for (i = 0; i < n; i++) {
        char *x = f[i];
        size_t len = strlen(x);
        if (len >= 2 && x[0] == '"' && x[len - 1] == '"') {
            x[len - 1] = 0;
            srcp = x + 1;
            dst = x;
            while (*srcp) {
                if (*srcp == '"' && srcp[1] == '"') { *dst++ = '"'; srcp += 2; }
                else *dst++ = *srcp++;
            }
            *dst = 0;
            f[i] = x;
        }
    }
    return n;
}

static int parse_side_char(const char *s)
{
    if (s && (s[0] == 'b' || s[0] == 'B')) return SIDE_B;
    return SIDE_W;
}

static int parse_terminal_s(const char *s)
{
    if (!s) return TERM_NONE;
    if (strcmp(s, "black5") == 0) return TERM_BLACK;
    if (strcmp(s, "white5") == 0) return TERM_WHITE;
    if (strcmp(s, "both5") == 0) return TERM_BLACK | TERM_WHITE;
    return TERM_NONE;
}

static int find_h8_root_from_nodes(void)
{
    uint64_t b[WORDS], w[WORDS];
    zero_mask(b); zero_mask(w);
    set_bit(b, 7 * BS + 7);
    return find_node(b, w, SIDE_W);
}

static void load_wl33w_filter_csv(const char *fn)
{
    FILE *fp = fopen(fn, "rb");
    char line[LINE_BUF];
    int line_no = 0, loaded = 0, dup = 0;
    if (!fp) die("cannot open wl33w_filter.csv");
    reset_graph_storage();
    while (fgets(line, sizeof(line), fp)) {
        char *f[64];
        uint64_t b[WORDS], w[WORDS];
        int nf, side_key = SIDE_W, side_field, id, existing;
        line_no++;
        if (line_no == 1 && strstr(line, "node_id,source_index") != NULL) continue;
        nf = split_csv_fields(line, f, 64);
        if (nf < 18) { bad_csv_rows++; continue; }
        if (!parse_key(f[9], b, w, &side_key)) { bad_key_rows++; continue; }
        side_field = parse_side_char(f[7]);
        if (side_field != side_key) { bad_key_rows++; continue; }
        existing = find_node(b, w, side_key);
        if (existing >= 0) { id = existing; dup++; }
        else id = add_node(b, w, side_key, -1, -1, -1);
        nodes[id].src = -1;
        nodes[id].ply = (unsigned short)atoi(f[6]);
        nodes[id].side = (unsigned char)side_key;
        nodes[id].label = (unsigned char)parse_label(f[13]);
        nodes[id].value = atoi(f[14]);
        nodes[id].depth = atoi(f[15]);
        nodes[id].bound = (unsigned char)parse_bound(f[16]);
        nodes[id].terminal = (unsigned char)parse_terminal_s(f[17]);
        nodes[id].keep = (node_total(id) >= 0 && node_total(id) <= 33 && is_proof_direction_node(id)) ? KEEP_TARGET : KEEP_NO;
        loaded++;
    }
    fclose(fp);
    wl33w_keep = (unsigned char *)xrealloc(wl33w_keep, (size_t)node_n);
    {
        int i;
        for (i = 0; i < node_n; i++) wl33w_keep[i] = (nodes[i].keep != KEEP_NO) ? 1 : 0;
    }
    root_id = find_h8_root_from_nodes();
    if (root_id < 0) die("H8 root not found in wl33w_filter.csv");
    nodes[root_id].keep = KEEP_ROOT;
    wl33w_keep[root_id] = 1;
    fprintf(stderr, "loaded wl33w_filter csv: rows=%d nodes=%d exact_duplicates=%d bad_csv=%d bad_key=%d root=%d\n", loaded, node_n, dup, bad_csv_rows, bad_key_rows, root_id);
}

static void run_rebuild_wl33w_only(const char *csv_fn, int max_total, int proof_after)
{
    int i, targets;
    fprintf(stderr, "rebuild-wl33w-only mode: loading %s ...\n", csv_fn);
    load_wl33w_filter_csv(csv_fn);
    fprintf(stderr, "building wl33w.tree using actual parent-child edges only ...\n");
    progress_last = 0;
    build_wl33w_tree_from_filter();
    targets = count_mask_nodes(wl33w_keep);
    write_tree("wl33w.tree", 1, max_total);
    write_nodes_csv("wl33w.csv", 1);
    write_edges_csv("wl33w_edges.csv", 1);
    fprintf(stderr, "wl33w tree reachable=%d unreachable_filter_nodes=%d edges=%d reachable_edges=%d transposes=%d\n",
            targets, csv_wl33_unreachable_nodes, edge_n, csv_wl33_reachable_edges, transpose_edges);
    if (!proof_after) {
        fprintf(stderr, "done. outputs: wl33w.tree/wl33w.csv/wl33w_edges.csv\n");
        return;
    }
    fprintf(stderr, "proving from rebuilt wl33w with actual-edge candidates only ...\n");
    progress_last = 0;
    run_proof();
    write_proof_edges_csv("proof_edges.csv");
    write_proof_failures_csv("proof_failures.csv");
    for (i = 0; i < node_n; i++) if (nodes[i].keep != KEEP_PROOF) nodes[i].keep = KEEP_NO;
    write_tree("proof.tree", 1, max_total);
    write_nodes_csv("proof.csv", 1);
    write_proof_only_summary("summary_proof.txt", "rebuilt_from_wl33w_filter.csv", max_total);
    fprintf(stderr, "proof root_ok=%d nodes=%d edges=%d failures=%d\n", proof_root_ok, proof_nodes, proof_edges_count, proof_failures);
    fprintf(stderr, "done. outputs: wl33w.tree/wl33w.csv/wl33w_edges.csv/proof.tree/proof.csv/proof_edges.csv/proof_failures.csv/summary_proof.txt\n");
}

static void load_tree_file(const char *fn)
{
    FILE *fp = fopen(fn, "rb");
    TreeHdr h;
    int i;
    if (!fp) die("cannot open tree file");
    if (fread(&h, sizeof(h), 1, fp) != 1) die("cannot read tree header");
    if (memcmp(h.magic, MAGIC, 7) != 0 || h.version != VERSION) die("unsupported tree format/version");
    if (h.node_record_size != (int)sizeof(NodeDisk) || h.edge_record_size != (int)sizeof(EdgeDisk)) die("tree record size mismatch");
    if (h.node_count <= 0 || h.edge_count < 0) die("bad tree counts");
    nodes = (Node *)xrealloc(nodes, sizeof(Node) * (size_t)h.node_count);
    edges = (Edge *)xrealloc(edges, sizeof(Edge) * (size_t)h.edge_count);
    node_n = node_cap = h.node_count;
    edge_n = edge_cap = h.edge_count;
    root_id = h.root;
    max_ply_seen = h.max_ply;
    transpose_edges = 0;
    edge_keep_override = NULL;
    for (i = 0; i < node_n; i++) {
        NodeDisk d;
        if (fread(&d, sizeof(d), 1, fp) != 1) die("cannot read tree node");
        memset(&nodes[i], 0, sizeof(Node));
        copy_mask(nodes[i].black, d.black);
        copy_mask(nodes[i].white, d.white);
        nodes[i].src = -1;
        nodes[i].parent = d.parent;
        nodes[i].move = d.move;
        nodes[i].first_edge = -1;
        nodes[i].last_edge = -1;
        nodes[i].hash_next = -1;
        nodes[i].child_edges = 0;
        nodes[i].transpose_in = 0;
        nodes[i].ply = d.ply;
        nodes[i].side = d.side;
        nodes[i].label = d.label;
        nodes[i].bound = d.bound;
        nodes[i].terminal = d.terminal;
        nodes[i].value = d.value;
        nodes[i].depth = d.depth;
        nodes[i].keep = (i == root_id) ? KEEP_ROOT : KEEP_TARGET;
        nodes[i].proof_state = PROOF_UNKNOWN;
        nodes[i].proof_via_sym = 0;
        nodes[i].duplicate_of = d.duplicate_of;
        nodes[i].canonical_of = d.canonical_of;
        nodes[i].selected_child = -1;
        nodes[i].proof_size = 0;
        nodes[i].proof_fail_code = 0;
        nodes[i].canon_hash = 0;
    }
    for (i = 0; i < edge_n; i++) {
        EdgeDisk d;
        int p, c;
        if (fread(&d, sizeof(d), 1, fp) != 1) die("cannot read tree edge");
        p = d.parent; c = d.child;
        if (p < 0 || p >= node_n || c < 0 || c >= node_n) die("bad tree edge endpoint");
        edges[i].parent = p;
        edges[i].child = c;
        edges[i].move = d.move;
        edges[i].transpose = d.transpose ? 1 : 0;
        edges[i].next = -1;
        if (nodes[p].last_edge >= 0) edges[nodes[p].last_edge].next = i;
        else nodes[p].first_edge = i;
        nodes[p].last_edge = i;
        nodes[p].child_edges++;
        if (edges[i].transpose) { nodes[c].transpose_in++; transpose_edges++; }
    }
    fclose(fp);
    wl33w_keep = (unsigned char *)xrealloc(wl33w_keep, (size_t)node_n);
    for (i = 0; i < node_n; i++) wl33w_keep[i] = 1;
}

static void write_proof_failures_csv(const char *fn)
{
    FILE *fp = fopen(fn, "wb");
    int i;
    char path[PATH_BUF], spath[PATH_BUF];
    if (!fp) die("cannot write proof failures csv");
    fprintf(fp, "node_id,path,label,value,total_ply_before,side,fail_code,fail_meaning,selected_child,selected_child_path,selected_child_label,selected_child_value,selected_child_total\n");
    for (i = 0; i < node_n; i++) if (nodes[i].keep == KEEP_PROOF && (nodes[i].proof_state == PROOF_FAIL || is_ignored_l_defense(i))) {
        int c = nodes[i].selected_child;
        make_path(i, path, sizeof(path));
        fprintf(fp, "%d,", i); csv_quote(fp, path);
        {
            const char *fm = "fail";
            if (nodes[i].proof_fail_code == 30) fm = "ignored_l_no_w_child";
            else if (nodes[i].proof_fail_code == 31) fm = "ignored_l_best_w_too_slow";
            else if (nodes[i].proof_fail_code == 20) fm = "l_no_w_child";
            else if (nodes[i].proof_fail_code == 21) fm = "l_best_w_too_slow";
            else if (nodes[i].proof_fail_code == 22) fm = "l_best_w_not_provable";
            else if (nodes[i].proof_fail_code == 10) fm = "w_child_l_too_slow";
            else if (nodes[i].proof_fail_code == 11) fm = "w_child_l_not_provable";
            else if (nodes[i].proof_fail_code == 13) fm = "w_over_parent_l_not_provable";
            fprintf(fp, ",%s,%d,%d,%c,%d,%s,%d,", label_s(nodes[i].label), nodes[i].value, node_total(i), nodes[i].side == SIDE_B ? 'b' : 'w', nodes[i].proof_fail_code, fm, c);
        }
        if (c >= 0 && c < node_n) {
            make_path(c, spath, sizeof(spath));
            csv_quote(fp, spath);
            fprintf(fp, ",%s,%d,%d\n", label_s(nodes[c].label), nodes[c].value, node_total(c));
        } else fprintf(fp, ",,,\n");
    }
    fclose(fp);
}

static void write_proof_only_summary(const char *fn, const char *tree_fn, int max_total)
{
    FILE *fp = fopen(fn, "wb");
    if (!fp) die("cannot write proof-only summary");
    fprintf(fp, "proof_only_input_tree=%s\n", tree_fn);
    fprintf(fp, "graph_nodes_total=%d\n", node_n);
    fprintf(fp, "graph_edges_total=%d\n", edge_n);
    fprintf(fp, "graph_transpose_edges=%d\n", transpose_edges);
    fprintf(fp, "graph_max_ply=%d\n", max_ply_seen);
    fprintf(fp, "max_total_ply=%d\n", max_total);
    fprintf(fp, "proof_symmetry_classes=%d\n", symmetry_classes);
    fprintf(fp, "proof_root_ok=%d\n", proof_root_ok);
    fprintf(fp, "proof_nodes=%d\n", proof_nodes);
    fprintf(fp, "proof_edges=%d\n", proof_edges_count);
    fprintf(fp, "proof_failures=%d\n", proof_failures);
    fprintf(fp, "proof_w_nodes_visited=%d\n", proof_w_nodes);
    fprintf(fp, "proof_l_nodes_visited=%d\n", proof_l_nodes);
    fprintf(fp, "proof_w_leaf_ok=%d\n", proof_w_leaf_ok);
    fprintf(fp, "proof_direct_candidate_edges=%d\n", proof_direct_candidate_edges);
    fprintf(fp, "proof_sym_candidate_edges=%d\n", proof_sym_candidate_edges);
    fprintf(fp, "proof_candidate_mode=actual_edges_only_no_symmetry_class_mixing\n");
    fprintf(fp, "proof_strict_parent_total_budget=%d\n", proof_strict_parent_total_budget);
    fprintf(fp, "proof_over_parent_l_repaired=%d\n", proof_over_parent_l_repaired);
    fprintf(fp, "proof_over_l_w_repaired=%d\n", proof_over_l_w_repaired);
    fprintf(fp, "proof_child_l_total_eq_parent_w_total=%d\n", proof_l_total_eq_parent);
    fprintf(fp, "proof_child_l_total_gt_parent_w_total=%d\n", proof_l_total_gt_parent);
    fprintf(fp, "proof_child_l_total_ge_parent_w_total=%d\n", proof_l_total_violation);
    fprintf(fp, "proof_l_min_w_total_gt_l_total=%d\n", proof_l_equal_violation);
    fprintf(fp, "proof_ignore_bad_leaf_w=%d\n", proof_ignore_bad_leaf_w);
    fprintf(fp, "proof_ignored_l_defenses=%d\n", proof_ignored_l_defenses);
    fprintf(fp, "proof_ignored_l_due_slow_w=%d\n", proof_ignored_l_due_slow_w);
    fprintf(fp, "proof_ignored_l_no_w=%d\n", proof_ignored_l_no_w);
    fprintf(fp, "total_rule=total_ply_before=(ply-1)+(30001-abs(value)); depth_not_used\n");
    fprintf(fp, "proof_rule_w_node=all_existing_L_children_must_verify; strict: every_child_L_total_must_be<=parent_W_total\n");
    fprintf(fp, "proof_rule_l_node=choose_min_total_W_only; strict: selected_W_total_must_be<=L_total; if_min_total_W_fails_do_not_fallback_to_slower_W; tie: smaller_proof_size\n");
    fclose(fp);
}


static void proof_current_tree(const char *tree_name, int max_total)
{
    int i;
    fprintf(stderr, "building in-memory symmetry classes ...\n");
    build_symmetry_classes_for_wl33w();
    fprintf(stderr, "symmetry classes=%d\n", symmetry_classes);
    fprintf(stderr, "proving from H8 with actual-edge candidates only ...\n");
    progress_last = 0;
    run_proof();
    write_proof_edges_csv("proof_edges.csv");
    write_proof_failures_csv("proof_failures.csv");
    for (i = 0; i < node_n; i++) if (nodes[i].keep != KEEP_PROOF) nodes[i].keep = KEEP_NO;
    write_tree("proof.tree", 1, max_total);
    write_nodes_csv("proof.csv", 1);
    write_proof_only_summary("summary_proof.txt", tree_name, max_total);
    fprintf(stderr, "proof root_ok=%d nodes=%d edges=%d failures=%d\n", proof_root_ok, proof_nodes, proof_edges_count, proof_failures);
}

static void run_prune_wl33w_tree(const char *tree_fn, int max_total, int proof_after)
{
    fprintf(stderr, "prune-wl33w-tree mode: loading %s ...\n", tree_fn);
    load_tree_file(tree_fn);
    fprintf(stderr, "loaded tree: nodes=%d edges=%d root=%d max_ply=%d transposes=%d\n", node_n, edge_n, root_id, max_ply_seen, transpose_edges);
    fprintf(stderr, "iterative pruning from wl33w tree ...\n");
    prune_wl33w_tree_iterative(tree_fn, max_total);
    fprintf(stderr, "prune done: rounds=%d removed_l=%d removed_w=%d removed_unreachable=%d final_nodes=%d final_edges=%d\n",
            prune_rounds, prune_removed_l_total, prune_removed_w_total, prune_removed_unreachable_total, prune_final_nodes, prune_final_edges);
    if (proof_after) {
        proof_current_tree("wl33w_pruned.tree", max_total);
        fprintf(stderr, "done. outputs: wl33w_pruned*.tree/csv/edges, proof.tree/proof.csv/proof_edges.csv/proof_failures.csv/summary_*.txt\n");
    } else {
        fprintf(stderr, "done. outputs: wl33w_pruned*.tree/csv/edges and summary_prune_wl33w.txt\n");
    }
}

static void run_proof_only(const char *tree_fn, int max_total)
{
    int i;
    fprintf(stderr, "proof-only mode: loading %s ...\n", tree_fn);
    load_tree_file(tree_fn);
    fprintf(stderr, "loaded tree: nodes=%d edges=%d root=%d max_ply=%d transposes=%d\n", node_n, edge_n, root_id, max_ply_seen, transpose_edges);
    fprintf(stderr, "building in-memory symmetry classes ...\n");
    build_symmetry_classes_for_wl33w();
    fprintf(stderr, "symmetry classes=%d\n", symmetry_classes);
    fprintf(stderr, "proving from H8 with actual-edge candidates only ...\n");
    progress_last = 0;
    run_proof();
    write_proof_edges_csv("proof_edges.csv");
    write_proof_failures_csv("proof_failures.csv");
    for (i = 0; i < node_n; i++) if (nodes[i].keep != KEEP_PROOF) nodes[i].keep = KEEP_NO;
    write_tree("proof.tree", 1, max_total);
    write_nodes_csv("proof.csv", 1);
    write_proof_only_summary("summary_proof.txt", tree_fn, max_total);
    fprintf(stderr, "proof root_ok=%d nodes=%d edges=%d failures=%d\n", proof_root_ok, proof_nodes, proof_edges_count, proof_failures);
    fprintf(stderr, "done. outputs: proof.tree/proof.csv/proof_edges.csv/proof_failures.csv/summary_proof.txt\n");
}

static void usage(const char *argv0)
{
    fprintf(stderr, "usage:\n");
    fprintf(stderr, "  %s rapfi_with_depth.csv [--max-total-ply 33]\n", argv0);
    fprintf(stderr, "  %s --proof-only wl33w.tree [--max-total-ply 33]\n", argv0);
    fprintf(stderr, "  %s --rebuild-wl33w-only wl33w_filter.csv [--max-total-ply 33] [--proof-after]\n", argv0);
    fprintf(stderr, "  %s --prune-wl33w-tree wl33w.tree [--max-total-ply 33] [--proof-after]\n", argv0);
    fprintf(stderr, "  %s --process-wl33w-tree wl33w.tree [--max-total-ply 33] [--proof-after]\n", argv0);
}

int main(int argc, char **argv)
{
    int max_total = 33;
    int i;
    if (argc < 2) { usage(argv[0]); return 2; }
    if (strcmp(argv[1], "--proof-only") == 0) {
        const char *tree_fn;
        if (argc < 3) { usage(argv[0]); return 2; }
        tree_fn = argv[2];
        for (i = 3; i < argc; i++) {
            if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) max_total = atoi(argv[++i]);
            else { usage(argv[0]); return 2; }
        }
        if (max_total < 1 || max_total > 225) die("bad --max-total-ply");
        run_proof_only(tree_fn, max_total);
        return 0;
    }
    if (strcmp(argv[1], "--prune-wl33w-tree") == 0) {
        const char *tree_fn;
        int proof_after = 0;
        if (argc < 3) { usage(argv[0]); return 2; }
        tree_fn = argv[2];
        for (i = 3; i < argc; i++) {
            if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) max_total = atoi(argv[++i]);
            else if (strcmp(argv[i], "--proof-after") == 0) proof_after = 1;
            else { usage(argv[0]); return 2; }
        }
        if (max_total < 1 || max_total > 225) die("bad --max-total-ply");
        run_prune_wl33w_tree(tree_fn, max_total, proof_after);
        return 0;
    }
    if (strcmp(argv[1], "--process-wl33w-tree") == 0) {
        const char *tree_fn;
        int proof_after = 0;
        if (argc < 3) { usage(argv[0]); return 2; }
        tree_fn = argv[2];
        for (i = 3; i < argc; i++) {
            if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) max_total = atoi(argv[++i]);
            else if (strcmp(argv[i], "--proof-after") == 0) proof_after = 1;
            else { usage(argv[0]); return 2; }
        }
        if (max_total < 1 || max_total > 225) die("bad --max-total-ply");
        run_process_wl33w_tree(tree_fn, max_total, proof_after);
        return 0;
    }
    if (strcmp(argv[1], "--rebuild-wl33w-only") == 0) {
        const char *csv_fn;
        int proof_after = 0;
        if (argc < 3) { usage(argv[0]); return 2; }
        csv_fn = argv[2];
        for (i = 3; i < argc; i++) {
            if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) max_total = atoi(argv[++i]);
            else if (strcmp(argv[i], "--proof-after") == 0) proof_after = 1;
            else { usage(argv[0]); return 2; }
        }
        if (max_total < 1 || max_total > 225) die("bad --max-total-ply");
        run_rebuild_wl33w_only(csv_fn, max_total, proof_after);
        return 0;
    }
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) max_total = atoi(argv[++i]);
        else { usage(argv[0]); return 2; }
    }
    if (max_total < 1 || max_total > 225) die("bad --max-total-ply");
    run_pipeline(argv[1], max_total);
    return 0;
}
