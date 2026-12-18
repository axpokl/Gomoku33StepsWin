#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <limits.h>

#define BOARD_SIZE 15
#define BOARD_CELLS 225
#define MASK_WORDS 4
#define LINE_BUF_SIZE 16384
#define KEY_BUF_SIZE 2048
#define PATH_BUF_SIZE 4096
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

#define KEEP_NONE 0
#define KEEP_ROOT 1
#define KEEP_TARGET 2
#define KEEP_ANCESTOR 3

typedef struct SrcNode {
    uint64_t black[MASK_WORDS];
    uint64_t white[MASK_WORDS];
    int hash_next;
    int source_index;
    int source_line;
    int duplicate_of;
    int orig_value;
    int orig_depth;
    unsigned short ply;
    unsigned short legal_count;
    unsigned char side;
    unsigned char terminal;
    unsigned char bound;
    unsigned char label;
    unsigned char duplicate;
    unsigned char reserved[3];
} SrcNode;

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

typedef struct TreeSet {
    TreeNode *nodes;
    TreeEdge *edges;
    int node_count;
    int node_cap;
    int edge_count;
    int edge_cap;
    int root;
    int max_ply;
    int transpose_edges;
} TreeSet;

static SrcNode *src_nodes = NULL;
static int src_count = 0;
static int src_cap = 0;
static int *src_hash = NULL;
static int src_hash_size = 0;
static int duplicate_source_rows = 0;
static int bad_csv_rows = 0;
static int bad_key_rows = 0;

static int *tree_hash = NULL;
static int tree_hash_size = 0;

