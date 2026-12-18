#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

#define BOARD_SIZE 15
#define BOARD_CELLS 225
#define MASK_WORDS 4
#define SIDE_BLACK 0
#define SIDE_WHITE 1
#define TERM_NONE 0
#define TERM_BLACK 1
#define TERM_WHITE 2
#define TERM_BOTH 3
#define LABEL_NONE 0
#define LABEL_NULL 1
#define LABEL_W 2
#define LABEL_L 3
#define LABEL_OTHER 4
#define CALC_UNKNOWN 0
#define CALC_BWIN 1
#define CALC_FAIL 2
#define TREE_FILE_VERSION 6
#define TREE_MAGIC "G33TREE6"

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

typedef struct TreeData {
    TreeNode *nodes;
    TreeEdge *edges;
    int node_count;
    int node_cap;
    int edge_count;
    int edge_cap;
    int root;
    int max_ply;
    int defense_radius;
    int default_ratio_percent;
    int strict_far;
    int hash_size;
    int *hash_table;
    int *first_by_ply;
} TreeData;

static unsigned char *verified = NULL;
static unsigned char *verified_label = NULL;
static int *verified_depth = NULL;
static int *verified_chosen = NULL;
static int original_nodes = 0;
static int original_edges = 0;
static int input_nodes = 0;
static int input_edges = 0;
static int removed_l_leaves = 0;
static int leaf_count = 0;
static int leaf_w_count = 0;
static int leaf_error_count = 0;
static int branch_error_count = 0;
static int root_verified = 0;
static int root_depth = -1;
static int verify_errors = 0;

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

static int next_power_two(int x)
{
    int p = 1;
    while (p < x && p < 0x40000000) p <<= 1;
    return p;
}

static int masks_equal(const uint64_t a[MASK_WORDS], const uint64_t b[MASK_WORDS])
{
    int i;
    for (i = 0; i < MASK_WORDS; i++) if (a[i] != b[i]) return 0;
    return 1;
}

static uint64_t mix64(uint64_t h, uint64_t v)
{
    h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;
    return h;
}

static uint64_t hash_masks(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side)
{
    int i;
    uint64_t h = 1469598103934665603ULL;
    for (i = 0; i < MASK_WORDS; i++) h = mix64(h, black[i]);
    for (i = 0; i < MASK_WORDS; i++) h = mix64(h, white[i]);
    h = mix64(h, (uint64_t)side + 17ULL);
    return h;
}

static int bit_test(const uint64_t mask[MASK_WORDS], int pos)
{
    return (int)((mask[pos >> 6] >> (pos & 63)) & 1ULL);
}

