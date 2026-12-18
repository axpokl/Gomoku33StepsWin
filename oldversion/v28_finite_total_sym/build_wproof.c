#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <time.h>

#define BOARD_SIZE 15
#define BOARD_CELLS 225
#define MASK_WORDS 4
#define KEY_BUF_SIZE 2048
#define TREE_FILE_VERSION 6
#define TREE_MAGIC "G33TREE6"

#define SIDE_BLACK 0
#define SIDE_WHITE 1
#define TERM_NONE 0
#define TERM_BLACK 1
#define TERM_WHITE 2
#define TERM_BOTH 3
#define BOUND_NONE 0
#define BOUND_EXACT 1
#define BOUND_LOWER 2
#define BOUND_UPPER 3
#define LABEL_NONE 0
#define LABEL_NULL 1
#define LABEL_W 2
#define LABEL_L 3
#define LABEL_OTHER 4
#define CALC_UNKNOWN 0
#define CALC_BWIN 1
#define CALC_FAIL 2
#define MATE_BASE 30001
#define MATE_LIMIT 10000
#define INF_MATE_STEPS 100000000
#define MAX_CANDIDATES (BOARD_CELLS * 8)

typedef struct TreeNode {
    uint64_t black[MASK_WORDS];
    uint64_t white[MASK_WORDS];
    int pos_idx;
    int parent;
    int first_child;
    int last_child;
    int left;
    int right;
    int first_edge;
    int last_edge;
    int next_ply;
    int hash_next;
    int move_pos;
    int chosen_pos;
    int default_pos;
    int orig_value;
    int orig_depth;
    int calc_depth;
    int child_count;
    int edge_count;
    unsigned short ply;
    unsigned short legal_count;
    unsigned short near_count;
    unsigned short near_found_count;
    unsigned short near_missing_count;
    unsigned short far_count;
    unsigned short far_found_count;
    unsigned short far_assumed_count;
    unsigned short default_count;
    unsigned short default_total;
    unsigned char side;
    unsigned char terminal;
    unsigned char bound;
    unsigned char label;
    unsigned char calc;
    unsigned char duplicate;
    unsigned char used_default;
    unsigned char far_explicit_fail;
    unsigned char reserved;
} TreeNode;

typedef struct TreeEdge {
    int parent;
    int child;
    int move_pos;
    int next;
    int left;
    int right;
    unsigned char is_transpose;
    unsigned char reserved[3];
} TreeEdge;

typedef struct TreeFileHeader {
    char magic[8];
    int version;
    int board_size;
    int mask_words;
    int tree_count;
    int edge_count;
    int tree_root;
    int max_ply;
    int defense_radius;
    int default_ratio_percent;
    int strict_far;
    int reserved[8];
} TreeFileHeader;

static TreeNode *src_nodes = NULL;
static TreeEdge *src_edges = NULL;
static int src_count = 0;
static int src_edge_count = 0;
static int src_root = -1;
static int src_max_ply = 0;

static TreeNode *proof_nodes = NULL;
static TreeEdge *proof_edges = NULL;
static int proof_count = 0;
static int proof_cap = 0;
static int proof_edge_count = 0;
static int proof_edge_cap = 0;
static int proof_root = -1;
static int proof_max_ply = 0;

static unsigned char *calc = NULL;
static int *calc_depth = NULL;
static int *opt_score = NULL;
static int *chosen_edge = NULL;
static unsigned char *has_direct_w_child = NULL;
static int *required_l_count = NULL;
static int *ignored_l_leaf_count = NULL;
static int *candidate_w_count = NULL;
static int *candidate_w_proven_count = NULL;
static char **src_keys = NULL;
static int *hash_slots = NULL;
static int hash_cap = 0;

typedef struct VirtualChild {
    int move_pos;              /* move coordinate in current source orientation */
    int child;                 /* matched source node index */
    int child_actual_to_source;/* transform id: actual child board -> child source board */
} VirtualChild;

static int max_total_ply = 33;
static int root_verified = 0;
static int l_leaf_ignored_total = 0;
static int failed_required_l_total = 0;
static int black_choice_nodes = 0;
static int white_cover_nodes = 0;
static int final_w_leaf_count = 0;
static int final_bad_leaf_count = 0;
static int build_error_count = 0;
static int selection_audit_errors = 0;
static int proof_recalc_fail_count = 0;
static int selected_finite_w_count = 0;
static int selected_wstar_count = 0;
static int wstar_selection_violation_count = 0;
static int symmetry_compressed_l_children = 0;
static int finite_w_total_pruned = 0;
static int wstar_pruned = 0;
typedef struct ErrorRecord {
    char type[64];
    int node;
    char path[512];
    char detail[512];
} ErrorRecord;

static ErrorRecord *error_records = NULL;
static int error_record_count = 0;
static int error_record_cap = 0;
static const char *error_output_path = "error_proof_wleaf.csv";
static int progress_interval_sec = 5;
static time_t progress_start_time = 0;
static time_t progress_last_time = 0;

static void progress_report(const char *stage, long long done, long long total, int force)
{
    time_t now;
    double pct;
    if (progress_interval_sec <= 0) return;
    now = time(NULL);
    if (progress_start_time == 0) {
        progress_start_time = now;
        progress_last_time = now;
    }
    if (!force && now - progress_last_time < progress_interval_sec) return;
    pct = total > 0 ? (double)done * 100.0 / (double)total : 100.0;
    printf("%s: %lld/%lld %.2f%% elapsed=%ld sec\n",
        stage ? stage : "progress", done, total, pct, (long)(now - progress_start_time));
    fflush(stdout);
    progress_last_time = now;
}

static void die(const char *msg)
{
    fprintf(stderr, "fatal: %s\n", msg);
    exit(1);
}

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static void *xrealloc(void *p, size_t n)
{
    void *q = realloc(p, n ? n : 1);
    if (!q) die("out of memory");
    return q;
}

static void csv_sanitize_copy(char *dst, size_t dst_size, const char *src)
{
    size_t i;
    if (dst_size == 0) return;
    if (!src) src = "";
    for (i = 0; i + 1 < dst_size && src[i]; i++) {
        char c = src[i];
        if (c == ',' || c == '\r' || c == '\n') c = ' ';
        dst[i] = c;
    }
    dst[i] = '\0';
}

static void log_error(const char *type, int node, const char *path, const char *detail)
{
    ErrorRecord *r;
    build_error_count++;
    if (error_record_count >= error_record_cap) {
        error_record_cap = error_record_cap ? error_record_cap * 2 : 128;
        error_records = (ErrorRecord *)xrealloc(error_records, (size_t)error_record_cap * sizeof(ErrorRecord));
    }
    r = &error_records[error_record_count++];
    csv_sanitize_copy(r->type, sizeof(r->type), type);
    r->node = node;
    csv_sanitize_copy(r->path, sizeof(r->path), path);
    csv_sanitize_copy(r->detail, sizeof(r->detail), detail);
}

