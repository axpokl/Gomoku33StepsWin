#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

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
#define LABEL_NONE 0
#define LABEL_NULL 1
#define LABEL_W 2
#define LABEL_L 3
#define LABEL_OTHER 4
#define BOUND_NONE 0
#define BOUND_EXACT 1
#define BOUND_LOWER 2
#define BOUND_UPPER 3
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

static TreeNode *tree_nodes = NULL;
static TreeEdge *tree_edges = NULL;
static int tree_count = 0;
static int tree_edge_count = 0;
static int tree_root = -1;
static TreeFileHeader header;

static void die(const char *msg) {
    fprintf(stderr, "fatal: %s\n", msg);
    exit(1);
}

static int bit_test(const uint64_t mask[MASK_WORDS], int pos) {
    return (int)((mask[pos >> 6] >> (pos & 63)) & 1ULL);
}

static const char *label_name(int label) {
    switch (label) {
    case LABEL_NONE: return "(none)";
    case LABEL_NULL: return "(null)";
    case LABEL_W: return "w";
    case LABEL_L: return "l";
    default: return "other";
    }
}

static const char *bound_name(int bound) {
    switch (bound) {
    case BOUND_EXACT: return "exact";
    case BOUND_LOWER: return "lower";
    case BOUND_UPPER: return "upper";
    default: return "none";
    }
}

static const char *calc_name(int calc) {
    switch (calc) {
    case CALC_BWIN: return "bwin";
    case CALC_FAIL: return "fail";
    default: return "unknown";
    }
}

static const char *terminal_name(int terminal) {
    switch (terminal) {
    case TERM_BLACK: return "black_five";
    case TERM_WHITE: return "white_five";
    case TERM_BOTH: return "both_five";
    default: return "none";
    }
}

static void pos_to_coord(int pos, char *out) {
    int x = pos % BOARD_SIZE;
    int y = pos / BOARD_SIZE + 1;
    if (pos < 0 || pos >= BOARD_CELLS) {
        out[0] = '\0';
        return;
    }
    sprintf(out, "%c%d", 'a' + x, y);
}

static void append_text(char *out, int out_size, int *used, const char *s) {
    int n;
    if (*used >= out_size) die("buffer overflow");
    n = snprintf(out + *used, (size_t)(out_size - *used), "%s", s);
    if (n < 0 || n >= out_size - *used) die("buffer overflow");
    *used += n;
}

static void append_coord(char *out, int out_size, int *used, int pos) {
    char c[16];
    pos_to_coord(pos, c);
    append_text(out, out_size, used, c);
}

static void append_coord_list(char *out, int out_size, int *used, const uint64_t mask[MASK_WORDS]) {
    int x, y;
    for (x = 0; x < BOARD_SIZE; x++) {
        for (y = 0; y < BOARD_SIZE; y++) {
            int pos = y * BOARD_SIZE + x;
            if (bit_test(mask, pos)) append_coord(out, out_size, used, pos);
        }
    }
}

static void build_key_from_masks(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, char *out, int out_size) {
    int used = 0;
    out[0] = '\0';
    append_text(out, out_size, &used, "f-15-15-");
    append_coord_list(out, out_size, &used, black);
    append_text(out, out_size, &used, "-");
    append_coord_list(out, out_size, &used, white);
    append_text(out, out_size, &used, side == SIDE_BLACK ? "-b" : "-w");
}

static void build_parent_path(int idx, char *out, int out_size) {
    int rev[BOARD_CELLS];
    int n = 0;
    int used = 0;
    int cur = idx;
    int i;
    out[0] = '\0';
    while (cur >= 0 && cur < tree_count && n < BOARD_CELLS) {
        rev[n++] = tree_nodes[cur].move_pos;
        cur = tree_nodes[cur].parent;
    }
    for (i = n - 1; i >= 0; i--) {
        char mv[16];
        if (rev[i] < 0) continue;
        if (used > 0) append_text(out, out_size, &used, " ");
        pos_to_coord(rev[i], mv);
        append_text(out, out_size, &used, mv);
    }
}

static void build_edge_path(int edge_idx, char *out, int out_size) {
    char parent_path[2048];
    char mv[16];
    int used = 0;
    int parent;
    out[0] = '\0';
    if (edge_idx < 0 || edge_idx >= tree_edge_count) return;
    parent = tree_edges[edge_idx].parent;
    build_parent_path(parent, parent_path, sizeof(parent_path));
    append_text(out, out_size, &used, parent_path);
    pos_to_coord(tree_edges[edge_idx].move_pos, mv);
    if (used > 0) append_text(out, out_size, &used, " ");
    append_text(out, out_size, &used, mv);
}