static void pos_to_coord(int pos, char *out)
{
    int x;
    int y;
    if (pos < 0 || pos >= BOARD_CELLS) {
        out[0] = '\0';
        return;
    }
    x = pos % BOARD_SIZE;
    y = pos / BOARD_SIZE + 1;
    sprintf(out, "%c%d", 'a' + x, y);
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

static const char *terminal_name(int terminal)
{
    switch (terminal) {
    case TERM_BLACK: return "black_five";
    case TERM_WHITE: return "white_five";
    case TERM_BOTH: return "both_five";
    default: return "none";
    }
}

static const char *verified_label_name(int idx)
{
    if (!verified[idx]) return "fail";
    if (verified_label[idx] == LABEL_W) return "w";
    if (verified_label[idx] == LABEL_L) return "l";
    return "other";
}

static void append_text(char *out, int out_size, int *used, const char *s)
{
    int n;
    if (*used >= out_size) die("buffer overflow");
    n = snprintf(out + *used, (size_t)(out_size - *used), "%s", s);
    if (n < 0 || n >= out_size - *used) die("buffer overflow");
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
    int x;
    int y;
    for (x = 0; x < BOARD_SIZE; x++) {
        for (y = 0; y < BOARD_SIZE; y++) {
            int pos = y * BOARD_SIZE + x;
            if (bit_test(mask, pos)) append_coord(out, out_size, used, pos);
        }
    }
}

static void build_key(const TreeNode *n, char *out, int out_size)
{
    int used = 0;
    append_text(out, out_size, &used, "f-15-15-");
    append_coord_list(out, out_size, &used, n->black);
    append_text(out, out_size, &used, "-");
    append_coord_list(out, out_size, &used, n->white);
    append_text(out, out_size, &used, n->side == SIDE_BLACK ? "-b" : "-w");
}

static void build_path(const TreeData *t, int idx, char *out, int out_size)
{
    int rev[BOARD_CELLS];
    int n = 0;
    int i;
    int cur = idx;
    int used = 0;
    out[0] = '\0';
    while (cur >= 0 && cur < t->node_count && n < BOARD_CELLS) {
        rev[n++] = t->nodes[cur].move_pos;
        cur = t->nodes[cur].parent;
    }
    for (i = n - 1; i >= 0; i--) {
        if (rev[i] < 0) continue;
        if (used > 0) append_text(out, out_size, &used, " ");
        append_coord(out, out_size, &used, rev[i]);
    }
}

static void init_tree(TreeData *t)
{
    memset(t, 0, sizeof(*t));
    t->root = -1;
}

static void read_tree_binary(const char *path, TreeData *t)
{
    FILE *fp;
    TreeFileHeader h;
    init_tree(t);
    fp = fopen(path, "rb");
    if (!fp) die("cannot open tree file");
    if (fread(&h, sizeof(h), 1, fp) != 1) die("cannot read tree header");
    if (memcmp(h.magic, TREE_MAGIC, 8) != 0) die("bad tree file magic");
    if (h.version != TREE_FILE_VERSION) die("unsupported tree file version");
    if (h.board_size != BOARD_SIZE || h.mask_words != MASK_WORDS) die("tree file board size mismatch");
    t->node_count = h.tree_count;
    t->edge_count = h.edge_count;
    t->node_cap = h.tree_count;
    t->edge_cap = h.edge_count;
    t->root = h.tree_root;
    t->max_ply = h.max_ply;
    t->defense_radius = h.defense_radius;
    t->default_ratio_percent = h.default_ratio_percent;
    t->strict_far = h.strict_far;
    if (t->node_count > 0) {
        t->nodes = (TreeNode *)xmalloc((size_t)t->node_count * sizeof(TreeNode));
        if (fread(t->nodes, sizeof(TreeNode), (size_t)t->node_count, fp) != (size_t)t->node_count) die("cannot read tree nodes");
    }
    if (t->edge_count > 0) {
        t->edges = (TreeEdge *)xmalloc((size_t)t->edge_count * sizeof(TreeEdge));
        if (fread(t->edges, sizeof(TreeEdge), (size_t)t->edge_count, fp) != (size_t)t->edge_count) die("cannot read tree edges");
    }
    fclose(fp);
}

static void ensure_node_cap(TreeData *t)
{
    if (t->node_count < t->node_cap) return;
    t->node_cap = t->node_cap ? t->node_cap * 2 : 1024;
    t->nodes = (TreeNode *)xrealloc(t->nodes, (size_t)t->node_cap * sizeof(TreeNode));
}

static void ensure_edge_cap(TreeData *t)
{
    if (t->edge_count < t->edge_cap) return;
    t->edge_cap = t->edge_cap ? t->edge_cap * 2 : 1024;
    t->edges = (TreeEdge *)xrealloc(t->edges, (size_t)t->edge_cap * sizeof(TreeEdge));
}

static void link_child(TreeData *t, int parent, int child)
{
    TreeNode *p;
    TreeNode *c;
    if (parent < 0 || parent >= t->node_count || child < 0 || child >= t->node_count) return;
    c = &t->nodes[child];
    if (c->parent >= 0) return;
    p = &t->nodes[parent];
    c->parent = parent;
    c->left = p->last_child;
    c->right = -1;
    if (p->last_child >= 0) t->nodes[p->last_child].right = child;
    else p->first_child = child;
    p->last_child = child;
    p->child_count++;
}

static int add_edge(TreeData *t, int parent, int child, int move_pos)
{
    TreeEdge *e;
    int idx;
    int is_transpose;
    ensure_edge_cap(t);
    idx = t->edge_count++;
    e = &t->edges[idx];
    memset(e, 0, sizeof(*e));
    e->parent = parent;
    e->child = child;
    e->move_pos = move_pos;
    e->next = -1;
    e->left = t->nodes[parent].last_edge;
    e->right = -1;
    is_transpose = t->nodes[child].parent >= 0;
    e->is_transpose = is_transpose ? 1 : 0;
    if (t->nodes[parent].last_edge >= 0) {
        t->edges[t->nodes[parent].last_edge].right = idx;
        t->edges[t->nodes[parent].last_edge].next = idx;
    } else {
        t->nodes[parent].first_edge = idx;
    }
    t->nodes[parent].last_edge = idx;
    t->nodes[parent].edge_count++;
    if (!is_transpose) link_child(t, parent, child);
    return idx;
}

static void build_tree_hash(TreeData *t)
{
    int i;
    if (t->hash_table) free(t->hash_table);
    t->hash_size = next_power_two(t->node_count * 2 + 1);
    t->hash_table = (int *)xmalloc((size_t)t->hash_size * sizeof(int));
    for (i = 0; i < t->hash_size; i++) t->hash_table[i] = -1;
    for (i = 0; i < t->node_count; i++) {
        TreeNode *n = &t->nodes[i];
        uint64_t h = hash_masks(n->black, n->white, n->side);
        int bucket = (int)(h & (uint64_t)(t->hash_size - 1));
        n->hash_next = t->hash_table[bucket];
        t->hash_table[bucket] = i;
    }
}

static int find_tree_position(const TreeData *t, const TreeNode *needle)
{
    uint64_t h;
    int bucket;
    int idx;
    if (!t->hash_table || t->hash_size <= 0) return -1;
    h = hash_masks(needle->black, needle->white, needle->side);
    bucket = (int)(h & (uint64_t)(t->hash_size - 1));
    idx = t->hash_table[bucket];
    while (idx >= 0) {
        TreeNode *n = &t->nodes[idx];
        if (n->side == needle->side && masks_equal(n->black, needle->black) && masks_equal(n->white, needle->white)) return idx;
        idx = n->hash_next;
    }
    return -1;
}

static void build_ply_index(TreeData *t)
{
    int i;
    int max_ply = 0;
    if (t->first_by_ply) free(t->first_by_ply);
    for (i = 0; i < t->node_count; i++) {
        if ((int)t->nodes[i].ply > max_ply) max_ply = (int)t->nodes[i].ply;
    }
    t->max_ply = max_ply;
    t->first_by_ply = (int *)xmalloc((size_t)(max_ply + 1) * sizeof(int));
    for (i = 0; i <= max_ply; i++) t->first_by_ply[i] = -1;
    for (i = 0; i < t->node_count; i++) {
        int ply = (int)t->nodes[i].ply;
        t->nodes[i].next_ply = t->first_by_ply[ply];
        t->first_by_ply[ply] = i;
    }
}

static int is_l_leaf(const TreeData *t, int idx)
{
    return t->nodes[idx].edge_count == 0 && t->nodes[idx].label == LABEL_L;
}

static void remove_l_leaves(TreeData *t)
{
    TreeNode *old_nodes = t->nodes;
    TreeEdge *old_edges = t->edges;
    int old_count = t->node_count;
    int old_edge_count = t->edge_count;
    int old_root = t->root;
    int *map;
    int i;

    removed_l_leaves = 0;
    map = (int *)xmalloc((size_t)old_count * sizeof(int));
    for (i = 0; i < old_count; i++) map[i] = -1;

    init_tree(t);
    t->defense_radius = 3;
    t->default_ratio_percent = 60;

    for (i = 0; i < old_count; i++) {
        if (is_l_leaf(&(TreeData){old_nodes, old_edges, old_count, old_count, old_edge_count, old_edge_count, old_root, 0, 0, 0, 0, 0, NULL, NULL}, i)) {
            removed_l_leaves++;
            continue;
        }
        ensure_node_cap(t);
        map[i] = t->node_count;
        t->nodes[t->node_count] = old_nodes[i];
        t->nodes[t->node_count].parent = -1;
        t->nodes[t->node_count].first_child = -1;
        t->nodes[t->node_count].last_child = -1;
        t->nodes[t->node_count].left = -1;
        t->nodes[t->node_count].right = -1;
        t->nodes[t->node_count].first_edge = -1;
        t->nodes[t->node_count].last_edge = -1;
        t->nodes[t->node_count].next_ply = -1;
        t->nodes[t->node_count].hash_next = -1;
        t->nodes[t->node_count].child_count = 0;
        t->nodes[t->node_count].edge_count = 0;
        t->node_count++;
    }

    if (old_root >= 0 && old_root < old_count) t->root = map[old_root];
    for (i = 0; i < old_edge_count; i++) {
        int p = map[old_edges[i].parent];
        int c = map[old_edges[i].child];
        if (p < 0 || c < 0) continue;
        add_edge(t, p, c, old_edges[i].move_pos);
    }
    build_tree_hash(t);
    build_ply_index(t);
    free(map);
    free(old_nodes);
    free(old_edges);
}

static int validate_edges(const TreeData *t, FILE *err_fp)
{
    int i;
    int bad = 0;
    for (i = 0; i < t->edge_count; i++) {
        TreeEdge *e = &t->edges[i];
        if (e->parent < 0 || e->parent >= t->node_count || e->child < 0 || e->child >= t->node_count) {
            fprintf(err_fp, "bad_edge_index,%d,parent=%d child=%d\r\n", i, e->parent, e->child);
            bad++;
        } else if ((int)t->nodes[e->child].ply != (int)t->nodes[e->parent].ply + 1) {
            fprintf(err_fp, "bad_edge_ply,%d,parent=%d child=%d\r\n", i, e->parent, e->child);
            bad++;
        }
    }
    return bad;
}

static int verify_w_leaf(const TreeData *orig, const TreeData *proof, int idx, FILE *err_fp)
{
    TreeNode *n = &proof->nodes[idx];
    int orig_idx;
    char key[4096];
    leaf_count++;
    build_key(n, key, sizeof(key));
    if (n->side != SIDE_WHITE) {
        fprintf(err_fp, "leaf_not_after_black,%d,%s,side=%c\r\n", idx, key, n->side == SIDE_BLACK ? 'b' : 'w');
        leaf_error_count++;
        verify_errors++;
        return 0;
    }
    orig_idx = find_tree_position(orig, n);
    if (orig_idx < 0) {
        fprintf(err_fp, "leaf_missing_in_original,%d,%s,\r\n", idx, key);
        leaf_error_count++;
        verify_errors++;
        return 0;
    }
    if (orig->nodes[orig_idx].label != LABEL_W) {
        fprintf(err_fp, "leaf_original_not_w,%d,%s,orig_label=%s\r\n", idx, key, label_name(orig->nodes[orig_idx].label));
        leaf_error_count++;
        verify_errors++;
        return 0;
    }
    leaf_w_count++;
    verified[idx] = 1;
    verified_label[idx] = LABEL_W;
    verified_depth[idx] = 0;
    return 1;
}

static void recompute_from_w_leaves(const TreeData *orig, TreeData *proof, FILE *err_fp)
{
    int i;
    int ply;
    verified = (unsigned char *)xmalloc((size_t)proof->node_count * sizeof(unsigned char));
    verified_label = (unsigned char *)xmalloc((size_t)proof->node_count * sizeof(unsigned char));
    verified_depth = (int *)xmalloc((size_t)proof->node_count * sizeof(int));
    verified_chosen = (int *)xmalloc((size_t)proof->node_count * sizeof(int));
    memset(verified, 0, (size_t)proof->node_count * sizeof(unsigned char));
    memset(verified_label, 0, (size_t)proof->node_count * sizeof(unsigned char));
    for (i = 0; i < proof->node_count; i++) {
        verified_depth[i] = -1;
        verified_chosen[i] = -1;
    }
    for (ply = proof->max_ply; ply >= 0; ply--) {
        int idx;
        for (idx = proof->first_by_ply[ply]; idx >= 0; idx = proof->nodes[idx].next_ply) {
            TreeNode *n = &proof->nodes[idx];
            int e;
            if (n->edge_count == 0) {
                verify_w_leaf(orig, proof, idx, err_fp);
                continue;
            }
            if (n->side == SIDE_BLACK) {
                int best_edge = -1;
                int best_depth = INT_MAX;
                for (e = n->first_edge; e >= 0; e = proof->edges[e].next) {
                    int child = proof->edges[e].child;
                    int d;
                    if (child < 0 || child >= proof->node_count) continue;
                    if (!verified[child] || verified_label[child] != LABEL_W) continue;
                    d = verified_depth[child] + 1;
                    if (best_edge < 0 || d < best_depth || (d == best_depth && proof->edges[e].move_pos < proof->edges[best_edge].move_pos)) {
                        best_edge = e;
                        best_depth = d;
                    }
                }
                if (best_edge >= 0) {
                    verified[idx] = 1;
                    verified_label[idx] = LABEL_L;
                    verified_depth[idx] = best_depth;
                    verified_chosen[idx] = proof->edges[best_edge].move_pos;
                } else {
                    char key[4096];
                    build_key(n, key, sizeof(key));
                    fprintf(err_fp, "black_node_no_w_child,%d,%s,\r\n", idx, key);
                    branch_error_count++;
                    verify_errors++;
                }
            } else {
                int ok = 1;
                int child_count = 0;
                int worst = -1;
                for (e = n->first_edge; e >= 0; e = proof->edges[e].next) {
                    int child = proof->edges[e].child;
                    child_count++;
                    if (child < 0 || child >= proof->node_count || !verified[child] || verified_label[child] != LABEL_L) {
                        ok = 0;
                        break;
                    }
                    if (verified_depth[child] + 1 > worst) worst = verified_depth[child] + 1;
                }
                if (ok && child_count > 0) {
                    verified[idx] = 1;
                    verified_label[idx] = LABEL_W;
                    verified_depth[idx] = worst;
                } else {
                    char key[4096];
                    build_key(n, key, sizeof(key));
                    fprintf(err_fp, "white_node_not_all_l_children,%d,%s,\r\n", idx, key);
                    branch_error_count++;
                    verify_errors++;
                }
            }
        }
    }
    if (proof->root >= 0 && proof->root < proof->node_count && verified[proof->root] && verified_label[proof->root] == LABEL_W) {
        root_verified = 1;
        root_depth = verified_depth[proof->root];
    }
}

static void write_tree_binary(const char *path, const TreeData *t)
{
    FILE *fp;
    TreeFileHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, TREE_MAGIC, 8);
    h.version = TREE_FILE_VERSION;
    h.board_size = BOARD_SIZE;
    h.mask_words = MASK_WORDS;
    h.tree_count = t->node_count;
    h.edge_count = t->edge_count;
    h.tree_root = t->root;
    h.max_ply = t->max_ply;
    h.defense_radius = t->defense_radius;
    h.default_ratio_percent = t->default_ratio_percent;
    h.strict_far = t->strict_far;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open output treebin");
    if (fwrite(&h, sizeof(h), 1, fp) != 1) die("cannot write header");
    if (t->node_count > 0 && fwrite(t->nodes, sizeof(TreeNode), (size_t)t->node_count, fp) != (size_t)t->node_count) die("cannot write nodes");
    if (t->edge_count > 0 && fwrite(t->edges, sizeof(TreeEdge), (size_t)t->edge_count, fp) != (size_t)t->edge_count) die("cannot write edges");
    fclose(fp);
}