static void write_errors_csv_if_needed(void)
{
    FILE *fp;
    int i;
    if (build_error_count <= 0) return;
    if (!error_output_path || !*error_output_path) return;
    fp = fopen(error_output_path, "wb");
    if (!fp) die("cannot open error csv");
    fprintf(fp, "type,source_tree_id,path,detail\r\n");
    for (i = 0; i < error_record_count; i++) {
        fprintf(fp, "%s,%d,%s,%s\r\n",
            error_records[i].type,
            error_records[i].node,
            error_records[i].path,
            error_records[i].detail);
    }
    fclose(fp);
}

static int bit_test(const uint64_t mask[MASK_WORDS], int pos)
{
    return (int)((mask[pos >> 6] >> (pos & 63)) & 1ULL);
}

static void pos_to_coord(int pos, char *out)
{
    int x = pos % BOARD_SIZE;
    int y = pos / BOARD_SIZE + 1;
    if (pos < 0 || pos >= BOARD_CELLS) {
        strcpy(out, "");
        return;
    }
    snprintf(out, 16, "%c%d", 'a' + x, y);
}

static void append_text(char *out, int out_size, int *used, const char *s)
{
    int n;
    if (*used >= out_size) return;
    n = snprintf(out + *used, out_size - *used, "%s", s);
    if (n < 0 || n >= out_size - *used) {
        out[out_size - 1] = '\0';
        *used = out_size - 1;
        return;
    }
    *used += n;
}

static void append_coord(char *out, int out_size, int *used, int pos)
{
    char c[16];
    pos_to_coord(pos, c);
    append_text(out, out_size, used, c);
}

static void append_coord_list(char *out, int out_size, int *used, const uint64_t mask[MASK_WORDS])
{
    int x, y;
    for (x = 0; x < BOARD_SIZE; x++) {
        for (y = 0; y < BOARD_SIZE; y++) {
            int pos = y * BOARD_SIZE + x;
            if (bit_test(mask, pos)) append_coord(out, out_size, used, pos);
        }
    }
}

static void build_key_from_masks(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, char *out, int out_size)
{
    int used = 0;
    out[0] = '\0';
    append_text(out, out_size, &used, "f-15-15-");
    append_coord_list(out, out_size, &used, black);
    append_text(out, out_size, &used, "-");
    append_coord_list(out, out_size, &used, white);
    append_text(out, out_size, &used, side == SIDE_BLACK ? "-b" : "-w");
}


static int coord_to_pos_xy(int x, int y)
{
    return y * BOARD_SIZE + x;
}

static int transform_pos_id(int tr, int pos)
{
    int x = pos % BOARD_SIZE;
    int y = pos / BOARD_SIZE;
    int n = BOARD_SIZE - 1;
    int tx = x, ty = y;
    switch (tr) {
    case 0: tx = x;     ty = y;     break;              /* identity */
    case 1: tx = n - y; ty = x;     break;              /* rotate 90 */
    case 2: tx = n - x; ty = n - y; break;              /* rotate 180 */
    case 3: tx = y;     ty = n - x; break;              /* rotate 270 */
    case 4: tx = n - x; ty = y;     break;              /* mirror vertical */
    case 5: tx = x;     ty = n - y; break;              /* mirror horizontal */
    case 6: tx = y;     ty = x;     break;              /* mirror main diagonal */
    case 7: tx = n - y; ty = n - x; break;              /* mirror anti diagonal */
    default: tx = x;    ty = y;     break;
    }
    return coord_to_pos_xy(tx, ty);
}

static int inverse_transform_id(int tr)
{
    switch (tr) {
    case 0: return 0;
    case 1: return 3;
    case 2: return 2;
    case 3: return 1;
    case 4: return 4;
    case 5: return 5;
    case 6: return 6;
    case 7: return 7;
    default: return 0;
    }
}

static int compose_transform_id(int a, int b)
{
    /* result(pos) = a(b(pos)) */
    int p;
    {
        int r;
        for (r = 0; r < 8; r++) {
            int ok = 1;
            for (p = 0; p < BOARD_CELLS; p++) {
                if (transform_pos_id(r, p) != transform_pos_id(a, transform_pos_id(b, p))) {
                    ok = 0;
                    break;
                }
            }
            if (ok) return r;
        }
    }
    return 0;
}

static void mask_clear(uint64_t mask[MASK_WORDS])
{
    int i;
    for (i = 0; i < MASK_WORDS; i++) mask[i] = 0ULL;
}

static void mask_set(uint64_t mask[MASK_WORDS], int pos)
{
    mask[pos >> 6] |= (1ULL << (pos & 63));
}

static void transform_mask(const uint64_t in[MASK_WORDS], uint64_t out[MASK_WORDS], int tr)
{
    int pos;
    mask_clear(out);
    for (pos = 0; pos < BOARD_CELLS; pos++) {
        if (bit_test(in, pos)) mask_set(out, transform_pos_id(tr, pos));
    }
}

static char *xstrdup_local(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *)xmalloc(n);
    memcpy(p, s, n);
    return p;
}

static uint64_t hash_string_fnv1a(const char *s)
{
    uint64_t h = 1469598103934665603ULL;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 1099511628211ULL;
    }
    return h;
}

static int next_power_of_two_int(int x)
{
    int n = 1;
    while (n < x) n <<= 1;
    return n;
}

static void build_source_key_map(void)
{
    int i;
    char key[KEY_BUF_SIZE];
    printf("building source key map: nodes=%d\n", src_count);
    fflush(stdout);
    hash_cap = next_power_of_two_int(src_count * 4 + 16);
    hash_slots = (int *)xmalloc((size_t)hash_cap * sizeof(int));
    src_keys = (char **)xmalloc((size_t)src_count * sizeof(char *));
    for (i = 0; i < hash_cap; i++) hash_slots[i] = -1;
    for (i = 0; i < src_count; i++) {
        uint64_t h;
        int slot;
        build_key_from_masks(src_nodes[i].black, src_nodes[i].white, src_nodes[i].side, key, sizeof(key));
        src_keys[i] = xstrdup_local(key);
        h = hash_string_fnv1a(key);
        slot = (int)(h & (uint64_t)(hash_cap - 1));
        while (hash_slots[slot] >= 0) {
            if (strcmp(src_keys[hash_slots[slot]], key) == 0) break;
            slot = (slot + 1) & (hash_cap - 1);
        }
        if (hash_slots[slot] < 0) hash_slots[slot] = i;
        progress_report("key map", i + 1, src_count, 0);
    }
    progress_report("key map", src_count, src_count, 1);
}