static void read_tree_binary(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) die("cannot open tree.g33");
    if (fread(&header, sizeof(header), 1, fp) != 1) die("cannot read tree header");
    if (memcmp(header.magic, TREE_MAGIC, 8) != 0) die("bad tree file magic");
    if (header.version != TREE_FILE_VERSION) die("unsupported tree file version");
    if (header.board_size != BOARD_SIZE || header.mask_words != MASK_WORDS) die("tree file board size mismatch");
    tree_count = header.tree_count;
    tree_edge_count = header.edge_count;
    tree_root = header.tree_root;
    tree_nodes = (TreeNode *)malloc((size_t)tree_count * sizeof(TreeNode));
    tree_edges = (TreeEdge *)malloc((size_t)tree_edge_count * sizeof(TreeEdge));
    if (!tree_nodes || !tree_edges) die("out of memory");
    if (tree_count > 0 && fread(tree_nodes, sizeof(TreeNode), (size_t)tree_count, fp) != (size_t)tree_count) die("cannot read tree nodes");
    if (tree_edge_count > 0 && fread(tree_edges, sizeof(TreeEdge), (size_t)tree_edge_count, fp) != (size_t)tree_edge_count) die("cannot read tree edges");
    fclose(fp);
}

static void write_nodes_csv(const char *path) {
    FILE *fp = fopen(path, "wb");
    int i;
    if (!fp) die("cannot open nodes csv output");
    fprintf(fp, "tree_id,parent,move,move_side,ply,side,path,key,orig_label,orig_value,orig_depth,orig_bound,calc_label,calc_depth,chosen_move,child_count,edge_count,first_child,first_edge,is_leaf,terminal,is_transpose_node_note\r\n");
    for (i = 0; i < tree_count; i++) {
        TreeNode *t = &tree_nodes[i];
        char key[KEY_BUF_SIZE];
        char path_buf[2048];
        char move[16] = "";
        char chosen[16] = "";
        build_key_from_masks(t->black, t->white, t->side, key, sizeof(key));
        build_parent_path(i, path_buf, sizeof(path_buf));
        if (t->move_pos >= 0) pos_to_coord(t->move_pos, move);
        if (t->chosen_pos >= 0) pos_to_coord(t->chosen_pos, chosen);
        fprintf(fp, "%d,%d,%s,%c,%u,%c,%s,%s,%s,%d,%d,%s,%s,%d,%s,%d,%d,%d,%d,%s,%s,%s\r\n",
            i,
            t->parent,
            move,
            t->side == SIDE_BLACK ? 'w' : 'b',
            (unsigned)t->ply,
            t->side == SIDE_BLACK ? 'b' : 'w',
            path_buf,
            key,
            label_name(t->label),
            t->orig_value,
            t->orig_depth,
            bound_name(t->bound),
            calc_name(t->calc),
            t->calc_depth,
            chosen,
            t->child_count,
            t->edge_count,
            t->first_child,
            t->first_edge,
            t->edge_count == 0 ? "yes" : "no",
            terminal_name(t->terminal),
            t->parent < 0 && i != tree_root ? "orphan" : "");
    }
    fclose(fp);
}

static void write_edges_csv(const char *path) {
    FILE *fp = fopen(path, "wb");
    int i;
    if (!fp) die("cannot open edges csv output");
    fprintf(fp, "edge_id,parent,child,move,move_side,is_transpose,parent_path,edge_path,parent_key,child_key,parent_label,child_label,parent_depth,child_depth,parent_side,child_side\r\n");
    for (i = 0; i < tree_edge_count; i++) {
        TreeEdge *e = &tree_edges[i];
        TreeNode *p;
        TreeNode *c;
        char move[16] = "";
        char parent_path[2048];
        char edge_path[2048];
        char parent_key[KEY_BUF_SIZE];
        char child_key[KEY_BUF_SIZE];
        if (e->parent < 0 || e->parent >= tree_count || e->child < 0 || e->child >= tree_count) continue;
        p = &tree_nodes[e->parent];
        c = &tree_nodes[e->child];
        pos_to_coord(e->move_pos, move);
        build_parent_path(e->parent, parent_path, sizeof(parent_path));
        build_edge_path(i, edge_path, sizeof(edge_path));
        build_key_from_masks(p->black, p->white, p->side, parent_key, sizeof(parent_key));
        build_key_from_masks(c->black, c->white, c->side, child_key, sizeof(child_key));
        fprintf(fp, "%d,%d,%d,%s,%c,%d,%s,%s,%s,%s,%s,%s,%d,%d,%c,%c\r\n",
            i,
            e->parent,
            e->child,
            move,
            c->side == SIDE_BLACK ? 'w' : 'b',
            e->is_transpose ? 1 : 0,
            parent_path,
            edge_path,
            parent_key,
            child_key,
            label_name(p->label),
            label_name(c->label),
            p->orig_depth,
            c->orig_depth,
            p->side == SIDE_BLACK ? 'b' : 'w',
            c->side == SIDE_BLACK ? 'b' : 'w');
    }
    fclose(fp);
}