static void write_nodes_csv(const char *path, const TreeData *orig, const TreeData *proof)
{
    FILE *fp;
    int i;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open nodes csv");
    fprintf(fp, "tree_id,parent,ply,side,path,move,key,is_leaf,original_found,original_label,proof_label,verified_label,verified_depth,chosen_move,edge_count,terminal\r\n");
    for (i = 0; i < proof->node_count; i++) {
        TreeNode *n = &proof->nodes[i];
        int orig_idx;
        char key[4096];
        char path_buf[4096];
        char move[16] = "";
        char chosen[16] = "";
        build_key(n, key, sizeof(key));
        build_path(proof, i, path_buf, sizeof(path_buf));
        if (n->move_pos >= 0) pos_to_coord(n->move_pos, move);
        if (verified_chosen[i] >= 0) pos_to_coord(verified_chosen[i], chosen);
        orig_idx = find_tree_position(orig, n);
        fprintf(fp, "%d,%d,%u,%c,%s,%s,%s,%s,%s,%s,%s,%s,%d,%s,%d,%s\r\n",
            i,
            n->parent,
            (unsigned)n->ply,
            n->side == SIDE_BLACK ? 'b' : 'w',
            path_buf,
            move,
            key,
            n->edge_count == 0 ? "yes" : "no",
            orig_idx >= 0 ? "yes" : "no",
            orig_idx >= 0 ? label_name(orig->nodes[orig_idx].label) : "missing",
            label_name(n->label),
            verified_label_name(i),
            verified_depth[i],
            chosen,
            n->edge_count,
            terminal_name(n->terminal));
    }
    fclose(fp);
}