static int find_source_key(const char *key)
{
    uint64_t h;
    int slot;
    int guard = 0;
    if (!hash_slots || hash_cap <= 0) return -1;
    h = hash_string_fnv1a(key);
    slot = (int)(h & (uint64_t)(hash_cap - 1));
    while (hash_slots[slot] >= 0 && guard++ < hash_cap) {
        int idx = hash_slots[slot];
        if (strcmp(src_keys[idx], key) == 0) return idx;
        slot = (slot + 1) & (hash_cap - 1);
    }
    return -1;
}

static int is_occupied_node(const TreeNode *n, int pos)
{
    return bit_test(n->black, pos) || bit_test(n->white, pos);
}

static void sort_virtual_children(VirtualChild out[MAX_CANDIDATES], int cnt)
{
    int i;
    for (i = 1; i < cnt; i++) {
        VirtualChild v = out[i];
        int j = i - 1;
        while (j >= 0 && (out[j].move_pos > v.move_pos ||
               (out[j].move_pos == v.move_pos && out[j].child > v.child))) {
            out[j + 1] = out[j];
            j--;
        }
        out[j + 1] = v;
    }
}

/*
 * Fast symmetry-aware child generation.
 *
 * v24/v25 tried every empty point and then tried all 8 symmetric keys. That is
 * extremely expensive: about nodes * 225 * 8 full-board transformations, and it
 * is repeated in several passes.
 *
 * Here we do the inverse: for the current node, find all symmetric parent keys
 * that already exist in tree.g33, then copy their existing tree edges back to
 * the current orientation. This preserves the same symmetry coverage but costs
 * at most 8 parent lookups plus the actual edge count.
 */
static int generate_virtual_children(int idx, VirtualChild out[MAX_CANDIDATES])
{
    const TreeNode *n;
    int tr;
    int cnt = 0;
    char key[KEY_BUF_SIZE];
    uint64_t tb[MASK_WORDS];
    uint64_t tw[MASK_WORDS];
    if (idx < 0 || idx >= src_count) return 0;
    n = &src_nodes[idx];

    /*
     * Keep all symmetric/rotated candidate edges first, then let the proof
     * selector filter them by finite value and total-ply limit.  Earlier
     * versions deduplicated by actual move too early; that could keep a weak
     * representative such as W43 and hide a stronger symmetric W31 source.
     */
    for (tr = 0; tr < 8; tr++) {
        int parent_src;
        int inv = inverse_transform_id(tr);
        int e;
        transform_mask(n->black, tb, tr);
        transform_mask(n->white, tw, tr);
        build_key_from_masks(tb, tw, n->side, key, sizeof(key));
        parent_src = find_source_key(key);
        if (parent_src < 0 || parent_src >= src_count) continue;
        for (e = src_nodes[parent_src].first_edge; e >= 0; e = src_edges[e].next) {
            int child = src_edges[e].child;
            int actual_move;
            if (child < 0 || child >= src_count) continue;
            if ((int)src_nodes[child].ply > max_total_ply + 1) continue;
            if (src_nodes[child].side == n->side) continue;
            actual_move = transform_pos_id(inv, src_edges[e].move_pos);
            if (actual_move < 0 || actual_move >= BOARD_CELLS) continue;
            if (is_occupied_node(n, actual_move)) continue;
            if (cnt < MAX_CANDIDATES) {
                out[cnt].move_pos = actual_move;
                out[cnt].child = child;
                out[cnt].child_actual_to_source = tr;
                cnt++;
            }
        }
    }
    sort_virtual_children(out, cnt);
    return cnt;
}

static const char *label_name(int label)
{
    switch (label) {
    case LABEL_NONE: return "(none)";
    case LABEL_NULL: return "(null)";
    case LABEL_W: return "w";
    case LABEL_L: return "l";
    default: return "other";
    }
}

static const char *bound_name(int bound)
{
    switch (bound) {
    case BOUND_EXACT: return "exact";
    case BOUND_LOWER: return "lower";
    case BOUND_UPPER: return "upper";
    default: return "none";
    }
}

static const char *calc_name(int c)
{
    return c == CALC_BWIN ? "win" : "fail";
}

static int finite_mate_steps_from_value(int v)
{
    int av;
    int s;
    if (v == -MATE_LIMIT || v == MATE_LIMIT) return -1;
    if (v > -MATE_LIMIT && v < MATE_LIMIT) return -1;
    av = v < 0 ? -v : v;
    s = MATE_BASE - av;
    if (s < 0) return -1;
    return s;
}

static int w_total_ply_score(const TreeNode *n)
{
    int s;
    int pre_ply;
    if (!n) return INF_MATE_STEPS;
    s = finite_mate_steps_from_value(n->orig_value);
    if (s < 0) return INF_MATE_STEPS;
    /* A W node is the board after black has just made the candidate move.
       The displayed W/M count belongs to the position before that move is
       counted, so total proof length is (ply - 1) + displayed steps. */
    pre_ply = (int)n->ply > 0 ? (int)n->ply - 1 : 0;
    return pre_ply + s;
}

static int is_w_node(const TreeNode *n)
{
    int total;
    if (!n || n->side != SIDE_WHITE) return 0;
    if (n->orig_value >= -MATE_LIMIT) return 0; /* remove W* and non-W */
    total = w_total_ply_score(n);
    return total <= max_total_ply;
}

static int is_l_node(const TreeNode *n)
{
    if (!n || n->side != SIDE_BLACK) return 0;
    if (n->orig_value <= MATE_LIMIT) return 0; /* remove L* and non-L */
    return (int)n->ply <= max_total_ply;
}

static int mate_step_score(const TreeNode *n)
{
    int s;
    if (!n) return INF_MATE_STEPS;
    s = finite_mate_steps_from_value(n->orig_value);
    return s >= 0 ? s : INF_MATE_STEPS;
}

static int mate_total_score(const TreeNode *n)
{
    if (!n) return INF_MATE_STEPS;
    if (n->side == SIDE_WHITE && n->orig_value < -MATE_LIMIT) return w_total_ply_score(n);
    return mate_step_score(n);
}

static void mate_display_string(const TreeNode *n, char *out, size_t out_size)
{
    int s;
    if (!n) { if (out_size) out[0] = '\0'; return; }
    if (is_w_node(n)) {
        if (n->orig_value == -MATE_LIMIT) snprintf(out, out_size, "W*");
        else { s = mate_step_score(n); snprintf(out, out_size, "W%d", s); }
    } else if (is_l_node(n)) {
        if (n->orig_value == MATE_LIMIT) snprintf(out, out_size, "L*");
        else { s = mate_step_score(n); snprintf(out, out_size, "L%d", s); }
    } else {
        if (out_size) out[0] = '\0';
    }
}