static void die(const char *msg)
{
    fprintf(stderr, "error: %s\n", msg);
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

static void trim_crlf(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static int split_csv_7(char *line, char *field[7])
{
    int i;
    int n = 0;
    int in_quote = 0;
    field[0] = line;
    for (i = 0; line[i]; i++) {
        if (line[i] == '"') in_quote = !in_quote;
        else if (line[i] == ',' && !in_quote && n < 6) {
            line[i] = '\0';
            n++;
            field[n] = line + i + 1;
        }
    }
    if (n != 6) return 0;
    trim_crlf(field[6]);
    return 1;
}

static int parse_label(const char *s)
{
    if (!s || !*s) return LABEL_OTHER;
    if (strcmp(s, "(none)") == 0) return LABEL_NONE;
    if (strcmp(s, "(null)") == 0) return LABEL_NULL;
    if (strcmp(s, "w") == 0 || strcmp(s, "W") == 0) return LABEL_W;
    if (strcmp(s, "l") == 0 || strcmp(s, "L") == 0) return LABEL_L;
    return LABEL_OTHER;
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

static int parse_bound(const char *s)
{
    if (strcmp(s, "exact") == 0) return BOUND_EXACT;
    if (strcmp(s, "lower") == 0) return BOUND_LOWER;
    if (strcmp(s, "upper") == 0) return BOUND_UPPER;
    return BOUND_NONE;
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

static const char *side_name(int side)
{
    return side == SIDE_BLACK ? "b" : "w";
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

static const char *keep_name(int keep)
{
    switch (keep) {
    case KEEP_ROOT: return "root";
    case KEEP_TARGET: return "target";
    case KEEP_ANCESTOR: return "ancestor";
    default: return "none";
    }
}

static int bit_test(const uint64_t mask[MASK_WORDS], int pos)
{
    return (int)((mask[pos >> 6] >> (pos & 63)) & 1ULL);
}

static void bit_set(uint64_t mask[MASK_WORDS], int pos)
{
    mask[pos >> 6] |= 1ULL << (pos & 63);
}

static void copy_mask(uint64_t dst[MASK_WORDS], const uint64_t src[MASK_WORDS])
{
    int i;
    for (i = 0; i < MASK_WORDS; i++) dst[i] = src[i];
}

static int masks_equal(const uint64_t a[MASK_WORDS], const uint64_t b[MASK_WORDS])
{
    int i;
    for (i = 0; i < MASK_WORDS; i++) if (a[i] != b[i]) return 0;
    return 1;
}

static int coord_to_pos_text(const char *s, int len, int *pos)
{
    int x;
    int y = 0;
    int i;
    if (len < 2) return 0;
    if (!isalpha((unsigned char)s[0])) return 0;
    x = tolower((unsigned char)s[0]) - 'a';
    if (x < 0 || x >= BOARD_SIZE) return 0;
    for (i = 1; i < len; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
        y = y * 10 + (s[i] - '0');
    }
    if (y < 1 || y > BOARD_SIZE) return 0;
    *pos = (y - 1) * BOARD_SIZE + x;
    return 1;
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

static int split_key_6(char *key, char *part[6])
{
    int i;
    int n = 0;
    part[0] = key;
    for (i = 0; key[i]; i++) {
        if (key[i] == '-') {
            key[i] = '\0';
            n++;
            if (n >= 6) return 0;
            part[n] = key + i + 1;
        }
    }
    return n == 5;
}

static int parse_coord_list(const char *s, uint64_t own[MASK_WORDS], const uint64_t other[MASK_WORDS], int *count)
{
    int i = 0;
    int n = 0;
    while (s[i]) {
        int start = i;
        int pos;
        if (!isalpha((unsigned char)s[i])) return 0;
        i++;
        if (!isdigit((unsigned char)s[i])) return 0;
        while (isdigit((unsigned char)s[i])) i++;
        if (!coord_to_pos_text(s + start, i - start, &pos)) return 0;
        if (bit_test(own, pos) || bit_test(other, pos)) return 0;
        bit_set(own, pos);
        n++;
    }
    *count = n;
    return 1;
}

static int has_five_mask(const uint64_t mask[MASK_WORDS])
{
    static const int dx[4] = {1, 0, 1, 1};
    static const int dy[4] = {0, 1, 1, -1};
    int pos;
    for (pos = 0; pos < BOARD_CELLS; pos++) {
        int x;
        int y;
        int d;
        if (!bit_test(mask, pos)) continue;
        x = pos % BOARD_SIZE;
        y = pos / BOARD_SIZE;
        for (d = 0; d < 4; d++) {
            int k;
            int ok = 1;
            for (k = 1; k < 5; k++) {
                int nx = x + dx[d] * k;
                int ny = y + dy[d] * k;
                int np;
                if (nx < 0 || nx >= BOARD_SIZE || ny < 0 || ny >= BOARD_SIZE) {
                    ok = 0;
                    break;
                }
                np = ny * BOARD_SIZE + nx;
                if (!bit_test(mask, np)) {
                    ok = 0;
                    break;
                }
            }
            if (ok) return 1;
        }
    }
    return 0;
}

static int parse_key_info(const char *key_src, uint64_t black[MASK_WORDS], uint64_t white[MASK_WORDS], int *ply_out, int *side_out, int *terminal_out, int *legal_out)
{
    char key[KEY_BUF_SIZE];
    char *part[6];
    int bc = 0;
    int wc = 0;
    int side;
    int black_five;
    int white_five;
    int i;
    if ((int)strlen(key_src) >= KEY_BUF_SIZE) return 0;
    strcpy(key, key_src);
    for (i = 0; i < MASK_WORDS; i++) {
        black[i] = 0;
        white[i] = 0;
    }
    if (!split_key_6(key, part)) return 0;
    if (strcmp(part[0], "f") != 0) return 0;
    if (strcmp(part[1], "15") != 0 || strcmp(part[2], "15") != 0) return 0;
    if (strcmp(part[5], "b") == 0) side = SIDE_BLACK;
    else if (strcmp(part[5], "w") == 0) side = SIDE_WHITE;
    else return 0;
    if (!parse_coord_list(part[3], black, white, &bc)) return 0;
    if (!parse_coord_list(part[4], white, black, &wc)) return 0;
    if (side == SIDE_BLACK) {
        if (bc != wc) return 0;
    } else {
        if (bc != wc + 1) return 0;
    }
    black_five = has_five_mask(black);
    white_five = has_five_mask(white);
    if (black_five && white_five) *terminal_out = TERM_BOTH;
    else if (black_five) *terminal_out = TERM_BLACK;
    else if (white_five) *terminal_out = TERM_WHITE;
    else *terminal_out = TERM_NONE;
    *ply_out = bc + wc;
    *side_out = side;
    *legal_out = (*terminal_out == TERM_NONE) ? (BOARD_CELLS - bc - wc) : 0;
    return 1;
}

static void append_text(char *out, int out_size, int *used, const char *s)
{
    int n = snprintf(out + *used, (size_t)(out_size - *used), "%s", s);
    if (n < 0 || n >= out_size - *used) die("key buffer overflow");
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

static void build_key_from_masks(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, char *out, int out_size)
{
    int used = 0;
    append_text(out, out_size, &used, "f-15-15-");
    append_coord_list(out, out_size, &used, black);
    append_text(out, out_size, &used, "-");
    append_coord_list(out, out_size, &used, white);
    append_text(out, out_size, &used, side == SIDE_BLACK ? "-b" : "-w");
}

static int abs_int_safe(int x)
{
    if (x == INT_MIN) return INT_MAX;
    return x < 0 ? -x : x;
}

static int mate_steps_from_value(int value)
{
    int av = abs_int_safe(value);
    if (av <= 10000) return -1;
    return 30001 - av;
}

static int is_wl_value(int value)
{
    return abs_int_safe(value) >= 10000;
}

static int is_finite_wl_value(int value)
{
    return abs_int_safe(value) > 10000;
}

static int total_before_from_node(const TreeNode *t)
{
    int m = mate_steps_from_value(t->orig_value);
    if (m < 0) return -1;
    return (int)t->ply - 1 + m;
}

static int total_node_from_node(const TreeNode *t)
{
    int m = mate_steps_from_value(t->orig_value);
    if (m < 0) return -1;
    return (int)t->ply + m;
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

static void ensure_src_cap(void)
{
    if (src_count < src_cap) return;
    src_cap = src_cap ? src_cap * 2 : 1024;
    src_nodes = (SrcNode *)xrealloc(src_nodes, (size_t)src_cap * sizeof(SrcNode));
}

static int count_lines_fast(const char *path)
{
    FILE *fp;
    char buf[1 << 20];
    size_t n;
    size_t i;
    int lines = 0;
    fp = fopen(path, "rb");
    if (!fp) return 4000000;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        for (i = 0; i < n; i++) if (buf[i] == '\n') lines++;
    }
    fclose(fp);
    if (lines < 1024) lines = 1024;
    return lines;
}

static int src_hash_find(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side)
{
    uint64_t h;
    int bucket;
    int idx;
    if (!src_hash || src_hash_size <= 0) return -1;
    h = hash_masks(black, white, side);
    bucket = (int)(h & (uint64_t)(src_hash_size - 1));
    idx = src_hash[bucket];
    while (idx >= 0) {
        SrcNode *n = &src_nodes[idx];
        if (n->side == side && masks_equal(n->black, black) && masks_equal(n->white, white)) return idx;
        idx = n->hash_next;
    }
    return -1;
}

static void src_hash_insert(int idx)
{
    uint64_t h = hash_masks(src_nodes[idx].black, src_nodes[idx].white, src_nodes[idx].side);
    int bucket = (int)(h & (uint64_t)(src_hash_size - 1));
    src_nodes[idx].hash_next = src_hash[bucket];
    src_hash[bucket] = idx;
}

static void load_source_csv(const char *path)
{
    FILE *fp;
    char line[LINE_BUF_SIZE];
    int expected = count_lines_fast(path);
    int i;
    src_hash_size = next_power_two(expected * 2 + 1);
    src_hash = (int *)xmalloc((size_t)src_hash_size * sizeof(int));
    for (i = 0; i < src_hash_size; i++) src_hash[i] = -1;
    fp = fopen(path, "rb");
    if (!fp) die("cannot open input csv");
    if (!fgets(line, sizeof(line), fp)) die("empty csv");
    while (fgets(line, sizeof(line), fp)) {
        char *field[7];
        uint64_t black[MASK_WORDS];
        uint64_t white[MASK_WORDS];
        int ply;
        int side;
        int terminal;
        int legal_count;
        int idx;
        int found;
        trim_crlf(line);
        if (!line[0]) continue;
        if (!split_csv_7(line, field)) {
            bad_csv_rows++;
            continue;
        }
        if (!parse_key_info(field[1], black, white, &ply, &side, &terminal, &legal_count)) {
            bad_key_rows++;
            continue;
        }
        ensure_src_cap();
        idx = src_count++;
        memset(&src_nodes[idx], 0, sizeof(SrcNode));
        copy_mask(src_nodes[idx].black, black);
        copy_mask(src_nodes[idx].white, white);
        src_nodes[idx].hash_next = -1;
        src_nodes[idx].source_index = atoi(field[0]);
        src_nodes[idx].source_line = idx + 2;
        src_nodes[idx].duplicate_of = -1;
        src_nodes[idx].orig_value = atoi(field[3]);
        src_nodes[idx].orig_depth = atoi(field[4]);
        src_nodes[idx].ply = (unsigned short)ply;
        src_nodes[idx].legal_count = (unsigned short)legal_count;
        src_nodes[idx].side = (unsigned char)side;
        src_nodes[idx].terminal = (unsigned char)terminal;
        src_nodes[idx].bound = (unsigned char)parse_bound(field[5]);
        src_nodes[idx].label = (unsigned char)parse_label(field[2]);
        found = src_hash_find(black, white, side);
        if (found >= 0) {
            src_nodes[idx].duplicate = 1;
            src_nodes[idx].duplicate_of = found;
            duplicate_source_rows++;
        } else {
            src_hash_insert(idx);
        }
    }
    fclose(fp);
}

static void tree_init(TreeSet *ts)
{
    memset(ts, 0, sizeof(*ts));
    ts->root = -1;
}

static void tree_free(TreeSet *ts)
{
    free(ts->nodes);
    free(ts->edges);
    memset(ts, 0, sizeof(*ts));
    ts->root = -1;
}

static void tree_ensure_node_cap(TreeSet *ts)
{
    if (ts->node_count < ts->node_cap) return;
    ts->node_cap = ts->node_cap ? ts->node_cap * 2 : 1024;
    ts->nodes = (TreeNode *)xrealloc(ts->nodes, (size_t)ts->node_cap * sizeof(TreeNode));
}

static void tree_ensure_edge_cap(TreeSet *ts)
{
    if (ts->edge_count < ts->edge_cap) return;
    ts->edge_cap = ts->edge_cap ? ts->edge_cap * 2 : 1024;
    ts->edges = (TreeEdge *)xrealloc(ts->edges, (size_t)ts->edge_cap * sizeof(TreeEdge));
}

static int tree_add_edge(TreeSet *ts, int parent, int child, int move_pos, int is_transpose)
{
    TreeEdge *e;
    int idx;
    if (parent < 0 || parent >= ts->node_count) return -1;
    if (child < 0 || child >= ts->node_count) return -1;
    tree_ensure_edge_cap(ts);
    idx = ts->edge_count++;
    e = &ts->edges[idx];
    memset(e, 0, sizeof(TreeEdge));
    e->parent = parent;
    e->child = child;
    e->move_pos = move_pos;
    e->next = -1;
    e->left = ts->nodes[parent].last_edge;
    e->right = -1;
    e->is_transpose = is_transpose ? 1 : 0;
    if (ts->nodes[parent].last_edge >= 0) {
        ts->edges[ts->nodes[parent].last_edge].right = idx;
        ts->edges[ts->nodes[parent].last_edge].next = idx;
    } else {
        ts->nodes[parent].first_edge = idx;
    }
    ts->nodes[parent].last_edge = idx;
    ts->nodes[parent].edge_count++;
    if (is_transpose) ts->transpose_edges++;
    return idx;
}

static void tree_link_as_child(TreeSet *ts, int parent, int child)
{
    TreeNode *p;
    TreeNode *c;
    if (parent < 0 || parent >= ts->node_count) return;
    if (child < 0 || child >= ts->node_count) return;
    p = &ts->nodes[parent];
    c = &ts->nodes[child];
    c->parent = parent;
    c->left = p->last_child;
    c->right = -1;
    if (p->last_child >= 0) ts->nodes[p->last_child].right = child;
    else p->first_child = child;
    p->last_child = child;
    p->child_count++;
}

static int tree_add_node_from_source(TreeSet *ts, int src_idx, int parent, int move_pos)
{
    TreeNode *t;
    SrcNode *s;
    int idx;
    tree_ensure_node_cap(ts);
    idx = ts->node_count++;
    t = &ts->nodes[idx];
    s = &src_nodes[src_idx];
    memset(t, 0, sizeof(TreeNode));
    copy_mask(t->black, s->black);
    copy_mask(t->white, s->white);
    t->pos_idx = src_idx;
    t->parent = -1;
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
    t->orig_value = s->orig_value;
    t->orig_depth = s->orig_depth;
    t->calc_depth = -1;
    t->child_count = 0;
    t->edge_count = 0;
    t->ply = s->ply;
    t->legal_count = s->legal_count;
    t->side = s->side;
    t->terminal = s->terminal;
    t->bound = s->bound;
    t->label = s->label;
    t->calc = 0;
    t->duplicate = s->duplicate;
    if (parent >= 0) tree_link_as_child(ts, parent, idx);
    if ((int)t->ply > ts->max_ply) ts->max_ply = (int)t->ply;
    return idx;
}

static void free_tree_hash(void)
{
    free(tree_hash);
    tree_hash = NULL;
    tree_hash_size = 0;
}

static void init_tree_hash(int expected)
{
    int i;
    free_tree_hash();
    tree_hash_size = next_power_two(expected * 2 + 1);
    tree_hash = (int *)xmalloc((size_t)tree_hash_size * sizeof(int));
    for (i = 0; i < tree_hash_size; i++) tree_hash[i] = -1;
}

static int tree_hash_find(const TreeSet *ts, const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side)
{
    uint64_t h;
    int bucket;
    int idx;
    if (!tree_hash || tree_hash_size <= 0) return -1;
    h = hash_masks(black, white, side);
    bucket = (int)(h & (uint64_t)(tree_hash_size - 1));
    idx = tree_hash[bucket];
    while (idx >= 0) {
        const TreeNode *n = &ts->nodes[idx];
        if (n->side == side && masks_equal(n->black, black) && masks_equal(n->white, white)) return idx;
        idx = n->hash_next;
    }
    return -1;
}

static void tree_hash_insert(TreeSet *ts, int idx)
{
    uint64_t h = hash_masks(ts->nodes[idx].black, ts->nodes[idx].white, ts->nodes[idx].side);
    int bucket = (int)(h & (uint64_t)(tree_hash_size - 1));
    ts->nodes[idx].hash_next = tree_hash[bucket];
    tree_hash[bucket] = idx;
}

static int find_child_source_index(int src_idx, int move_pos)
{
    SrcNode *n = &src_nodes[src_idx];
    if (move_pos < 0 || move_pos >= BOARD_CELLS) return -1;
    if (bit_test(n->black, move_pos) || bit_test(n->white, move_pos)) return -1;
    if (n->side == SIDE_BLACK) {
        uint64_t b2[MASK_WORDS];
        copy_mask(b2, n->black);
        bit_set(b2, move_pos);
        return src_hash_find(b2, n->white, SIDE_WHITE);
    } else {
        uint64_t w2[MASK_WORDS];
        copy_mask(w2, n->white);
        bit_set(w2, move_pos);
        return src_hash_find(n->black, w2, SIDE_BLACK);
    }
}

static void build_h8_tree(TreeSet *ts)
{
    uint64_t black[MASK_WORDS];
    uint64_t white[MASK_WORDS];
    int root_pos;
    int root_src;
    int root_tree;
    int *queue;
    int head = 0;
    int tail = 0;
    int i;
    int k;

    tree_init(ts);
    init_tree_hash(src_count > 0 ? src_count : 1024);
    for (i = 0; i < MASK_WORDS; i++) {
        black[i] = 0;
        white[i] = 0;
    }
    root_pos = (8 - 1) * BOARD_SIZE + ('h' - 'a');
    bit_set(black, root_pos);
    root_src = src_hash_find(black, white, SIDE_WHITE);
    if (root_src < 0) die("missing H8 root key f-15-15-h8--w");
    queue = (int *)xmalloc((size_t)(src_count > 0 ? src_count : 1) * sizeof(int));
    root_tree = tree_add_node_from_source(ts, root_src, -1, root_pos);
    ts->root = root_tree;
    tree_hash_insert(ts, root_tree);
    queue[tail++] = root_tree;

    while (head < tail) {
        int t = queue[head++];
        int src_idx = ts->nodes[t].pos_idx;
        SrcNode *n = &src_nodes[src_idx];
        if (n->terminal != TERM_NONE) continue;
        for (k = 0; k < BOARD_CELLS; k++) {
            int child_src;
            int child_tree;
            if (bit_test(n->black, k) || bit_test(n->white, k)) continue;
            child_src = find_child_source_index(src_idx, k);
            if (child_src < 0) continue;
            if (src_nodes[child_src].duplicate) child_src = src_nodes[child_src].duplicate_of;
            if (child_src < 0) continue;
            child_tree = tree_hash_find(ts, src_nodes[child_src].black, src_nodes[child_src].white, src_nodes[child_src].side);
            if (child_tree >= 0) {
                tree_add_edge(ts, t, child_tree, k, 1);
            } else {
                child_tree = tree_add_node_from_source(ts, child_src, t, k);
                tree_hash_insert(ts, child_tree);
                tree_add_edge(ts, t, child_tree, k, 0);
                queue[tail++] = child_tree;
            }
        }
    }
    free(queue);
    free_tree_hash();
}

static int count_incoming_edges(const TreeSet *ts, int node_idx)
{
    int i;
    int c = 0;
    for (i = 0; i < ts->edge_count; i++) if (ts->edges[i].child == node_idx) c++;
    return c;
}

static int count_transpose_in_edges(const TreeSet *ts, int node_idx)
{
    int i;
    int c = 0;
    for (i = 0; i < ts->edge_count; i++) if (ts->edges[i].child == node_idx && ts->edges[i].is_transpose) c++;
    return c;
}

static void path_to_string(const TreeSet *ts, int node_idx, char *out, int out_size)
{
    int rev[BOARD_CELLS + 1];
    int n = 0;
    int i;
    int used = 0;
    int cur = node_idx;
    out[0] = '\0';
    while (cur >= 0 && cur < ts->node_count && n < BOARD_CELLS + 1) {
        rev[n++] = ts->nodes[cur].move_pos;
        cur = ts->nodes[cur].parent;
    }
    for (i = n - 1; i >= 0; i--) {
        char c[16];
        if (rev[i] < 0 || rev[i] >= BOARD_CELLS) continue;
        pos_to_coord(rev[i], c);
        if (used > 0) append_text(out, out_size, &used, " ");
        append_text(out, out_size, &used, c);
    }
}

static void csv_escape(FILE *fp, const char *s)
{
    int need = 0;
    const char *p;
    for (p = s; *p; p++) {
        if (*p == ',' || *p == '"' || *p == '\n' || *p == '\r') {
            need = 1;
            break;
        }
    }
    if (!need) {
        fputs(s, fp);
        return;
    }
    fputc('"', fp);
    for (p = s; *p; p++) {
        if (*p == '"') fputc('"', fp);
        fputc(*p, fp);
    }
    fputc('"', fp);
}

static void write_nodes_csv(const TreeSet *ts, const char *path, const unsigned char *keep_reason)
{
    FILE *fp;
    int i;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open node csv output");
    fprintf(fp, "tree_id,source_index,source_line,pos_idx,parent,move,side,ply,path,key,label,value,depth,bound,terminal,legal_count,child_count,edge_count,in_edge_count,transpose_in_count,is_wl,is_finite_wl,mate_steps,total_ply_before,total_ply_node,keep_reason,duplicate_source_of\r\n");
    for (i = 0; i < ts->node_count; i++) {
        const TreeNode *t = &ts->nodes[i];
        const SrcNode *s = NULL;
        char key[KEY_BUF_SIZE];
        char pathbuf[PATH_BUF_SIZE];
        char move[16];
        int mate = mate_steps_from_value(t->orig_value);
        int total_before = total_before_from_node(t);
        int total_node = total_node_from_node(t);
        int incoming = count_incoming_edges(ts, i);
        int trans_in = count_transpose_in_edges(ts, i);
        int keep = keep_reason ? keep_reason[i] : KEEP_TARGET;
        if (t->pos_idx >= 0 && t->pos_idx < src_count) s = &src_nodes[t->pos_idx];
        build_key_from_masks(t->black, t->white, t->side, key, sizeof(key));
        path_to_string(ts, i, pathbuf, sizeof(pathbuf));
        pos_to_coord(t->move_pos, move);
        fprintf(fp, "%d,%d,%d,%d,%d,", i, s ? s->source_index : -1, s ? s->source_line : -1, t->pos_idx, t->parent);
        csv_escape(fp, move);
        fprintf(fp, ",%s,%u,", side_name(t->side), (unsigned)t->ply);
        csv_escape(fp, pathbuf);
        fprintf(fp, ",");
        csv_escape(fp, key);
        fprintf(fp, ",%s,%d,%d,%s,%s,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d\r\n",
                label_name(t->label), t->orig_value, t->orig_depth, bound_name(t->bound), terminal_name(t->terminal),
                (unsigned)t->legal_count, t->child_count, t->edge_count, incoming, trans_in,
                is_wl_value(t->orig_value), is_finite_wl_value(t->orig_value), mate, total_before, total_node,
                keep_name(keep), s ? s->duplicate_of : -1);
    }
    fclose(fp);
}

static void write_edges_csv(const TreeSet *ts, const char *path)
{
    FILE *fp;
    int i;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open edge csv output");
    fprintf(fp, "edge_id,parent,child,move,is_transpose,parent_path,child_path,parent_key,child_key,parent_value,child_value,parent_label,child_label,parent_side,child_side,parent_ply,child_ply\r\n");
    for (i = 0; i < ts->edge_count; i++) {
        const TreeEdge *e = &ts->edges[i];
        const TreeNode *p = &ts->nodes[e->parent];
        const TreeNode *c = &ts->nodes[e->child];
        char move[16];
        char ppath[PATH_BUF_SIZE];
        char cpath[PATH_BUF_SIZE];
        char pkey[KEY_BUF_SIZE];
        char ckey[KEY_BUF_SIZE];
        pos_to_coord(e->move_pos, move);
        path_to_string(ts, e->parent, ppath, sizeof(ppath));
        path_to_string(ts, e->child, cpath, sizeof(cpath));
        build_key_from_masks(p->black, p->white, p->side, pkey, sizeof(pkey));
        build_key_from_masks(c->black, c->white, c->side, ckey, sizeof(ckey));
        fprintf(fp, "%d,%d,%d,", i, e->parent, e->child);
        csv_escape(fp, move);
        fprintf(fp, ",%d,", e->is_transpose ? 1 : 0);
        csv_escape(fp, ppath);
        fprintf(fp, ",");
        csv_escape(fp, cpath);
        fprintf(fp, ",");
        csv_escape(fp, pkey);
        fprintf(fp, ",");
        csv_escape(fp, ckey);
        fprintf(fp, ",%d,%d,%s,%s,%s,%s,%u,%u\r\n", p->orig_value, c->orig_value,
                label_name(p->label), label_name(c->label), side_name(p->side), side_name(c->side),
                (unsigned)p->ply, (unsigned)c->ply);
    }
    fclose(fp);
}

static void write_tree_binary(const TreeSet *ts, const char *path)
{
    FILE *fp;
    TreeFileHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, TREE_MAGIC, 8);
    h.version = TREE_FILE_VERSION;
    h.board_size = BOARD_SIZE;
    h.mask_words = MASK_WORDS;
    h.tree_count = ts->node_count;
    h.edge_count = ts->edge_count;
    h.tree_root = ts->root;
    h.max_ply = ts->max_ply;
    h.defense_radius = 0;
    h.default_ratio_percent = 0;
    h.strict_far = 0;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open tree output");
    if (fwrite(&h, sizeof(h), 1, fp) != 1) die("cannot write tree header");
    if (ts->node_count > 0 && fwrite(ts->nodes, sizeof(TreeNode), (size_t)ts->node_count, fp) != (size_t)ts->node_count) die("cannot write tree nodes");
    if (ts->edge_count > 0 && fwrite(ts->edges, sizeof(TreeEdge), (size_t)ts->edge_count, fp) != (size_t)ts->edge_count) die("cannot write tree edges");
    fclose(fp);
}

static void write_summary(const char *path, const TreeSet *h8, const TreeSet *wl, const TreeSet *wl33)
{
    FILE *fp = fopen(path, "wb");
    if (!fp) die("cannot open summary output");
    fprintf(fp, "source_rows=%d\r\n", src_count);
    fprintf(fp, "source_duplicate_rows=%d\r\n", duplicate_source_rows);
    fprintf(fp, "bad_csv_rows=%d\r\n", bad_csv_rows);
    fprintf(fp, "bad_key_rows=%d\r\n", bad_key_rows);
    fprintf(fp, "h8_nodes=%d\r\n", h8->node_count);
    fprintf(fp, "h8_edges=%d\r\n", h8->edge_count);
    fprintf(fp, "h8_transpose_edges=%d\r\n", h8->transpose_edges);
    fprintf(fp, "h8_max_ply=%d\r\n", h8->max_ply);
    fprintf(fp, "wl_nodes=%d\r\n", wl->node_count);
    fprintf(fp, "wl_edges=%d\r\n", wl->edge_count);
    fprintf(fp, "wl_transpose_edges=%d\r\n", wl->transpose_edges);
    fprintf(fp, "wl_max_ply=%d\r\n", wl->max_ply);
    fprintf(fp, "wl33_nodes=%d\r\n", wl33->node_count);
    fprintf(fp, "wl33_edges=%d\r\n", wl33->edge_count);
    fprintf(fp, "wl33_transpose_edges=%d\r\n", wl33->transpose_edges);
    fprintf(fp, "wl33_max_ply=%d\r\n", wl33->max_ply);
    fprintf(fp, "wl_rule=keep root + ancestors + abs(value)>=10000 targets, including W*/L*\r\n");
    fprintf(fp, "wl33_rule=keep root + ancestors + abs(value)>10000 targets with total_ply_before<=33\r\n");
    fprintf(fp, "wl33_total_ply_before=(ply-1)+(30001-abs(value))\r\n");
    fprintf(fp, "depth_used_for_33=no\r\n");
    fprintf(fp, "symmetry_used=no\r\n");
    fclose(fp);
}

static int should_keep_wl_target(const TreeNode *t)
{
    return is_wl_value(t->orig_value);
}

static int should_keep_wl33_target(const TreeNode *t)
{
    int total;
    if (!is_finite_wl_value(t->orig_value)) return 0;
    total = total_before_from_node(t);
    return total >= 0 && total <= 33;
}

static void mark_with_ancestors(const TreeSet *src, unsigned char *mark, int (*target_fn)(const TreeNode *))
{
    int i;
    for (i = 0; i < src->node_count; i++) mark[i] = KEEP_NONE;
    if (src->root >= 0 && src->root < src->node_count) mark[src->root] = KEEP_ROOT;
    for (i = 0; i < src->node_count; i++) {
        int cur;
        if (!target_fn(&src->nodes[i])) continue;
        if (mark[i] == KEEP_NONE || mark[i] == KEEP_ANCESTOR) mark[i] = KEEP_TARGET;
        cur = src->nodes[i].parent;
        while (cur >= 0 && cur < src->node_count) {
            if (mark[cur] == KEEP_NONE) mark[cur] = KEEP_ANCESTOR;
            if (cur == src->root) {
                mark[cur] = KEEP_ROOT;
                break;
            }
            cur = src->nodes[cur].parent;
        }
    }
}

static void copy_filtered_tree(const TreeSet *src, TreeSet *dst, const unsigned char *mark, unsigned char **out_reason)
{
    int *map;
    unsigned char *reason;
    int i;
    tree_init(dst);
    map = (int *)xmalloc((size_t)src->node_count * sizeof(int));
    reason = (unsigned char *)xmalloc((size_t)(src->node_count > 0 ? src->node_count : 1));
    for (i = 0; i < src->node_count; i++) map[i] = -1;
    for (i = 0; i < src->node_count; i++) {
        if (mark[i] == KEEP_NONE) continue;
        tree_ensure_node_cap(dst);
        map[i] = dst->node_count;
        dst->nodes[dst->node_count] = src->nodes[i];
        dst->nodes[dst->node_count].parent = -1;
        dst->nodes[dst->node_count].first_child = -1;
        dst->nodes[dst->node_count].last_child = -1;
        dst->nodes[dst->node_count].left = -1;
        dst->nodes[dst->node_count].right = -1;
        dst->nodes[dst->node_count].first_edge = -1;
        dst->nodes[dst->node_count].last_edge = -1;
        dst->nodes[dst->node_count].next_ply = -1;
        dst->nodes[dst->node_count].hash_next = -1;
        dst->nodes[dst->node_count].child_count = 0;
        dst->nodes[dst->node_count].edge_count = 0;
        if ((int)dst->nodes[dst->node_count].ply > dst->max_ply) dst->max_ply = (int)dst->nodes[dst->node_count].ply;
        dst->node_count++;
    }
    if (src->root >= 0 && src->root < src->node_count) dst->root = map[src->root];
    for (i = 0; i < src->node_count; i++) {
        int m = map[i];
        int pold;
        if (m < 0) continue;
        pold = src->nodes[i].parent;
        if (pold >= 0 && pold < src->node_count && map[pold] >= 0) {
            tree_link_as_child(dst, map[pold], m);
        }
    }
    for (i = 0; i < src->edge_count; i++) {
        const TreeEdge *e = &src->edges[i];
        int p = map[e->parent];
        int c = map[e->child];
        if (p < 0 || c < 0) continue;
        tree_add_edge(dst, p, c, e->move_pos, e->is_transpose);
    }
    if (out_reason) {
        for (i = 0; i < src->node_count; i++) {
            if (map[i] >= 0) reason[map[i]] = mark[i];
        }
        *out_reason = reason;
    } else {
        free(reason);
    }
    free(map);
}

static void usage(void)
{
    printf("Usage:\n");
    printf("  build_h8_pipeline.exe rapfi_with_depth.csv\n");
    printf("Outputs:\n");
    printf("  h8.tree h8.csv h8_edges.csv\n");
    printf("  wl.tree wl.csv wl_edges.csv\n");
    printf("  wl33.tree wl33.csv wl33_edges.csv\n");
    printf("  h8_pipeline_summary.txt\n");
}

int main(int argc, char **argv)
{
    const char *input;
    TreeSet h8;
    TreeSet wl;
    TreeSet wl33;
    unsigned char *mark_wl;
    unsigned char *mark_wl33;
    unsigned char *reason_h8;
    unsigned char *reason_wl = NULL;
    unsigned char *reason_wl33 = NULL;
    int i;

    if (argc < 2) {
        usage();
        return 1;
    }
    input = argv[1];
    printf("loading source csv: %s\n", input);
    load_source_csv(input);
    printf("source rows: %d, duplicate source rows: %d, bad csv: %d, bad key: %d\n",
           src_count, duplicate_source_rows, bad_csv_rows, bad_key_rows);

    printf("building H8 tree without symmetry...\n");
    build_h8_tree(&h8);
    reason_h8 = (unsigned char *)xmalloc((size_t)(h8.node_count > 0 ? h8.node_count : 1));
    for (i = 0; i < h8.node_count; i++) reason_h8[i] = KEEP_TARGET;
    if (h8.root >= 0) reason_h8[h8.root] = KEEP_ROOT;
    write_tree_binary(&h8, "h8.tree");
    write_nodes_csv(&h8, "h8.csv", reason_h8);
    write_edges_csv(&h8, "h8_edges.csv");
    printf("h8: nodes=%d edges=%d transpose_edges=%d max_ply=%d\n", h8.node_count, h8.edge_count, h8.transpose_edges, h8.max_ply);

    printf("filtering W/L tree: abs(value)>=10000, keeping ancestors...\n");
    mark_wl = (unsigned char *)xmalloc((size_t)(h8.node_count > 0 ? h8.node_count : 1));
    mark_with_ancestors(&h8, mark_wl, should_keep_wl_target);
    copy_filtered_tree(&h8, &wl, mark_wl, &reason_wl);
    write_tree_binary(&wl, "wl.tree");
    write_nodes_csv(&wl, "wl.csv", reason_wl);
    write_edges_csv(&wl, "wl_edges.csv");
    printf("wl: nodes=%d edges=%d transpose_edges=%d max_ply=%d\n", wl.node_count, wl.edge_count, wl.transpose_edges, wl.max_ply);

    printf("filtering finite 33 tree: abs(value)>10000 and (ply-1)+(30001-abs(value))<=33, keeping ancestors...\n");
    mark_wl33 = (unsigned char *)xmalloc((size_t)(h8.node_count > 0 ? h8.node_count : 1));
    mark_with_ancestors(&h8, mark_wl33, should_keep_wl33_target);
    copy_filtered_tree(&h8, &wl33, mark_wl33, &reason_wl33);
    write_tree_binary(&wl33, "wl33.tree");
    write_nodes_csv(&wl33, "wl33.csv", reason_wl33);
    write_edges_csv(&wl33, "wl33_edges.csv");
    printf("wl33: nodes=%d edges=%d transpose_edges=%d max_ply=%d\n", wl33.node_count, wl33.edge_count, wl33.transpose_edges, wl33.max_ply);

    write_summary("h8_pipeline_summary.txt", &h8, &wl, &wl33);

    free(reason_h8);
    free(reason_wl);
    free(reason_wl33);
    free(mark_wl);
    free(mark_wl33);
    tree_free(&h8);
    tree_free(&wl);
    tree_free(&wl33);
    free(src_nodes);
    free(src_hash);
    printf("done.\n");
    return 0;
}