static void write_summary(const char *path, const TreeData *proof)
{
    FILE *fp;
    int i;
    int verified_count = 0;
    int internal_count = 0;
    int internal_verified = 0;
    int final_l_leaves = 0;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open summary");
    for (i = 0; i < proof->node_count; i++) {
        if (verified[i]) verified_count++;
        if (proof->nodes[i].edge_count > 0) {
            internal_count++;
            if (verified[i]) internal_verified++;
        }
        if (proof->nodes[i].edge_count == 0 && proof->nodes[i].label == LABEL_L) final_l_leaves++;
    }
    fprintf(fp, "Gomoku33StepsWin W-leaf proof normalization summary\r\n");
    fprintf(fp, "original_tree_nodes=%d\r\n", original_nodes);
    fprintf(fp, "original_tree_edges=%d\r\n", original_edges);
    fprintf(fp, "input_proof_tree_nodes=%d\r\n", input_nodes);
    fprintf(fp, "input_proof_tree_edges=%d\r\n", input_edges);
    fprintf(fp, "removed_l_leaf_nodes=%d\r\n", removed_l_leaves);
    fprintf(fp, "normalized_tree_nodes=%d\r\n", proof->node_count);
    fprintf(fp, "normalized_tree_edges=%d\r\n", proof->edge_count);
    fprintf(fp, "normalized_l_leaf_nodes=%d\r\n", final_l_leaves);
    fprintf(fp, "leaf_count=%d\r\n", leaf_count);
    fprintf(fp, "leaf_required=side_w_and_original_label_w\r\n");
    fprintf(fp, "leaf_w_count=%d\r\n", leaf_w_count);
    fprintf(fp, "leaf_error_count=%d\r\n", leaf_error_count);
    fprintf(fp, "branch_error_count=%d\r\n", branch_error_count);
    fprintf(fp, "verified_nodes=%d\r\n", verified_count);
    fprintf(fp, "internal_nodes=%d\r\n", internal_count);
    fprintf(fp, "internal_verified=%d\r\n", internal_verified);
    fprintf(fp, "root_verified=%s\r\n", root_verified ? "yes" : "no");
    fprintf(fp, "root_verified_label=%s\r\n", proof->root >= 0 && proof->root < proof->node_count ? verified_label_name(proof->root) : "missing");
    fprintf(fp, "root_verified_depth=%d\r\n", root_depth);
    fprintf(fp, "verification_errors=%d\r\n", verify_errors);
    fprintf(fp, "verification_result=%s\r\n", (verify_errors == 0 && root_verified && final_l_leaves == 0) ? "ok" : "failed");
    fclose(fp);
}