static void read_tree_binary(const char *path)
{
    FILE *fp;
    TreeFileHeader h;
    fp = fopen(path, "rb");
    if (!fp) die("cannot open source tree");
    if (fread(&h, sizeof(h), 1, fp) != 1) die("cannot read tree header");
    if (memcmp(h.magic, TREE_MAGIC, 8) != 0) die("bad tree magic");
    if (h.version != TREE_FILE_VERSION) die("unsupported tree version");
    if (h.board_size != BOARD_SIZE || h.mask_words != MASK_WORDS) die("board size mismatch");
    src_count = h.tree_count;
    src_edge_count = h.edge_count;
    src_root = h.tree_root;
    if (src_count < 0 || src_edge_count < 0 || src_root < 0 || src_root >= src_count) die("invalid tree header counts");
    src_max_ply = h.max_ply;
    src_nodes = (TreeNode *)xmalloc((size_t)src_count * sizeof(TreeNode));
    src_edges = (TreeEdge *)xmalloc((size_t)src_edge_count * sizeof(TreeEdge));
    if (src_count > 0 && fread(src_nodes, sizeof(TreeNode), (size_t)src_count, fp) != (size_t)src_count) die("cannot read tree nodes");
    if (src_edge_count > 0 && fread(src_edges, sizeof(TreeEdge), (size_t)src_edge_count, fp) != (size_t)src_edge_count) die("cannot read tree edges");
    fclose(fp);
}

static void ensure_proof_node_cap(void)
{
    if (proof_count < proof_cap) return;
    proof_cap = proof_cap ? proof_cap * 2 : 1024;
    proof_nodes = (TreeNode *)xrealloc(proof_nodes, (size_t)proof_cap * sizeof(TreeNode));
}

static void ensure_proof_edge_cap(void)
{
    if (proof_edge_count < proof_edge_cap) return;
    proof_edge_cap = proof_edge_cap ? proof_edge_cap * 2 : 1024;
    proof_edges = (TreeEdge *)xrealloc(proof_edges, (size_t)proof_edge_cap * sizeof(TreeEdge));
}

static int add_proof_node_from_src(int src_idx, int parent, int move_pos)
{
    TreeNode *t;
    int idx;
    ensure_proof_node_cap();
    idx = proof_count++;
    t = &proof_nodes[idx];
    *t = src_nodes[src_idx];
    t->pos_idx = src_idx;
    t->parent = parent;
    t->first_child = -1;
    t->last_child = -1;
    t->left = -1;
    t->right = -1;
    t->first_edge = -1;
    t->last_edge = -1;
    t->next_ply = -1;
    t->hash_next = -1;
    t->move_pos = move_pos;
    t->chosen_pos = -1;
    t->default_pos = -1;
    t->calc = calc[src_idx];
    t->calc_depth = calc_depth[src_idx];
    t->child_count = 0;
    t->edge_count = 0;
    if ((int)t->ply > proof_max_ply) proof_max_ply = (int)t->ply;
    if (parent >= 0) {
        TreeNode *p = &proof_nodes[parent];
        t->left = p->last_child;
        if (p->last_child >= 0) proof_nodes[p->last_child].right = idx;
        else p->first_child = idx;
        p->last_child = idx;
        p->child_count++;
    }
    return idx;
}


static int add_proof_node_from_src_mapped(int src_idx, int parent, int move_pos, int source_to_actual)
{
    int idx = add_proof_node_from_src(src_idx, parent, move_pos);
    uint64_t tb[MASK_WORDS];
    uint64_t tw[MASK_WORDS];
    transform_mask(src_nodes[src_idx].black, tb, source_to_actual);
    transform_mask(src_nodes[src_idx].white, tw, source_to_actual);
    memcpy(proof_nodes[idx].black, tb, sizeof(tb));
    memcpy(proof_nodes[idx].white, tw, sizeof(tw));
    return idx;
}

static int add_proof_edge(int parent, int child, int move_pos)
{
    TreeEdge *e;
    int idx;
    ensure_proof_edge_cap();
    idx = proof_edge_count++;
    e = &proof_edges[idx];
    memset(e, 0, sizeof(TreeEdge));
    e->parent = parent;
    e->child = child;
    e->move_pos = move_pos;
    e->next = -1;
    e->left = proof_nodes[parent].last_edge;
    e->right = -1;
    e->is_transpose = 0;
    if (proof_nodes[parent].last_edge >= 0) {
        proof_edges[proof_nodes[parent].last_edge].right = idx;
        proof_edges[proof_nodes[parent].last_edge].next = idx;
    } else {
        proof_nodes[parent].first_edge = idx;
    }
    proof_nodes[parent].last_edge = idx;
    proof_nodes[parent].edge_count++;
    return idx;
}

static void write_tree_binary(const char *path)
{
    FILE *fp;
    TreeFileHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, TREE_MAGIC, 8);
    h.version = TREE_FILE_VERSION;
    h.board_size = BOARD_SIZE;
    h.mask_words = MASK_WORDS;
    h.tree_count = proof_count;
    h.edge_count = proof_edge_count;
    h.tree_root = proof_root;
    h.max_ply = proof_max_ply;
    h.defense_radius = 3;
    h.default_ratio_percent = 60;
    h.strict_far = 0;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open proof tree output");
    if (fwrite(&h, sizeof(h), 1, fp) != 1) die("cannot write tree header");
    if (proof_count > 0 && fwrite(proof_nodes, sizeof(TreeNode), (size_t)proof_count, fp) != (size_t)proof_count) die("cannot write proof nodes");
    if (proof_edge_count > 0 && fwrite(proof_edges, sizeof(TreeEdge), (size_t)proof_edge_count, fp) != (size_t)proof_edge_count) die("cannot write proof edges");
    fclose(fp);
}

static int compare_candidate_child_virtual(const VirtualChild *cur_v, const VirtualChild *cand_v)
{
    TreeNode *cur;
    TreeNode *cand;
    int cur_score;
    int cand_score;
    int cur_direct;
    int cand_direct;
    int cur_calc;
    int cand_calc;
    if (!cur_v || cur_v->child < 0) return 1;
    cur = &src_nodes[cur_v->child];
    cand = &src_nodes[cand_v->child];

    /*
     * Selection policy v27:
     *   1. Prefer smaller direct value-derived mate step.
     *      W* has INF_MATE_STEPS, so any finite W beats W*.
     *   2. Then prefer smaller subtree opt_score.
     *   3. Then smaller proof calc_depth.
     *   4. Then stable coordinate order.
     *
     * v26 compared opt_score first, which could choose W43 over a direct W31
     * when both continuations eventually contained W* leaves.
     */
    cur_direct = mate_total_score(cur);
    cand_direct = mate_total_score(cand);
    if (cand_direct != cur_direct) return cand_direct < cur_direct;

    cur_score = opt_score[cur_v->child] >= 0 ? opt_score[cur_v->child] : INF_MATE_STEPS;
    cand_score = opt_score[cand_v->child] >= 0 ? opt_score[cand_v->child] : INF_MATE_STEPS;
    if (cand_score != cur_score) return cand_score < cur_score;

    cur_calc = calc_depth[cur_v->child] >= 0 ? calc_depth[cur_v->child] : INT_MAX / 4;
    cand_calc = calc_depth[cand_v->child] >= 0 ? calc_depth[cand_v->child] : INT_MAX / 4;
    if (cand_calc != cur_calc) return cand_calc < cur_calc;

    return cand_v->move_pos < cur_v->move_pos;
}