static void write_summary(const char *path) {
    FILE *fp = fopen(path, "wb");
    int i;
    int label_none = 0, label_null = 0, label_w = 0, label_l = 0, label_other = 0;
    int leaf_count = 0, w_leaf = 0, l_leaf = 0, none_leaf = 0, null_leaf = 0;
    int max_ply = 0;
    int trans_edges = 0;
    if (!fp) die("cannot open summary output");
    for (i = 0; i < tree_count; i++) {
        TreeNode *t = &tree_nodes[i];
        if ((int)t->ply > max_ply) max_ply = t->ply;
        if (t->label == LABEL_NONE) label_none++;
        else if (t->label == LABEL_NULL) label_null++;
        else if (t->label == LABEL_W) label_w++;
        else if (t->label == LABEL_L) label_l++;
        else label_other++;
        if (t->edge_count == 0) {
            leaf_count++;
            if (t->label == LABEL_W) w_leaf++;
            else if (t->label == LABEL_L) l_leaf++;
            else if (t->label == LABEL_NONE) none_leaf++;
            else if (t->label == LABEL_NULL) null_leaf++;
        }
    }
    for (i = 0; i < tree_edge_count; i++) if (tree_edges[i].is_transpose) trans_edges++;
    fprintf(fp, "Gomoku33StepsWin tree.g33 raw export summary\r\n");
    fprintf(fp, "tree_file_version=%d\r\n", header.version);
    fprintf(fp, "tree_nodes=%d\r\n", tree_count);
    fprintf(fp, "tree_edges=%d\r\n", tree_edge_count);
    fprintf(fp, "tree_root=%d\r\n", tree_root);
    fprintf(fp, "header_max_ply=%d\r\n", header.max_ply);
    fprintf(fp, "computed_max_ply=%d\r\n", max_ply);
    fprintf(fp, "transpose_edges=%d\r\n", trans_edges);
    fprintf(fp, "label_w=%d\r\n", label_w);
    fprintf(fp, "label_l=%d\r\n", label_l);
    fprintf(fp, "label_none=%d\r\n", label_none);
    fprintf(fp, "label_null=%d\r\n", label_null);
    fprintf(fp, "label_other=%d\r\n", label_other);
    fprintf(fp, "leaf_count=%d\r\n", leaf_count);
    fprintf(fp, "w_leaf_count=%d\r\n", w_leaf);
    fprintf(fp, "l_leaf_count=%d\r\n", l_leaf);
    fprintf(fp, "none_leaf_count=%d\r\n", none_leaf);
    fprintf(fp, "null_leaf_count=%d\r\n", null_leaf);
    fprintf(fp, "result=ok\r\n");
    fclose(fp);
}

int main(int argc, char **argv) {
    const char *tree_path = "tree.g33";
    const char *nodes_path = "nodes_tree_g33.csv";
    const char *edges_path = "edges_tree_g33.csv";
    const char *summary_path = "summary_tree_export.txt";
    if (argc >= 2) tree_path = argv[1];
    if (argc >= 3) nodes_path = argv[2];
    if (argc >= 4) edges_path = argv[3];
    if (argc >= 5) summary_path = argv[4];
    read_tree_binary(tree_path);
    write_nodes_csv(nodes_path);
    write_edges_csv(edges_path);
    write_summary(summary_path);
    printf("exported tree: nodes=%d edges=%d\n", tree_count, tree_edge_count);
    printf("nodes: %s\n", nodes_path);
    printf("edges: %s\n", edges_path);
    printf("summary: %s\n", summary_path);
    free(tree_nodes);
    free(tree_edges);
    return 0;
}