static void free_tree(TreeData *t)
{
    free(t->nodes);
    free(t->edges);
    free(t->hash_table);
    free(t->first_by_ply);
    init_tree(t);
}

static void usage(void)
{
    printf("usage:\n");
    printf("  proof_wleaf.exe tree.g33 tree35_proof.g33 proof_wleaf.g33 proof_wleaf_nodes.csv proof_wleaf_errors.csv proof_wleaf_summary.txt\n");
}

int main(int argc, char **argv)
{
    TreeData orig;
    TreeData proof;
    FILE *err_fp;
    int edge_errors;
    if (argc != 7) {
        usage();
        return 1;
    }
    read_tree_binary(argv[1], &orig);
    read_tree_binary(argv[2], &proof);
    original_nodes = orig.node_count;
    original_edges = orig.edge_count;
    input_nodes = proof.node_count;
    input_edges = proof.edge_count;
    build_tree_hash(&orig);
    remove_l_leaves(&proof);
    err_fp = fopen(argv[5], "wb");
    if (!err_fp) die("cannot open errors csv");
    fprintf(err_fp, "type,tree_id,detail\r\n");
    edge_errors = validate_edges(&proof, err_fp);
    verify_errors += edge_errors;
    recompute_from_w_leaves(&orig, &proof, err_fp);
    fclose(err_fp);
    if (verify_errors == 0 && root_verified) {
        write_tree_binary(argv[3], &proof);
        write_nodes_csv(argv[4], &orig, &proof);
    } else {
        FILE *fp = fopen(argv[4], "wb");
        if (fp) {
            fprintf(fp, "verification_failed,see_summary_and_errors\r\n");
            fclose(fp);
        }
    }
    write_summary(argv[6], &proof);
    printf("original tree: %d nodes %d edges\n", orig.node_count, orig.edge_count);
    printf("input proof tree: %d nodes %d edges\n", input_nodes, input_edges);
    printf("removed L leaves: %d\n", removed_l_leaves);
    printf("normalized tree: %d nodes %d edges\n", proof.node_count, proof.edge_count);
    printf("W leaves checked: %d/%d\n", leaf_w_count, leaf_count);
    printf("root verified: %s depth=%d\n", root_verified ? "yes" : "no", root_depth);
    printf("verification errors: %d\n", verify_errors);
    printf("treebin: %s\n", argv[3]);
    printf("nodes csv: %s\n", argv[4]);
    printf("errors: %s\n", argv[5]);
    printf("summary: %s\n", argv[6]);
    free(verified);
    free(verified_label);
    free(verified_depth);
    free(verified_chosen);
    free_tree(&orig);
    free_tree(&proof);
    return (verify_errors == 0 && root_verified) ? 0 : 2;
}