static int l_node_has_direct_w_child(int idx)
{
    VirtualChild vc[MAX_CANDIDATES];
    int n, k;
    if (idx < 0 || idx >= src_count) return 0;
    n = generate_virtual_children(idx, vc);
    for (k = 0; k < n; k++) {
        int c = vc[k].child;
        if (c < 0 || c >= src_count) continue;
        if (is_w_node(&src_nodes[c])) return 1;
    }
    return 0;
}

static void compute_direct_w_child_flags(void)
{
    int i;
    int l_nodes = 0;
    int done = 0;
    has_direct_w_child = (unsigned char *)xmalloc((size_t)src_count * sizeof(unsigned char));
    for (i = 0; i < src_count; i++) {
        has_direct_w_child[i] = 0;
        if (is_l_node(&src_nodes[i])) l_nodes++;
    }
    printf("scanning L nodes for direct W continuations: L_nodes=%d\n", l_nodes);
    fflush(stdout);
    for (i = 0; i < src_count; i++) {
        if (is_l_node(&src_nodes[i])) {
            if (l_node_has_direct_w_child(i)) has_direct_w_child[i] = 1;
            done++;
            progress_report("direct-W scan", done, l_nodes, 0);
        }
    }
    progress_report("direct-W scan", l_nodes, l_nodes, 1);
}

static void compute_proof_from_source(void)
{
    int ply;
    int i;
    int max_ply_seen = 0;
    calc = (unsigned char *)xmalloc((size_t)src_count * sizeof(unsigned char));
    calc_depth = (int *)xmalloc((size_t)src_count * sizeof(int));
    opt_score = (int *)xmalloc((size_t)src_count * sizeof(int));
    chosen_edge = (int *)xmalloc((size_t)src_count * sizeof(int)); /* stores chosen move_pos, not an edge id, in v24 */
    required_l_count = (int *)xmalloc((size_t)src_count * sizeof(int));
    ignored_l_leaf_count = (int *)xmalloc((size_t)src_count * sizeof(int));
    candidate_w_count = (int *)xmalloc((size_t)src_count * sizeof(int));
    candidate_w_proven_count = (int *)xmalloc((size_t)src_count * sizeof(int));
    for (i = 0; i < src_count; i++) {
        calc[i] = CALC_FAIL;
        calc_depth[i] = -1;
        opt_score[i] = -1;
        chosen_edge[i] = -1;
        required_l_count[i] = 0;
        ignored_l_leaf_count[i] = 0;
        candidate_w_count[i] = 0;
        candidate_w_proven_count[i] = 0;
        if ((int)src_nodes[i].ply > max_ply_seen) max_ply_seen = (int)src_nodes[i].ply;
    }
    if (max_ply_seen > max_total_ply) max_ply_seen = max_total_ply;
    build_source_key_map();
    compute_direct_w_child_flags();

    printf("running value-based proof DP: max_ply_seen=%d max_total_ply=%d\n", max_ply_seen, max_total_ply);
    fflush(stdout);
    for (ply = max_ply_seen; ply >= 0; ply--) {
        for (i = 0; i < src_count; i++) {
            TreeNode *n = &src_nodes[i];
            if ((int)n->ply != ply) continue;
            if ((int)n->ply > max_total_ply) continue;

            if (n->side == SIDE_WHITE) {
                VirtualChild vc[MAX_CANDIDATES];
                int vn, k;
                int ok = 1;
                int worst_depth = 0;
                int worst_score = mate_total_score(n);
                int required = 0;
                int ignored = 0;
                if (!is_w_node(n)) continue;
                vn = generate_virtual_children(i, vc);
                for (k = 0; k < vn; k++) {
                    int c = vc[k].child;
                    if (c < 0 || c >= src_count) continue;
                    if (!is_l_node(&src_nodes[c])) continue;
                    if (calc[c] != CALC_BWIN || calc_depth[c] < 0) {
                        if (!has_direct_w_child[c]) {
                            ignored++;
                            continue;
                        }
                        ok = 0;
                        failed_required_l_total++;
                        break;
                    }
                    required++;
                    if (calc_depth[c] + 1 > worst_depth) worst_depth = calc_depth[c] + 1;
                    if (opt_score[c] > worst_score) worst_score = opt_score[c];
                }
                required_l_count[i] = required;
                ignored_l_leaf_count[i] = ignored;
                l_leaf_ignored_total += ignored;
                if (ok) {
                    calc[i] = CALC_BWIN;
                    calc_depth[i] = required > 0 ? worst_depth : 0;
                    opt_score[i] = worst_score;
                }
            } else {
                VirtualChild vc[MAX_CANDIDATES];
                VirtualChild best_v;
                int has_best = 0;
                int vn, k;
                int candidates = 0;
                int proven = 0;
                int finite_proven = 0;
                int wstar_proven = 0;
                if (!is_l_node(n)) continue;
                vn = generate_virtual_children(i, vc);
                best_v.child = -1;
                best_v.move_pos = -1;
                best_v.child_actual_to_source = 0;
                for (k = 0; k < vn; k++) {
                    int c = vc[k].child;
                    if (c < 0 || c >= src_count) continue;
                    if (!is_w_node(&src_nodes[c])) continue;
                    candidates++;
                    if (calc[c] != CALC_BWIN || calc_depth[c] < 0) continue;
                    proven++;
                    if (mate_step_score(&src_nodes[c]) >= INF_MATE_STEPS) wstar_proven++;
                    else finite_proven++;
                    if (!has_best || compare_candidate_child_virtual(&best_v, &vc[k])) {
                        best_v = vc[k];
                        has_best = 1;
                    }
                }
                candidate_w_count[i] = candidates;
                candidate_w_proven_count[i] = proven;
                if (has_best) {
                    int chosen_direct = mate_total_score(&src_nodes[best_v.child]);
                    chosen_edge[i] = best_v.move_pos;
                    calc[i] = CALC_BWIN;
                    calc_depth[i] = calc_depth[best_v.child] + 1;
                    opt_score[i] = opt_score[best_v.child];
                    if (chosen_direct >= INF_MATE_STEPS) {
                        selected_wstar_count++;
                        if (finite_proven > 0) wstar_selection_violation_count++;
                    } else {
                        selected_finite_w_count++;
                    }
                    (void)wstar_proven;
                }
            }
        }
        progress_report("proof DP by ply", (long long)(max_ply_seen - ply + 1), (long long)(max_ply_seen + 1), 1);
    }
    if (src_root >= 0 && src_root < src_count && calc[src_root] == CALC_BWIN) root_verified = 1;
    printf("proof DP finished: root_verified=%s root_calc_depth=%d root_opt_score=%d\n", root_verified ? "yes" : "no", (src_root >= 0 && src_root < src_count) ? calc_depth[src_root] : -1, (src_root >= 0 && src_root < src_count) ? opt_score[src_root] : -1);
    fflush(stdout);
}

