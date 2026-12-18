#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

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

static int max_total_ply = 35;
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

static int is_w_node(const TreeNode *n)
{
    return n && n->side == SIDE_WHITE && n->label == LABEL_W && (int)n->ply <= max_total_ply;
}

static int is_l_node(const TreeNode *n)
{
    return n && n->side == SIDE_BLACK && n->label == LABEL_L && (int)n->ply <= max_total_ply;
}

static int proof_depth_score(const TreeNode *n)
{
    if (!n) return INT_MAX / 4;
    if (n->orig_depth > 0) return n->orig_depth;
    return INT_MAX / 4;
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

static int compare_candidate_child(int current_edge, int candidate_edge)
{
    TreeNode *cur;
    TreeNode *cand;
    int cur_score;
    int cand_score;
    int cur_direct_depth;
    int cand_direct_depth;
    int cur_calc;
    int cand_calc;
    int cur_move;
    int cand_move;
    if (current_edge < 0) return 1;
    cur = &src_nodes[src_edges[current_edge].child];
    cand = &src_nodes[src_edges[candidate_edge].child];

    /* Candidate children of an L node must be direct W nodes.  The score of a
       W child is the worst original W-depth contained in that whole proof
       subtree, including the child itself.  Smaller is better. */
    cur_score = opt_score[src_edges[current_edge].child] >= 0 ? opt_score[src_edges[current_edge].child] : INT_MAX / 4;
    cand_score = opt_score[src_edges[candidate_edge].child] >= 0 ? opt_score[src_edges[candidate_edge].child] : INT_MAX / 4;
    if (cand_score != cur_score) return cand_score < cur_score;

    /* If the subtree score ties, prefer the direct W node with the shorter
       original proof depth. */
    cur_direct_depth = proof_depth_score(cur);
    cand_direct_depth = proof_depth_score(cand);
    if (cand_direct_depth != cur_direct_depth) return cand_direct_depth < cur_direct_depth;

    cur_calc = calc_depth[src_edges[current_edge].child] >= 0 ? calc_depth[src_edges[current_edge].child] : INT_MAX / 4;
    cand_calc = calc_depth[src_edges[candidate_edge].child] >= 0 ? calc_depth[src_edges[candidate_edge].child] : INT_MAX / 4;
    if (cand_calc != cur_calc) return cand_calc < cur_calc;

    cur_move = src_edges[current_edge].move_pos;
    cand_move = src_edges[candidate_edge].move_pos;
    return cand_move < cur_move;
}

static int l_node_has_direct_w_child(int idx)
{
    int e;
    if (idx < 0 || idx >= src_count) return 0;
    for (e = src_nodes[idx].first_edge; e >= 0; e = src_edges[e].next) {
        int c = src_edges[e].child;
        if (c < 0 || c >= src_count) continue;
        if (is_w_node(&src_nodes[c])) return 1;
    }
    return 0;
}

static void compute_direct_w_child_flags(void)
{
    int i;
    has_direct_w_child = (unsigned char *)xmalloc((size_t)src_count * sizeof(unsigned char));
    for (i = 0; i < src_count; i++) has_direct_w_child[i] = 0;
    for (i = 0; i < src_count; i++) {
        if (is_l_node(&src_nodes[i]) && l_node_has_direct_w_child(i)) has_direct_w_child[i] = 1;
    }
}

static void compute_proof_from_source(void)
{
    int ply;
    int i;
    int max_ply_seen = 0;
    calc = (unsigned char *)xmalloc((size_t)src_count * sizeof(unsigned char));
    calc_depth = (int *)xmalloc((size_t)src_count * sizeof(int));
    opt_score = (int *)xmalloc((size_t)src_count * sizeof(int));
    chosen_edge = (int *)xmalloc((size_t)src_count * sizeof(int));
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
    compute_direct_w_child_flags();

    for (ply = max_ply_seen; ply >= 0; ply--) {
        for (i = 0; i < src_count; i++) {
            TreeNode *n = &src_nodes[i];
            int e;
            if ((int)n->ply != ply) continue;
            if ((int)n->ply > max_total_ply) continue;

            if (n->side == SIDE_WHITE) {
                int ok = 1;
                int worst_depth = 0;
                int worst_score = proof_depth_score(n);
                int required = 0;
                int ignored = 0;

                /* Only black-move W nodes can be proven W.  A side=w node with
                   label (none)/(null)/L is meaningless for this proof and must
                   never become an internal proof node or a leaf. */
                if (!is_w_node(n)) continue;

                for (e = n->first_edge; e >= 0; e = src_edges[e].next) {
                    int c = src_edges[e].child;
                    if (c < 0 || c >= src_count) continue;
                    if ((int)src_nodes[c].ply > max_total_ply) continue;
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
                if (ok && required > 0) {
                    calc[i] = CALC_BWIN;
                    calc_depth[i] = worst_depth;
                    opt_score[i] = worst_score;
                } else if (ok && required == 0) {
                    calc[i] = CALC_BWIN;
                    calc_depth[i] = 0;
                    opt_score[i] = worst_score;
                }
            } else {
                int best = -1;
                int candidates = 0;
                int proven = 0;

                /* Only white-move L nodes are meaningful as black-to-move proof
                   choice nodes.  side=b nodes with label (none)/(null)/W are
                   ignored completely. */
                if (!is_l_node(n)) continue;

                for (e = n->first_edge; e >= 0; e = src_edges[e].next) {
                    int c = src_edges[e].child;
                    if (c < 0 || c >= src_count) continue;
                    if ((int)src_nodes[c].ply > max_total_ply) continue;
                    if (!is_w_node(&src_nodes[c])) continue;
                    candidates++;
                    if (calc[c] != CALC_BWIN || calc_depth[c] < 0) continue;
                    proven++;
                    if (compare_candidate_child(best, e)) best = e;
                }
                candidate_w_count[i] = candidates;
                candidate_w_proven_count[i] = proven;
                if (best >= 0) {
                    chosen_edge[i] = best;
                    calc[i] = CALC_BWIN;
                    calc_depth[i] = calc_depth[src_edges[best].child] + 1;
                    opt_score[i] = opt_score[src_edges[best].child];
                }
            }
        }
    }
    if (src_root >= 0 && src_root < src_count && calc[src_root] == CALC_BWIN) root_verified = 1;
}

static void audit_selection_one(int idx)
{
    int e;
    int best = -1;
    if (idx < 0 || idx >= src_count) return;
    if (!is_l_node(&src_nodes[idx])) return;
    if (calc[idx] != CALC_BWIN) return;
    for (e = src_nodes[idx].first_edge; e >= 0; e = src_edges[e].next) {
        int c = src_edges[e].child;
        if (c < 0 || c >= src_count) continue;
        if (!is_w_node(&src_nodes[c])) continue;
        if (calc[c] != CALC_BWIN) continue;
        if (compare_candidate_child(best, e)) best = e;
    }
    if (best != chosen_edge[idx]) selection_audit_errors++;
}

static void audit_all_selections(void)
{
    int i;
    selection_audit_errors = 0;
    for (i = 0; i < src_count; i++) audit_selection_one(i);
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

static int build_proof_rec(int src_idx, int parent, int move_pos, unsigned char *stack)
{
    int proof_idx;
    int e;
    if (src_idx < 0 || src_idx >= src_count) return -1;
    if (calc[src_idx] != CALC_BWIN) return -1;
    if (stack[src_idx]) {
        log_error("cycle", src_idx, "", "cycle detected while extracting proof");
        return -1;
    }
    stack[src_idx] = 1;
    proof_idx = add_proof_node_from_src(src_idx, parent, move_pos);
    if (parent < 0) proof_root = proof_idx;
    if (src_nodes[src_idx].side == SIDE_WHITE) {
        int included = 0;
        if (!is_w_node(&src_nodes[src_idx])) {
            char path[2048];
            build_path_string_from_proof(proof_idx, path, sizeof(path));
            log_error("non_w_node_in_proof", src_idx, path, "side=w proof node is not an original W node");
            stack[src_idx] = 0;
            return proof_idx;
        }
        for (e = src_nodes[src_idx].first_edge; e >= 0; e = src_edges[e].next) {
            int c = src_edges[e].child;
            int child_proof;
            if (c < 0 || c >= src_count) continue;
            if ((int)src_nodes[c].ply > max_total_ply) continue;
            if (!is_l_node(&src_nodes[c])) continue;
            if (calc[c] != CALC_BWIN) {
                if (!has_direct_w_child[c]) continue;
                {
                    char path[2048];
                    build_path_string_from_proof(proof_idx, path, sizeof(path));
                    log_error("required_l_not_proven", c, path, "W node has an L child with W continuations, but it is not proven");
                }
                continue;
            }
            child_proof = build_proof_rec(c, proof_idx, src_edges[e].move_pos, stack);
            if (child_proof >= 0) {
                add_proof_edge(proof_idx, child_proof, src_edges[e].move_pos);
                included++;
            }
        }
        if (included > 0) white_cover_nodes++;
    } else {
        int ce = chosen_edge[src_idx];
        int child_proof;
        if (!is_l_node(&src_nodes[src_idx])) {
            char path[2048];
            build_path_string_from_proof(proof_idx, path, sizeof(path));
            log_error("non_l_node_in_proof", src_idx, path, "side=b proof node is not an original L node");
            stack[src_idx] = 0;
            return proof_idx;
        }
        if (ce < 0) {
            char path[2048];
            build_path_string_from_proof(proof_idx, path, sizeof(path));
            log_error("l_no_chosen_w", src_idx, path, "L node has no selected proven W child");
            stack[src_idx] = 0;
            return proof_idx;
        }
        proof_nodes[proof_idx].chosen_pos = src_edges[ce].move_pos;
        child_proof = build_proof_rec(src_edges[ce].child, proof_idx, src_edges[ce].move_pos, stack);
        if (child_proof >= 0) {
            add_proof_edge(proof_idx, child_proof, src_edges[ce].move_pos);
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
    build_proof_rec(src_root, -1, src_nodes[src_root].move_pos, stack);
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
    fprintf(fp, "proof_id,parent,ply,side,path,move,source_tree_id,source_label,source_value,source_depth,source_bound,calc_label,calc_depth,opt_score,chosen_move,child_count,edge_count,is_leaf,required_l_children,ignored_l_leaf_children,candidate_w_children,candidate_w_proven,source_key\r\n");
    for (i = 0; i < proof_count; i++) {
        TreeNode *t = &proof_nodes[i];
        int src = t->pos_idx;
        char path_buf[2048];
        char mv[16] = "";
        char chosen[16] = "";
        char key[KEY_BUF_SIZE];
        build_path_string_from_proof(i, path_buf, sizeof(path_buf));
        if (t->move_pos >= 0) pos_to_coord(t->move_pos, mv);
        if (t->chosen_pos >= 0) pos_to_coord(t->chosen_pos, chosen);
        build_key_from_masks(t->black, t->white, t->side, key, sizeof(key));
        fprintf(fp, "%d,%d,%u,%c,%s,%s,%d,%s,%d,%d,%s,%s,%d,%d,%s,%d,%d,%s,%d,%d,%d,%d,%s\r\n",
            i,
            t->parent,
            (unsigned)t->ply,
            t->side == SIDE_BLACK ? 'b' : 'w',
            path_buf,
            mv,
            src,
            label_name(t->label),
            t->orig_value,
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
            key);
    }
    fclose(fp);
}

static void write_summary(const char *path)
{
    FILE *fp;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open summary");
    fprintf(fp, "Gomoku33StepsWin original-tree W-leaf proof rebuild summary\r\n");
    fprintf(fp, "source_tree_nodes=%d\r\n", src_count);
    fprintf(fp, "source_tree_edges=%d\r\n", src_edge_count);
    fprintf(fp, "source_tree_root=%d\r\n", src_root);
    fprintf(fp, "source_tree_max_ply=%d\r\n", src_max_ply);
    fprintf(fp, "max_total_ply=%d\r\n", max_total_ply);
    fprintf(fp, "root_verified=%s\r\n", root_verified ? "yes" : "no");
    fprintf(fp, "root_calc_depth=%d\r\n", src_root >= 0 && src_root < src_count ? calc_depth[src_root] : -1);
    fprintf(fp, "root_opt_score=%d\r\n", src_root >= 0 && src_root < src_count ? opt_score[src_root] : -1);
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
    fprintf(fp, "selection_audit_errors=%d\r\n", selection_audit_errors);
    fprintf(fp, "errors=%d\r\n", build_error_count);
    fprintf(fp, "result=%s\r\n", (root_verified && final_bad_leaf_count == 0 && proof_recalc_fail_count == 0 && selection_audit_errors == 0 && build_error_count == 0) ? "ok" : "failed");
    fclose(fp);
}

static void usage(void)
{
    printf("usage:\n");
    printf("  build_wproof.exe tree.g33 tree_proof_wleaf.g33 nodes_proof_wleaf.csv summary_proof_wleaf.txt [options]\n");
    printf("options:\n");
    printf("  --max-ply N       maximum ply to use from tree.g33, default 35\n");
    printf("  --errors FILE     write error CSV only if validation errors occur\n");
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
        }
    }

    read_tree_binary(source_tree);
    compute_proof_from_source();
    audit_all_selections();
    extract_proof_tree_from_original();
    recompute_proof_tree_from_w_leaves();
    write_tree_binary(proof_tree);
    write_nodes_csv(nodes_csv);
    write_summary(summary_txt);
    write_errors_csv_if_needed();

    if (!(root_verified && final_bad_leaf_count == 0 && proof_recalc_fail_count == 0 && selection_audit_errors == 0 && build_error_count == 0)) return 2;
    return 0;
}