static void audit_selection_one(int idx)
{
    VirtualChild vc[MAX_CANDIDATES];
    VirtualChild best_v;
    int has_best = 0;
    int vn, k;
    if (idx < 0 || idx >= src_count) return;
    if (!is_l_node(&src_nodes[idx])) return;
    if (calc[idx] != CALC_BWIN) return;
    vn = generate_virtual_children(idx, vc);
    best_v.child = -1;
    best_v.move_pos = -1;
    best_v.child_actual_to_source = 0;
    for (k = 0; k < vn; k++) {
        int c = vc[k].child;
        if (c < 0 || c >= src_count) continue;
        if (!is_w_node(&src_nodes[c])) continue;
        if (calc[c] != CALC_BWIN) continue;
        if (!has_best || compare_candidate_child_virtual(&best_v, &vc[k])) {
            best_v = vc[k];
            has_best = 1;
        }
    }
    if (!has_best || best_v.move_pos != chosen_edge[idx]) selection_audit_errors++;
}

static void audit_all_selections(void)
{
    int i;
    int total = 0;
    int done = 0;
    selection_audit_errors = 0;
    for (i = 0; i < src_count; i++) {
        if (is_l_node(&src_nodes[i]) && calc[i] == CALC_BWIN) total++;
    }
    for (i = 0; i < src_count; i++) {
        if (is_l_node(&src_nodes[i]) && calc[i] == CALC_BWIN) {
            audit_selection_one(i);
            done++;
            progress_report("selection audit", done, total, 0);
        }
    }
    progress_report("selection audit", done, total, 1);
}

static void build_path_string_from_proof(int idx, char *out, int out_size)
{
    int rev[BOARD_CELLS];
    int n = 0;
    int cur = idx;
    int used = 0;
    int i;
    out[0] = '\0';
    while (cur >= 0 && cur < proof_count && n < BOARD_CELLS) {
        rev[n++] = proof_nodes[cur].move_pos;
        cur = proof_nodes[cur].parent;
    }
    for (i = n - 1; i >= 0; i--) {
        char mv[16];
        if (rev[i] < 0) continue;
        if (used > 0) append_text(out, out_size, &used, " ");
        pos_to_coord(rev[i], mv);
        append_text(out, out_size, &used, mv);
    }
}


static void canonical_key_from_masks(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, char *out, int out_size)
{
    int tr;
    char key[KEY_BUF_SIZE];
    uint64_t tb[MASK_WORDS];
    uint64_t tw[MASK_WORDS];
    out[0] = '\0';
    for (tr = 0; tr < 8; tr++) {
        transform_mask(black, tb, tr);
        transform_mask(white, tw, tr);
        build_key_from_masks(tb, tw, side, key, sizeof(key));
        if (out[0] == '\0' || strcmp(key, out) < 0) {
            snprintf(out, (size_t)out_size, "%s", key);
        }
    }
}

static void canonical_key_for_child_actual(int child_src, int source_to_actual, char *out, int out_size)
{
    uint64_t ab[MASK_WORDS];
    uint64_t aw[MASK_WORDS];
    if (child_src < 0 || child_src >= src_count) {
        if (out_size > 0) out[0] = '\0';
        return;
    }
    transform_mask(src_nodes[child_src].black, ab, source_to_actual);
    transform_mask(src_nodes[child_src].white, aw, source_to_actual);
    canonical_key_from_masks(ab, aw, src_nodes[child_src].side, out, out_size);
}

static int build_proof_rec(int src_idx, int parent, int move_pos_actual, int source_to_actual, unsigned char *stack)
{
    int proof_idx;
    if (src_idx < 0 || src_idx >= src_count) return -1;
    if (calc[src_idx] != CALC_BWIN) return -1;
    if (stack[src_idx]) {
        log_error("cycle", src_idx, "", "cycle detected while extracting proof");
        return -1;
    }
    stack[src_idx] = 1;
    proof_idx = add_proof_node_from_src_mapped(src_idx, parent, move_pos_actual, source_to_actual);
    if (parent < 0) proof_root = proof_idx;

    if (src_nodes[src_idx].side == SIDE_WHITE) {
        VirtualChild vc[MAX_CANDIDATES];
        int vn, k;
        int included = 0;
        if (!is_w_node(&src_nodes[src_idx])) {
            char path[2048];
            build_path_string_from_proof(proof_idx, path, sizeof(path));
            log_error("non_w_node_in_proof", src_idx, path, "side=w proof node is not a value-derived W node");
            stack[src_idx] = 0;
            return proof_idx;
        }
        vn = generate_virtual_children(src_idx, vc);
        {
            uint64_t included_hash[MAX_CANDIDATES];
            int included_key_count = 0;
            for (k = 0; k < vn; k++) {
            int c = vc[k].child;
            int child_proof;
            int child_map;
            int actual_move;
            int m;
            int duplicate_by_symmetry = 0;
            char canon_key[KEY_BUF_SIZE];
            uint64_t canon_hash;
            if (c < 0 || c >= src_count) continue;
            if (!is_l_node(&src_nodes[c])) continue;
            child_map = compose_transform_id(source_to_actual, inverse_transform_id(vc[k].child_actual_to_source));
            canonical_key_for_child_actual(c, child_map, canon_key, sizeof(canon_key));
            canon_hash = hash_string_fnv1a(canon_key);
            for (m = 0; m < included_key_count; m++) {
                if (included_hash[m] == canon_hash) { duplicate_by_symmetry = 1; break; }
            }
            if (duplicate_by_symmetry) {
                symmetry_compressed_l_children++;
                continue;
            }
            if (calc[c] != CALC_BWIN) {
                if (!has_direct_w_child[c]) continue;
                {
                    char path[2048];
                    build_path_string_from_proof(proof_idx, path, sizeof(path));
                    log_error("required_l_not_proven", c, path, "W node has an L child with W continuations, but it is not proven");
                }
                continue;
            }
            actual_move = transform_pos_id(source_to_actual, vc[k].move_pos);
            included_hash[included_key_count++] = canon_hash;
            child_proof = build_proof_rec(c, proof_idx, actual_move, child_map, stack);
            if (child_proof >= 0) {
                add_proof_edge(proof_idx, child_proof, actual_move);
                included++;
            }
            }
        }
        if (included > 0) white_cover_nodes++;
    } else {
        VirtualChild vc[MAX_CANDIDATES];
        VirtualChild best_v;
        int has_best = 0;
        int vn, k;
        int actual_move;
        int child_map;
        int child_proof;
        if (!is_l_node(&src_nodes[src_idx])) {
            char path[2048];
            build_path_string_from_proof(proof_idx, path, sizeof(path));
            log_error("non_l_node_in_proof", src_idx, path, "side=b proof node is not a value-derived L node");
            stack[src_idx] = 0;
            return proof_idx;
        }
        vn = generate_virtual_children(src_idx, vc);
        best_v.child = -1;
        best_v.move_pos = -1;
        best_v.child_actual_to_source = 0;
        for (k = 0; k < vn; k++) {
            int c = vc[k].child;
            if (c < 0 || c >= src_count) continue;
            if (!is_w_node(&src_nodes[c])) continue;
            if (calc[c] != CALC_BWIN) continue;
            if (vc[k].move_pos != chosen_edge[src_idx]) continue;
            if (!has_best || compare_candidate_child_virtual(&best_v, &vc[k])) {
                best_v = vc[k];
                has_best = 1;
            }
        }
        if (!has_best) {
            char path[2048];
            build_path_string_from_proof(proof_idx, path, sizeof(path));
            log_error("l_no_chosen_w", src_idx, path, "L node has no selected proven W child");
            stack[src_idx] = 0;
            return proof_idx;
        }
        actual_move = transform_pos_id(source_to_actual, best_v.move_pos);
        proof_nodes[proof_idx].chosen_pos = actual_move;
        child_map = compose_transform_id(source_to_actual, inverse_transform_id(best_v.child_actual_to_source));
        child_proof = build_proof_rec(best_v.child, proof_idx, actual_move, child_map, stack);
        if (child_proof >= 0) {
            add_proof_edge(proof_idx, child_proof, actual_move);
            black_choice_nodes++;
        }
    }
    stack[src_idx] = 0;
    return proof_idx;
}

static void extract_proof_tree_from_original(void)
{
    unsigned char *stack;
    if (!root_verified) return;
    stack = (unsigned char *)xmalloc((size_t)src_count * sizeof(unsigned char));
    memset(stack, 0, (size_t)src_count * sizeof(unsigned char));
    build_proof_rec(src_root, -1, src_nodes[src_root].move_pos, 0, stack);
    free(stack);
}

static void recompute_proof_tree_from_w_leaves(void)
{
    int i;
    int ply;
    int max_p = 0;
    final_w_leaf_count = 0;
    final_bad_leaf_count = 0;
    proof_recalc_fail_count = 0;
    for (i = 0; i < proof_count; i++) {
        proof_nodes[i].calc = CALC_FAIL;
        proof_nodes[i].calc_depth = -1;
        if ((int)proof_nodes[i].ply > max_p) max_p = (int)proof_nodes[i].ply;
    }
    for (ply = max_p; ply >= 0; ply--) {
        for (i = 0; i < proof_count; i++) {
            TreeNode *n = &proof_nodes[i];
            int e;
            if ((int)n->ply != ply) continue;
            if (n->edge_count == 0) {
                if (is_w_node(n)) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = 0;
                    final_w_leaf_count++;
                } else {
                    char path[2048];
                    build_path_string_from_proof(i, path, sizeof(path));
                    log_error("bad_final_leaf", n->pos_idx, path, "final proof leaf is not a black-move W node in the source tree");
                    final_bad_leaf_count++;
                }
                continue;
            }
            if (n->side == SIDE_WHITE) {
                int ok = 1;
                int worst = 0;
                int cnt = 0;
                for (e = n->first_edge; e >= 0; e = proof_edges[e].next) {
                    int c = proof_edges[e].child;
                    cnt++;
                    if (proof_nodes[c].calc != CALC_BWIN) {
                        ok = 0;
                        break;
                    }
                    if (proof_nodes[c].calc_depth + 1 > worst) worst = proof_nodes[c].calc_depth + 1;
                }
                if (ok && cnt > 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = worst;
                }
            } else {
                int best = INT_MAX;
                int best_pos = -1;
                for (e = n->first_edge; e >= 0; e = proof_edges[e].next) {
                    int c = proof_edges[e].child;
                    int d;
                    if (proof_nodes[c].calc != CALC_BWIN) continue;
                    d = proof_nodes[c].calc_depth + 1;
                    if (best_pos < 0 || d < best) {
                        best = d;
                        best_pos = proof_edges[e].move_pos;
                    }
                }
                if (best_pos >= 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = best;
                    n->chosen_pos = best_pos;
                }
            }
        }
    }
    for (i = 0; i < proof_count; i++) if (proof_nodes[i].calc != CALC_BWIN) proof_recalc_fail_count++;
}

static void write_nodes_csv(const char *path)
{
    FILE *fp;
    int i;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open nodes csv");
    fprintf(fp, "proof_id,parent,ply,side,path,move,source_tree_id,source_label,source_value,value_display,mate_steps,total_ply_score,source_depth,source_bound,calc_label,calc_depth,opt_score,chosen_move,child_count,edge_count,is_leaf,required_l_children,ignored_l_leaf_children,candidate_w_children,candidate_w_proven,actual_key,source_key\r\n");
    for (i = 0; i < proof_count; i++) {
        TreeNode *t = &proof_nodes[i];
        int src = t->pos_idx;
        char path_buf[2048];
        char mv[16] = "";
        char chosen[16] = "";
        char key[KEY_BUF_SIZE];
        char source_key[KEY_BUF_SIZE];
        char disp[32];
        int ms = mate_step_score(t);
        build_path_string_from_proof(i, path_buf, sizeof(path_buf));
        if (t->move_pos >= 0) pos_to_coord(t->move_pos, mv);
        if (t->chosen_pos >= 0) pos_to_coord(t->chosen_pos, chosen);
        build_key_from_masks(t->black, t->white, t->side, key, sizeof(key));
        if (src >= 0 && src < src_count) build_key_from_masks(src_nodes[src].black, src_nodes[src].white, src_nodes[src].side, source_key, sizeof(source_key));
        else strcpy(source_key, "");
        mate_display_string(t, disp, sizeof(disp));
        fprintf(fp, "%d,%d,%u,%c,%s,%s,%d,%s,%d,%s,%d,%d,%d,%s,%s,%d,%d,%s,%d,%d,%s,%d,%d,%d,%d,%s,%s\r\n",
            i,
            t->parent,
            (unsigned)t->ply,
            t->side == SIDE_BLACK ? 'b' : 'w',
            path_buf,
            mv,
            src,
            label_name(t->label),
            t->orig_value,
            disp,
            ms >= INF_MATE_STEPS ? -1 : ms,
            mate_total_score(t) >= INF_MATE_STEPS ? -1 : mate_total_score(t),
            t->orig_depth,
            bound_name(t->bound),
            calc_name(t->calc),
            t->calc_depth,
            src >= 0 && src < src_count ? opt_score[src] : -1,
            chosen,
            t->child_count,
            t->edge_count,
            t->edge_count == 0 ? "yes" : "no",
            src >= 0 && src < src_count ? required_l_count[src] : 0,
            src >= 0 && src < src_count ? ignored_l_leaf_count[src] : 0,
            src >= 0 && src < src_count ? candidate_w_count[src] : 0,
            src >= 0 && src < src_count ? candidate_w_proven_count[src] : 0,
            key,
            source_key);
    }
    fclose(fp);
}

static void write_summary(const char *path)
{
    FILE *fp;
    int i;
    finite_w_total_pruned = 0;
    wstar_pruned = 0;
    for (i = 0; i < src_count; i++) {
        TreeNode *n = &src_nodes[i];
        if (n->side == SIDE_WHITE && n->orig_value == -MATE_LIMIT) wstar_pruned++;
        else if (n->side == SIDE_WHITE && n->orig_value < -MATE_LIMIT && w_total_ply_score(n) > max_total_ply) finite_w_total_pruned++;
    }
    fp = fopen(path, "wb");
    if (!fp) die("cannot open summary");
    fprintf(fp, "Gomoku33StepsWin finite-value symmetric-compressed proof summary\r\n");
    fprintf(fp, "source_tree_nodes=%d\r\n", src_count);
    fprintf(fp, "source_tree_edges=%d\r\n", src_edge_count);
    fprintf(fp, "source_tree_root=%d\r\n", src_root);
    fprintf(fp, "source_tree_max_ply=%d\r\n", src_max_ply);
    fprintf(fp, "max_total_ply=%d\r\n", max_total_ply);
    fprintf(fp, "root_verified=%s\r\n", root_verified ? "yes" : "no");
    fprintf(fp, "root_calc_depth=%d\r\n", src_root >= 0 && src_root < src_count ? calc_depth[src_root] : -1);
    fprintf(fp, "root_opt_mate_score=%d\r\n", src_root >= 0 && src_root < src_count ? opt_score[src_root] : -1);
    fprintf(fp, "proof_tree_nodes=%d\r\n", proof_count);
    fprintf(fp, "proof_tree_edges=%d\r\n", proof_edge_count);
    fprintf(fp, "proof_tree_max_ply=%d\r\n", proof_max_ply);
    fprintf(fp, "final_w_leaf_count=%d\r\n", final_w_leaf_count);
    fprintf(fp, "final_bad_leaf_count=%d\r\n", final_bad_leaf_count);
    fprintf(fp, "proof_recalc_fail_count=%d\r\n", proof_recalc_fail_count);
    fprintf(fp, "black_choice_nodes=%d\r\n", black_choice_nodes);
    fprintf(fp, "white_cover_nodes=%d\r\n", white_cover_nodes);
    fprintf(fp, "ignored_l_leaf_total=%d\r\n", l_leaf_ignored_total);
    fprintf(fp, "failed_required_l_total=%d\r\n", failed_required_l_total);
    fprintf(fp, "selected_finite_w_count=%d\r\n", selected_finite_w_count);
    fprintf(fp, "finite_w_total_pruned=%d\r\n", finite_w_total_pruned);
    fprintf(fp, "wstar_pruned=%d\r\n", wstar_pruned);
    fprintf(fp, "selected_wstar_count=%d\r\n", selected_wstar_count);
    fprintf(fp, "wstar_selection_violation_count=%d\r\n", wstar_selection_violation_count);
    fprintf(fp, "symmetry_compressed_l_children=%d\r\n", symmetry_compressed_l_children);
    fprintf(fp, "selection_audit_errors=%d\r\n", selection_audit_errors);
    fprintf(fp, "errors=%d\r\n", build_error_count);
    fprintf(fp, "result=%s\r\n", (root_verified && final_bad_leaf_count == 0 && proof_recalc_fail_count == 0 && selection_audit_errors == 0 && selected_wstar_count == 0 && wstar_selection_violation_count == 0 && build_error_count == 0) ? "ok" : "failed");
    fclose(fp);
}

static void usage(void)
{
    printf("usage:\n");
    printf("  build_wproof.exe tree.g33 tree_proof_wleaf.g33 nodes_proof_wleaf.csv summary_proof_wleaf.txt [options]\n");
    printf("options:\n");
    printf("  --max-ply N       maximum total ply; finite W requires (ply-1)+displayed_steps <= N, default 33\n");
    printf("  --errors FILE     write error CSV only if validation errors occur\n");
    printf("  --progress-sec N  print progress every N seconds, default 5; 0 disables\n");
}

int main(int argc, char **argv)
{
    const char *source_tree;
    const char *proof_tree;
    const char *nodes_csv;
    const char *summary_txt;
    int i;
    if (argc < 5) {
        usage();
        return 1;
    }
    source_tree = argv[1];
    proof_tree = argv[2];
    nodes_csv = argv[3];
    summary_txt = argv[4];
    for (i = 5; i < argc; i++) {
        if (strcmp(argv[i], "--max-ply") == 0 && i + 1 < argc) {
            max_total_ply = atoi(argv[++i]);
            if (max_total_ply < 1) max_total_ply = 1;
            if (max_total_ply > BOARD_CELLS) max_total_ply = BOARD_CELLS;
        } else if (strcmp(argv[i], "--errors") == 0 && i + 1 < argc) {
            error_output_path = argv[++i];
        } else if (strcmp(argv[i], "--progress-sec") == 0 && i + 1 < argc) {
            progress_interval_sec = atoi(argv[++i]);
            if (progress_interval_sec < 0) progress_interval_sec = 0;
        }
    }

    setvbuf(stdout, NULL, _IONBF, 0);
    progress_start_time = time(NULL);
    progress_last_time = progress_start_time;
    printf("loading tree: %s\n", source_tree);
    read_tree_binary(source_tree);
    printf("loaded tree: nodes=%d edges=%d root=%d max_ply=%d\n", src_count, src_edge_count, src_root, src_max_ply);
    compute_proof_from_source();
    printf("auditing selections...\n");
    audit_all_selections();
    printf("extracting symmetry-compressed proof tree...\n");
    extract_proof_tree_from_original();
    printf("recomputing proof tree from W leaves...\n");
    recompute_proof_tree_from_w_leaves();
    printf("writing outputs... proof_nodes=%d proof_edges=%d\n", proof_count, proof_edge_count);
    write_tree_binary(proof_tree);
    write_nodes_csv(nodes_csv);
    write_summary(summary_txt);
    write_errors_csv_if_needed();
    printf("done: proof_nodes=%d proof_edges=%d errors=%d result=%s\n", proof_count, proof_edge_count, build_error_count, (root_verified && final_bad_leaf_count == 0 && proof_recalc_fail_count == 0 && selection_audit_errors == 0 && selected_wstar_count == 0 && wstar_selection_violation_count == 0 && build_error_count == 0) ? "ok" : "failed");

    if (!(root_verified && final_bad_leaf_count == 0 && proof_recalc_fail_count == 0 && selection_audit_errors == 0 && selected_wstar_count == 0 && wstar_selection_violation_count == 0 && build_error_count == 0)) return 2;
    return 0;
}
