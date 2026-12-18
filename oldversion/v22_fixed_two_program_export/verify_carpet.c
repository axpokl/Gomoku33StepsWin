#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <limits.h>
#include <time.h>

#define BOARD_SIZE 15
#define BOARD_CELLS 225
#define MASK_WORDS 4
#define LINE_BUF_SIZE 16384
#define KEY_BUF_SIZE 2048
#define ERROR_LIMIT 100000
#define DEFAULT_RADIUS 3
#define DEFAULT_RATIO_PERCENT 60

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
#define TREE_FILE_VERSION 6
#define TREE_MAGIC "G33TREE6"

typedef struct Node {
    uint64_t black[MASK_WORDS];
    uint64_t white[MASK_WORDS];
    int hash_next;
    int next_ply;
    int chosen_pos;
    int default_pos;
    int orig_value;
    int orig_depth;
    int calc_depth;
    unsigned short ply;
    unsigned short legal_count;
    unsigned short near_count;
    unsigned short near_found_count;
    unsigned short near_missing_count;
    unsigned short far_count;
    unsigned short far_found_count;
    unsigned short far_assumed_count;
    unsigned short child_found_count;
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
} Node;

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

typedef struct VcfMemoEntry {
    uint64_t black[MASK_WORDS];
    uint64_t white[MASK_WORDS];
    int limit;
    int depth;
    unsigned char side;
    unsigned char used;
    unsigned char reserved[2];
} VcfMemoEntry;

static VcfMemoEntry *vcf_cache = NULL;

static Node *nodes = NULL;
static int node_count = 0;
static int node_cap = 0;
static int *hash_table = NULL;
static int hash_size = 0;
static int *first_by_ply = NULL;
static int max_ply_seen = 0;
static int error_count = 0;
static int error_written = 0;
static int bad_key_count = 0;
static int duplicate_count = 0;
static int guide_original = 1;
static int defense_radius = DEFAULT_RADIUS;
static int default_ratio_percent = DEFAULT_RATIO_PERCENT;
static int strict_far = 0;
static FILE *err_fp = NULL;
static TreeNode *tree_nodes = NULL;
static int tree_count = 0;
static int tree_cap = 0;
static TreeEdge *tree_edges = NULL;
static int tree_edge_count = 0;
static int tree_edge_cap = 0;
static int tree_root = -1;
static int *pos_to_tree = NULL;
static int *tree_hash_table = NULL;
static int tree_hash_size = 0;
static int *tree_first_by_ply = NULL;
static int tree_max_ply_seen = 0;
static int tree_reachable_positions = 0;
static int tree_transpose_edges = 0;
static int tree_found_edges = 0;
static const char *tree_output_path = "tree.csv";
static const char *tree_binary_output_path = NULL;
static const char *tree_binary_input_path = NULL;
static int write_tree_file = 1;
static int write_tree_binary_file = 0;
static int vcf_enabled = 0;
static int vcf_max_ply = 35;
static int vcf_total_ply = 35;
static int vcf_skipped_over_total_ply = 0;
static int vcf_cache_bits = 20;
static int vcf_cache_size = 0;
static unsigned char *tree_vcf_win = NULL;
static int *tree_vcf_depth = NULL;
static int vcf_nodes_tested = 0;
static int vcf_nodes_win = 0;
static int vcf_target_nodes = 0;
static int vcf_cache_hits = 0;
static int vcf_cache_stores = 0;
static int vcf_node_limit_hits = 0;
static int progress_interval_sec = 5;
#define VCF_TARGET_WLEAVES 0
#define VCF_TARGET_LEAVES 1
#define VCF_TARGET_ALL 2
static int vcf_target_mode = VCF_TARGET_WLEAVES;
static time_t vcf_progress_start_time = 0;
static time_t vcf_progress_last_time = 0;
static int vcf_progress_total = 0;
static int vcf_original_tree_count = 0;
static int max_total_ply = 35;
static int prune_openings_enabled = 0;
static int prune_removed_nodes = 0;
static int prune_removed_edges = 0;
static int opening3[2][3] = { {112, 111, 95}, {112, 111, 96} };
static int record_vcf_branch = 0;
static int vcf_recorded_roots = 0;
static int vcf_added_nodes = 0;
static int vcf_added_edges = 0;
static int prune_h8_wl_enabled = 0;
static int prune_removed_unlabeled_nodes = 0;
static int prune_removed_reverse_label_nodes = 0;
static int vct_enabled = 0;
static int vct_max_ply = 35;
static int vct_total_ply = 35;
static int vct_skipped_over_total_ply = 0;
static int vct_cache_bits = 20;
static int vct_cache_size = 0;
static VcfMemoEntry *vct_cache = NULL;
static unsigned char *tree_vct_win = NULL;
static int *tree_vct_depth = NULL;
static int vct_nodes_tested = 0;
static int vct_nodes_win = 0;
static int vct_target_nodes = 0;
static int vct_cache_hits = 0;
static int vct_cache_stores = 0;
static int vct_node_limit_hits = 0;
static int vct_progress_total = 0;
static int vct_original_tree_count = 0;
static time_t vct_progress_start_time = 0;
static time_t vct_progress_last_time = 0;
static int vct_search_node_limit = 200000;
static int vct_current_nodes = 0;
static int vct_abort_search = 0;
static int vct_max_defenses = 16;
static int vct_max_attacks = 64;
static int trust_leaf_labels_enabled = 0;
static int extract_proof_tree_enabled = 0;
static int trusted_w_leaf_count = 0;
static int trusted_l_leaf_count = 0;
static int trusted_black_win_leaf_count = 0;
static int trusted_black_loss_leaf_count = 0;
static int trusted_other_leaf_count = 0;
static int trusted_internal_ignored_count = 0;
static int proof_root_win = 0;
static int proof_extracted = 0;
static int proof_tree_nodes = 0;
static int proof_tree_edges = 0;
static int proof_black_choice_nodes = 0;
static int proof_white_cover_nodes = 0;
static const char *fail_longest_output_path = NULL;
static int fail_longest_dump_enabled = 0;
static int fail_longest_dump_count = 0;
static int export_tree_raw_enabled = 0;
static int no_recompute_enabled = 0;
static int no_error_file_enabled = 0;
static const char *tree_edges_output_path = NULL;
static int write_tree_edges_output_file = 0;

int find_tree_edge_by_move(int tree_idx, int move_pos);
int find_tree_by_position(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side);

static void die(const char *msg)
{
    fprintf(stderr, "fatal: %s\n", msg);
    exit(1);
}

static void *xmalloc(size_t n)
{
    void *p = malloc(n);
    if (!p) die("out of memory");
    return p;
}

static void *xrealloc(void *p, size_t n)
{
    void *q = realloc(p, n);
    if (!q) die("out of memory");
    return q;
}

static void trim_crlf(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static void log_error(const char *tag, const char *key, const char *detail)
{
    error_count++;
    if (err_fp && error_written < ERROR_LIMIT) {
        fprintf(err_fp, "%s,%s,%s\r\n", tag ? tag : "", key ? key : "", detail ? detail : "");
        error_written++;
    }
}

static int next_power_two(int x)
{
    int p = 1;
    while (p < x && p < 0x40000000) p <<= 1;
    return p;
}

static void ensure_node_cap(void)
{
    if (node_count < node_cap) return;
    node_cap = node_cap ? node_cap * 2 : 1024;
    nodes = (Node *)xrealloc(nodes, (size_t)node_cap * sizeof(Node));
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
    snprintf(out, 16, "%c%d", 'a' + x, y);
}

static int parse_coord_token(const char *s, int *used, int *pos)
{
    int i = 0;
    if (!isalpha((unsigned char)s[i])) return 0;
    i++;
    if (!isdigit((unsigned char)s[i])) return 0;
    while (isdigit((unsigned char)s[i])) i++;
    if (!coord_to_pos_text(s, i, pos)) return 0;
    if (used) *used = i;
    return 1;
}

static int parse_opening3_string(const char *s)
{
    int k;
    const char *p = s;
    for (k = 0; k < 2; k++) {
        int m;
        for (m = 0; m < 3; m++) {
            int used;
            int pos;
            while (*p == ' ' || *p == '\t') p++;
            if (!parse_coord_token(p, &used, &pos)) return 0;
            opening3[k][m] = pos;
            p += used;
        }
        while (*p == ' ' || *p == '\t') p++;
        if (k == 0) {
            if (*p != ',') return 0;
            p++;
        }
    }
    while (*p == ' ' || *p == '\t') p++;
    return *p == '\0';
}

static int count_mask_bits(const uint64_t mask[MASK_WORDS])
{
    int i;
    int n = 0;
    for (i = 0; i < MASK_WORDS; i++) {
        uint64_t x = mask[i];
        while (x) {
            x &= x - 1;
            n++;
        }
    }
    return n;
}

static int parse_coord_list(const char *s, uint64_t own[MASK_WORDS], const uint64_t other[MASK_WORDS], int *count)
{
    int i = 0;
    int n = 0;
    while (s[i]) {
        int start;
        int pos;
        if (!isalpha((unsigned char)s[i])) return 0;
        start = i;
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
    int n = snprintf(out + *used, out_size - *used, "%s", s);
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

static int is_near_black(const uint64_t black[MASK_WORDS], int pos)
{
    int x = pos % BOARD_SIZE;
    int y = pos / BOARD_SIZE;
    int p;
    for (p = 0; p < BOARD_CELLS; p++) {
        int bx;
        int by;
        int dx;
        int dy;
        if (!bit_test(black, p)) continue;
        bx = p % BOARD_SIZE;
        by = p / BOARD_SIZE;
        dx = x > bx ? x - bx : bx - x;
        dy = y > by ? y - by : by - y;
        if (dx <= defense_radius && dy <= defense_radius) return 1;
    }
    return 0;
}


static int is_near_black_local(const uint64_t black[MASK_WORDS], int pos, int radius)
{
    int x = pos % BOARD_SIZE;
    int y = pos / BOARD_SIZE;
    int dx;
    int dy;
    for (dy = -radius; dy <= radius; dy++) {
        int ny = y + dy;
        if (ny < 0 || ny >= BOARD_SIZE) continue;
        for (dx = -radius; dx <= radius; dx++) {
            int nx = x + dx;
            if (nx < 0 || nx >= BOARD_SIZE) continue;
            if (bit_test(black, ny * BOARD_SIZE + nx)) return 1;
        }
    }
    return 0;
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

static int masks_equal(const uint64_t a[MASK_WORDS], const uint64_t b[MASK_WORDS])
{
    int i;
    for (i = 0; i < MASK_WORDS; i++) if (a[i] != b[i]) return 0;
    return 1;
}

static void init_hash(int expected)
{
    int i;
    hash_size = next_power_two(expected * 2 + 1);
    hash_table = (int *)xmalloc((size_t)hash_size * sizeof(int));
    for (i = 0; i < hash_size; i++) hash_table[i] = -1;
}

static int hash_find_masks(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side)
{
    uint64_t h = hash_masks(black, white, side);
    int bucket = (int)(h & (uint64_t)(hash_size - 1));
    int idx = hash_table[bucket];
    while (idx >= 0) {
        if (nodes[idx].side == side && masks_equal(nodes[idx].black, black) && masks_equal(nodes[idx].white, white)) return idx;
        idx = nodes[idx].hash_next;
    }
    return -1;
}

static void hash_insert(int idx)
{
    uint64_t h = hash_masks(nodes[idx].black, nodes[idx].white, nodes[idx].side);
    int bucket = (int)(h & (uint64_t)(hash_size - 1));
    nodes[idx].hash_next = hash_table[bucket];
    hash_table[bucket] = idx;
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

static void load_csv(const char *path)
{
    FILE *fp;
    char line[LINE_BUF_SIZE];
    int expected;
    int i;
    expected = count_lines_fast(path);
    init_hash(expected);
    first_by_ply = (int *)xmalloc((size_t)(BOARD_CELLS + 1) * sizeof(int));
    for (i = 0; i <= BOARD_CELLS; i++) first_by_ply[i] = -1;
    fp = fopen(path, "rb");
    if (!fp) die("cannot open input file");
    if (!fgets(line, sizeof(line), fp)) die("empty input file");
    while (fgets(line, sizeof(line), fp)) {
        char *field[7];
        uint64_t black[MASK_WORDS];
        uint64_t white[MASK_WORDS];
        int ply;
        int side;
        int terminal;
        int legal_count;
        int idx;
        trim_crlf(line);
        if (!line[0]) continue;
        if (!split_csv_7(line, field)) {
            log_error("bad_csv", "", "cannot split csv line");
            continue;
        }
        if (!parse_key_info(field[1], black, white, &ply, &side, &terminal, &legal_count)) {
            bad_key_count++;
            log_error("bad_key", field[1], "invalid key or illegal moves");
            continue;
        }
        ensure_node_cap();
        idx = node_count++;
        memset(&nodes[idx], 0, sizeof(Node));
        copy_mask(nodes[idx].black, black);
        copy_mask(nodes[idx].white, white);
        nodes[idx].hash_next = -1;
        nodes[idx].next_ply = -1;
        nodes[idx].chosen_pos = -1;
        nodes[idx].default_pos = -1;
        nodes[idx].orig_value = atoi(field[3]);
        nodes[idx].orig_depth = atoi(field[4]);
        nodes[idx].calc_depth = -1;
        nodes[idx].ply = (unsigned short)ply;
        nodes[idx].legal_count = (unsigned short)legal_count;
        nodes[idx].side = (unsigned char)side;
        nodes[idx].terminal = (unsigned char)terminal;
        nodes[idx].bound = (unsigned char)parse_bound(field[5]);
        nodes[idx].label = (unsigned char)parse_label(field[2]);
        if (hash_find_masks(nodes[idx].black, nodes[idx].white, nodes[idx].side) >= 0) {
            duplicate_count++;
            nodes[idx].duplicate = 1;
            log_error("duplicate_key", field[1], "duplicate position ignored in hash");
        } else {
            hash_insert(idx);
        }
        nodes[idx].next_ply = first_by_ply[ply];
        first_by_ply[ply] = idx;
        if (ply > max_ply_seen) max_ply_seen = ply;
    }
    fclose(fp);
}

static int child_score_by_original(int parent, int child)
{
    int pdep = nodes[parent].orig_depth;
    int cdep = nodes[child].orig_depth;
    if (!guide_original) return 0;
    if (pdep <= 0 || cdep <= 0) return 1000000;
    if (cdep <= pdep) return cdep;
    return 500000 + cdep;
}

static int ratio_ok(int count, int total)
{
    if (total <= 0) return 0;
    return count * 100 >= total * default_ratio_percent;
}

static void recompute_marks(void)
{
    int ply;
    for (ply = max_ply_seen; ply >= 0; ply--) {
        int idx;
        for (idx = first_by_ply[ply]; idx >= 0; idx = nodes[idx].next_ply) {
            Node *n = &nodes[idx];
            int pos;
            if (n->duplicate) {
                n->calc = CALC_FAIL;
                n->calc_depth = -1;
                continue;
            }
            if (n->terminal == TERM_BLACK) {
                n->calc = CALC_BWIN;
                n->calc_depth = 0;
                continue;
            }
            if (n->terminal == TERM_WHITE || n->terminal == TERM_BOTH) {
                n->calc = CALC_FAIL;
                n->calc_depth = -1;
                continue;
            }
            if (n->side == SIDE_BLACK) {
                int best = INT_MAX;
                int best_child = -1;
                int best_pos = -1;
                int best_orig_score = INT_MAX;
                for (pos = 0; pos < BOARD_CELLS; pos++) {
                    uint64_t b2[MASK_WORDS];
                    int child;
                    int d;
                    int orig_score;
                    if (bit_test(n->black, pos) || bit_test(n->white, pos)) continue;
                    copy_mask(b2, n->black);
                    bit_set(b2, pos);
                    child = hash_find_masks(b2, n->white, SIDE_WHITE);
                    if (child < 0 || nodes[child].duplicate) continue;
                    n->child_found_count++;
                    if (nodes[child].calc != CALC_BWIN || nodes[child].calc_depth < 0) continue;
                    d = nodes[child].calc_depth + 1;
                    orig_score = child_score_by_original(idx, child);
                    if (best_child < 0 || d < best || (d == best && orig_score < best_orig_score)) {
                        best = d;
                        best_child = child;
                        best_pos = pos;
                        best_orig_score = orig_score;
                    }
                }
                if (guide_original && n->orig_depth > 0 && best_child >= 0 && best > n->orig_depth) {
                    int guided_child = -1;
                    int guided_pos = -1;
                    int guided_orig = INT_MAX;
                    int guided_depth = INT_MAX;
                    for (pos = 0; pos < BOARD_CELLS; pos++) {
                        uint64_t b2[MASK_WORDS];
                        int child;
                        int od;
                        int d;
                        if (bit_test(n->black, pos) || bit_test(n->white, pos)) continue;
                        copy_mask(b2, n->black);
                        bit_set(b2, pos);
                        child = hash_find_masks(b2, n->white, SIDE_WHITE);
                        if (child < 0 || nodes[child].duplicate) continue;
                        if (nodes[child].calc != CALC_BWIN || nodes[child].calc_depth < 0) continue;
                        od = nodes[child].orig_depth;
                        d = nodes[child].calc_depth + 1;
                        if (od > 0 && od < guided_orig) {
                            guided_orig = od;
                            guided_depth = d;
                            guided_child = child;
                            guided_pos = pos;
                        }
                    }
                    if (guided_child >= 0) {
                        best_child = guided_child;
                        best_pos = guided_pos;
                        best = guided_depth;
                    }
                }
                if (best_child >= 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = best;
                    n->chosen_pos = best_pos;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                }
            } else {
                int ok = 1;
                int worst = -1;
                int near_missing = 0;
                int near_found = 0;
                int near_total = 0;
                int far_total = 0;
                int far_found = 0;
                int far_assumed = 0;
                int far_explicit_fail = 0;
                int default_count[BOARD_CELLS];
                int default_total = 0;
                int default_pos = -1;
                int default_best_count = 0;
                for (pos = 0; pos < BOARD_CELLS; pos++) default_count[pos] = 0;

                for (pos = 0; pos < BOARD_CELLS; pos++) {
                    uint64_t w2[MASK_WORDS];
                    int child;
                    int near;
                    if (bit_test(n->black, pos) || bit_test(n->white, pos)) continue;
                    near = is_near_black(n->black, pos);
                    if (near) near_total++;
                    else far_total++;
                    copy_mask(w2, n->white);
                    bit_set(w2, pos);
                    child = hash_find_masks(n->black, w2, SIDE_BLACK);
                    if (child < 0 || nodes[child].duplicate) {
                        if (near) {
                            ok = 0;
                            near_missing++;
                        } else {
                            far_assumed++;
                        }
                        continue;
                    }
                    if (near) near_found++;
                    else far_found++;
                    if (nodes[child].calc != CALC_BWIN || nodes[child].calc_depth < 0) {
                        if (near || strict_far) ok = 0;
                        else far_explicit_fail = 1;
                        continue;
                    }
                    if (near && nodes[child].chosen_pos >= 0) {
                        default_count[nodes[child].chosen_pos]++;
                        default_total++;
                    }
                    if (near && nodes[child].calc_depth > worst) worst = nodes[child].calc_depth;
                }

                for (pos = 0; pos < BOARD_CELLS; pos++) {
                    if (default_count[pos] > default_best_count) {
                        default_best_count = default_count[pos];
                        default_pos = pos;
                    }
                }

                n->near_count = near_total > USHRT_MAX ? USHRT_MAX : (unsigned short)near_total;
                n->near_found_count = near_found > USHRT_MAX ? USHRT_MAX : (unsigned short)near_found;
                n->near_missing_count = near_missing > USHRT_MAX ? USHRT_MAX : (unsigned short)near_missing;
                n->far_count = far_total > USHRT_MAX ? USHRT_MAX : (unsigned short)far_total;
                n->far_found_count = far_found > USHRT_MAX ? USHRT_MAX : (unsigned short)far_found;
                n->far_assumed_count = far_assumed > USHRT_MAX ? USHRT_MAX : (unsigned short)far_assumed;
                n->child_found_count = (near_found + far_found) > USHRT_MAX ? USHRT_MAX : (unsigned short)(near_found + far_found);
                n->default_count = default_best_count > USHRT_MAX ? USHRT_MAX : (unsigned short)default_best_count;
                n->default_total = default_total > USHRT_MAX ? USHRT_MAX : (unsigned short)default_total;
                n->default_pos = default_pos;
                n->far_explicit_fail = far_explicit_fail ? 1 : 0;
                if (far_total > 0) {
                    if (default_pos >= 0 && ratio_ok(default_best_count, default_total)) {
                        n->used_default = 1;
                    } else if (far_assumed > 0 || far_explicit_fail) {
                        ok = 0;
                    }
                }
                if (ok) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = worst >= 0 ? worst + 1 : 1;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                }
            }
        }
    }
}

static const char *calc_name(int calc)
{
    return calc == CALC_BWIN ? "bwin" : "fail";
}

static const char *calc_name_raw(int calc)
{
    if (calc == CALC_BWIN) return "bwin";
    if (calc == CALC_FAIL) return "fail";
    return "unknown";
}

static int is_nul_path(const char *path)
{
    if (!path) return 0;
    if (strcmp(path, "NUL") == 0 || strcmp(path, "nul") == 0) return 1;
    if (strcmp(path, "/dev/null") == 0) return 1;
    return 0;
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

static const char *vcf_target_name(void)
{
    switch (vcf_target_mode) {
    case VCF_TARGET_ALL: return "all";
    case VCF_TARGET_LEAVES: return "leaves";
    default: return "wleaves";
    }
}

static void ensure_tree_cap(void)
{
    if (tree_count < tree_cap) return;
    tree_cap = tree_cap ? tree_cap * 2 : 1024;
    tree_nodes = (TreeNode *)xrealloc(tree_nodes, (size_t)tree_cap * sizeof(TreeNode));
}

static void ensure_tree_edge_cap(void)
{
    if (tree_edge_count < tree_edge_cap) return;
    tree_edge_cap = tree_edge_cap ? tree_edge_cap * 2 : 1024;
    tree_edges = (TreeEdge *)xrealloc(tree_edges, (size_t)tree_edge_cap * sizeof(TreeEdge));
}

static int tree_add_edge(int parent, int child, int move_pos, int is_transpose)
{
    TreeEdge *e;
    int idx;
    if (parent < 0 || parent >= tree_count) return -1;
    if (child < 0 || child >= tree_count) return -1;
    ensure_tree_edge_cap();
    idx = tree_edge_count++;
    e = &tree_edges[idx];
    memset(e, 0, sizeof(TreeEdge));
    e->parent = parent;
    e->child = child;
    e->move_pos = move_pos;
    e->next = -1;
    e->left = tree_nodes[parent].last_edge;
    e->right = -1;
    e->is_transpose = is_transpose ? 1 : 0;
    if (tree_nodes[parent].last_edge >= 0) {
        tree_edges[tree_nodes[parent].last_edge].right = idx;
        tree_edges[tree_nodes[parent].last_edge].next = idx;
    } else {
        tree_nodes[parent].first_edge = idx;
    }
    tree_nodes[parent].last_edge = idx;
    tree_nodes[parent].edge_count++;
    return idx;
}

static int tree_add_node(int pos_idx, int parent, int move_pos)
{
    TreeNode *t;
    Node *n;
    int idx;
    ensure_tree_cap();
    idx = tree_count++;
    t = &tree_nodes[idx];
    n = &nodes[pos_idx];
    memset(t, 0, sizeof(TreeNode));
    copy_mask(t->black, n->black);
    copy_mask(t->white, n->white);
    t->pos_idx = pos_idx;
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
    t->chosen_pos = n->chosen_pos;
    t->default_pos = n->default_pos;
    t->orig_value = n->orig_value;
    t->orig_depth = n->orig_depth;
    t->calc_depth = n->calc_depth;
    t->child_count = 0;
    t->edge_count = 0;
    t->ply = n->ply;
    t->legal_count = n->legal_count;
    t->near_count = n->near_count;
    t->near_found_count = n->near_found_count;
    t->near_missing_count = n->near_missing_count;
    t->far_count = n->far_count;
    t->far_found_count = n->far_found_count;
    t->far_assumed_count = n->far_assumed_count;
    t->default_count = n->default_count;
    t->default_total = n->default_total;
    t->side = n->side;
    t->terminal = n->terminal;
    t->bound = n->bound;
    t->label = n->label;
    t->calc = n->calc;
    t->duplicate = n->duplicate;
    t->used_default = n->used_default;
    t->far_explicit_fail = n->far_explicit_fail;
    if (parent >= 0) {
        TreeNode *p = &tree_nodes[parent];
        t->left = p->last_child;
        if (p->last_child >= 0) tree_nodes[p->last_child].right = idx;
        else p->first_child = idx;
        p->last_child = idx;
        p->child_count++;
    }
    return idx;
}


static void tree_link_child(int parent, int child)
{
    TreeNode *p;
    TreeNode *c;
    if (parent < 0 || parent >= tree_count) return;
    if (child < 0 || child >= tree_count) return;
    p = &tree_nodes[parent];
    c = &tree_nodes[child];
    if (c->parent >= 0) return;
    c->parent = parent;
    c->left = p->last_child;
    c->right = -1;
    if (p->last_child >= 0) tree_nodes[p->last_child].right = child;
    else p->first_child = child;
    p->last_child = child;
    p->child_count++;
}

static void tree_hash_insert_one(int idx)
{
    uint64_t h;
    int bucket;
    if (!tree_hash_table || tree_hash_size <= 0) return;
    h = hash_masks(tree_nodes[idx].black, tree_nodes[idx].white, tree_nodes[idx].side);
    bucket = (int)(h & (uint64_t)(tree_hash_size - 1));
    tree_nodes[idx].hash_next = tree_hash_table[bucket];
    tree_hash_table[bucket] = idx;
}

static int tree_add_raw_node(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int parent, int move_pos)
{
    TreeNode *t;
    int idx;
    int bc;
    int wc;
    int terminal;
    ensure_tree_cap();
    idx = tree_count++;
    t = &tree_nodes[idx];
    memset(t, 0, sizeof(TreeNode));
    copy_mask(t->black, black);
    copy_mask(t->white, white);
    bc = count_mask_bits(black);
    wc = count_mask_bits(white);
    if (has_five_mask(black) && has_five_mask(white)) terminal = TERM_BOTH;
    else if (has_five_mask(black)) terminal = TERM_BLACK;
    else if (has_five_mask(white)) terminal = TERM_WHITE;
    else terminal = TERM_NONE;
    t->pos_idx = -1;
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
    t->orig_value = 0;
    t->orig_depth = 0;
    t->calc_depth = -1;
    t->child_count = 0;
    t->edge_count = 0;
    t->ply = (unsigned short)(bc + wc);
    t->legal_count = terminal == TERM_NONE ? (unsigned short)(BOARD_CELLS - bc - wc) : 0;
    t->side = (unsigned char)side;
    t->terminal = (unsigned char)terminal;
    t->bound = BOUND_NONE;
    t->label = LABEL_OTHER;
    t->calc = CALC_UNKNOWN;
    t->duplicate = 0;
    t->used_default = 0;
    t->far_explicit_fail = 0;
    if (parent >= 0) tree_link_child(parent, idx);
    if (t->ply > tree_max_ply_seen) tree_max_ply_seen = t->ply;
    return idx;
}

static int tree_get_or_add_child(int parent, const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int move_pos)
{
    int edge;
    int child;
    int is_new = 0;
    if (parent >= 0) {
        edge = find_tree_edge_by_move(parent, move_pos);
        if (edge >= 0) return tree_edges[edge].child;
    }
    child = find_tree_by_position(black, white, side);
    if (child < 0) {
        child = tree_add_raw_node(black, white, side, parent, move_pos);
        tree_hash_insert_one(child);
        is_new = 1;
        vcf_added_nodes++;
    }
    if (parent >= 0) {
        tree_add_edge(parent, child, move_pos, is_new ? 0 : 1);
        vcf_added_edges++;
        if (is_new) tree_link_child(parent, child);
    }
    return child;
}

static int find_child_position_index(int pos_idx, int move_pos)
{
    Node *n = &nodes[pos_idx];
    if (move_pos < 0 || move_pos >= BOARD_CELLS) return -1;
    if (bit_test(n->black, move_pos) || bit_test(n->white, move_pos)) return -1;
    if (n->side == SIDE_BLACK) {
        uint64_t b2[MASK_WORDS];
        copy_mask(b2, n->black);
        bit_set(b2, move_pos);
        return hash_find_masks(b2, n->white, SIDE_WHITE);
    } else {
        uint64_t w2[MASK_WORDS];
        copy_mask(w2, n->white);
        bit_set(w2, move_pos);
        return hash_find_masks(n->black, w2, SIDE_BLACK);
    }
}

int find_tree_child_by_move(int tree_idx, int move_pos)
{
    int ch;
    if (tree_idx < 0 || tree_idx >= tree_count) return -1;
    for (ch = tree_nodes[tree_idx].first_child; ch >= 0; ch = tree_nodes[ch].right) {
        if (tree_nodes[ch].move_pos == move_pos) return ch;
    }
    return -1;
}

static int build_tree_from_positions(void)
{
    uint64_t black[MASK_WORDS];
    uint64_t white[MASK_WORDS];
    int root_pos;
    int root_idx;
    int root_tree;
    int *queue;
    int head = 0;
    int tail = 0;
    int i;
    int k;

    tree_count = 0;
    tree_edge_count = 0;
    tree_root = -1;
    tree_reachable_positions = 0;
    tree_transpose_edges = 0;
    tree_found_edges = 0;

    if (pos_to_tree) free(pos_to_tree);
    pos_to_tree = (int *)xmalloc((size_t)node_count * sizeof(int));
    for (i = 0; i < node_count; i++) pos_to_tree[i] = -1;

    for (i = 0; i < MASK_WORDS; i++) {
        black[i] = 0;
        white[i] = 0;
    }
    root_pos = (8 - 1) * BOARD_SIZE + ('h' - 'a');
    bit_set(black, root_pos);
    root_idx = hash_find_masks(black, white, SIDE_WHITE);
    if (root_idx < 0) {
        log_error("tree_root_missing", "f-15-15-h8--w", "center black root is not in database");
        return 0;
    }

    queue = (int *)xmalloc((size_t)node_count * sizeof(int));
    root_tree = tree_add_node(root_idx, -1, root_pos);
    tree_root = root_tree;
    pos_to_tree[root_idx] = root_tree;
    queue[tail++] = root_tree;

    while (head < tail) {
        int t = queue[head++];
        int pos_idx = tree_nodes[t].pos_idx;
        Node *n = &nodes[pos_idx];
        if (n->terminal != TERM_NONE) continue;
        for (k = 0; k < BOARD_CELLS; k++) {
            int child_idx;
            int child_tree;
            if (bit_test(n->black, k) || bit_test(n->white, k)) continue;
            child_idx = find_child_position_index(pos_idx, k);
            if (child_idx < 0 || nodes[child_idx].duplicate) continue;
            tree_found_edges++;
            if (pos_to_tree[child_idx] >= 0) {
                tree_add_edge(t, pos_to_tree[child_idx], k, 1);
                tree_transpose_edges++;
                continue;
            }
            child_tree = tree_add_node(child_idx, t, k);
            tree_add_edge(t, child_tree, k, 0);
            pos_to_tree[child_idx] = child_tree;
            queue[tail++] = child_tree;
        }
    }

    tree_reachable_positions = tree_count;
    free(queue);
    return tree_count;
}

static void export_tree_to_positions(void)
{
    int i;
    for (i = 0; i < tree_count; i++) {
        TreeNode *t = &tree_nodes[i];
        Node *n;
        if (t->pos_idx < 0 || t->pos_idx >= node_count) continue;
        n = &nodes[t->pos_idx];
        n->chosen_pos = t->chosen_pos;
        n->default_pos = t->default_pos;
        n->calc = t->calc;
        n->calc_depth = t->calc_depth;
        n->used_default = t->used_default;
        n->far_explicit_fail = t->far_explicit_fail;
    }
}

static void free_tree_hash(void)
{
    if (tree_hash_table) free(tree_hash_table);
    tree_hash_table = NULL;
    tree_hash_size = 0;
}

static void init_tree_hash(int expected)
{
    int i;
    free_tree_hash();
    tree_hash_size = next_power_two(expected * 2 + 1);
    tree_hash_table = (int *)xmalloc((size_t)tree_hash_size * sizeof(int));
    for (i = 0; i < tree_hash_size; i++) tree_hash_table[i] = -1;
}

static int tree_hash_find_masks(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side)
{
    uint64_t h;
    int bucket;
    int idx;
    if (!tree_hash_table || tree_hash_size <= 0) return -1;
    h = hash_masks(black, white, side);
    bucket = (int)(h & (uint64_t)(tree_hash_size - 1));
    idx = tree_hash_table[bucket];
    while (idx >= 0) {
        if (tree_nodes[idx].side == side && masks_equal(tree_nodes[idx].black, black) && masks_equal(tree_nodes[idx].white, white)) return idx;
        idx = tree_nodes[idx].hash_next;
    }
    return -1;
}

static void build_tree_hash(void)
{
    int i;
    init_tree_hash(tree_count > 0 ? tree_count : 1024);
    for (i = 0; i < tree_count; i++) {
        uint64_t h = hash_masks(tree_nodes[i].black, tree_nodes[i].white, tree_nodes[i].side);
        int bucket = (int)(h & (uint64_t)(tree_hash_size - 1));
        tree_nodes[i].hash_next = tree_hash_table[bucket];
        tree_hash_table[bucket] = i;
    }
}

static void build_tree_ply_index(void)
{
    int i;
    if (tree_first_by_ply) free(tree_first_by_ply);
    tree_first_by_ply = (int *)xmalloc((size_t)(BOARD_CELLS + 1) * sizeof(int));
    for (i = 0; i <= BOARD_CELLS; i++) tree_first_by_ply[i] = -1;
    tree_max_ply_seen = 0;
    for (i = 0; i < tree_count; i++) {
        int ply = tree_nodes[i].ply;
        if (ply < 0 || ply > BOARD_CELLS) continue;
        tree_nodes[i].next_ply = tree_first_by_ply[ply];
        tree_first_by_ply[ply] = i;
        if (ply > tree_max_ply_seen) tree_max_ply_seen = ply;
    }
}

static void rebuild_tree_indexes(void)
{
    build_tree_hash();
    build_tree_ply_index();
}

static int tree_opening_allowed(int idx)
{
    int rev[BOARD_CELLS];
    int path[BOARD_CELLS];
    int n = 0;
    int i;
    int cur;
    int k;
    if (idx < 0 || idx >= tree_count) return 0;
    if ((int)tree_nodes[idx].ply > max_total_ply) return 0;
    cur = idx;
    while (cur >= 0 && n < BOARD_CELLS) {
        rev[n++] = tree_nodes[cur].move_pos;
        cur = tree_nodes[cur].parent;
    }
    for (i = 0; i < n; i++) path[i] = rev[n - 1 - i];
    if (n <= 0) return 0;
    for (k = 0; k < 2; k++) {
        int ok = 1;
        int m;
        int check = n < 3 ? n : 3;
        for (m = 0; m < check; m++) {
            if (path[m] != opening3[k][m]) {
                ok = 0;
                break;
            }
        }
        if (ok) return 1;
    }
    return 0;
}

static void prune_tree_openings_and_ply(void)
{
    TreeNode *old_nodes = tree_nodes;
    TreeEdge *old_edges = tree_edges;
    int old_count = tree_count;
    int old_edge_count = tree_edge_count;
    int old_root = tree_root;
    int *map;
    int i;
    int kept = 0;
    int trans = 0;

    if (tree_count <= 0) return;
    map = (int *)xmalloc((size_t)old_count * sizeof(int));
    for (i = 0; i < old_count; i++) map[i] = -1;

    for (i = 0; i < old_count; i++) {
        if (!tree_opening_allowed(i)) continue;
        map[i] = -2;
    }

    tree_nodes = NULL;
    tree_edges = NULL;
    tree_count = 0;
    tree_cap = 0;
    tree_edge_count = 0;
    tree_edge_cap = 0;
    tree_root = -1;

    for (i = 0; i < old_count; i++) {
        if (map[i] != -2) continue;
        ensure_tree_cap();
        map[i] = tree_count;
        tree_nodes[tree_count] = old_nodes[i];
        tree_nodes[tree_count].parent = -1;
        tree_nodes[tree_count].first_child = -1;
        tree_nodes[tree_count].last_child = -1;
        tree_nodes[tree_count].left = -1;
        tree_nodes[tree_count].right = -1;
        tree_nodes[tree_count].first_edge = -1;
        tree_nodes[tree_count].last_edge = -1;
        tree_nodes[tree_count].next_ply = -1;
        tree_nodes[tree_count].hash_next = -1;
        tree_nodes[tree_count].child_count = 0;
        tree_nodes[tree_count].edge_count = 0;
        tree_count++;
        kept++;
    }

    if (old_root >= 0 && old_root < old_count) tree_root = map[old_root];
    for (i = 0; i < old_edge_count; i++) {
        int p = map[old_edges[i].parent];
        int c = map[old_edges[i].child];
        int is_transpose;
        if (p < 0 || c < 0) continue;
        is_transpose = old_edges[i].is_transpose ? 1 : 0;
        tree_add_edge(p, c, old_edges[i].move_pos, is_transpose);
        if (!is_transpose) tree_link_child(p, c);
        if (is_transpose) trans++;
    }

    prune_removed_nodes = old_count - kept;
    prune_removed_edges = old_edge_count - tree_edge_count;
    tree_transpose_edges = trans;
    tree_found_edges = tree_edge_count;
    tree_reachable_positions = tree_count;
    rebuild_tree_indexes();

    free(map);
    free(old_nodes);
    free(old_edges);
}

static int label_is_wl(int label)
{
    return label == LABEL_W || label == LABEL_L;
}

static int label_is_black_proof_win(const TreeNode *t)
{
    if (!t) return 0;
    if (t->side == SIDE_WHITE && t->label == LABEL_W) return 1;
    if (t->side == SIDE_BLACK && t->label == LABEL_L) return 1;
    return 0;
}

static int label_is_black_proof_loss(const TreeNode *t)
{
    if (!t) return 0;
    if (t->side == SIDE_WHITE && t->label == LABEL_L) return 1;
    if (t->side == SIDE_BLACK && t->label == LABEL_W) return 1;
    return 0;
}

static int h8_pos(void)
{
    return (8 - 1) * BOARD_SIZE + ('h' - 'a');
}

static int tree_h8_wl_allowed(int idx)
{
    int cur;
    if (idx < 0 || idx >= tree_count) return 0;
    cur = idx;
    while (cur >= 0) {
        TreeNode *t = &tree_nodes[cur];
        if ((int)t->ply > max_total_ply) return 0;
        if (!label_is_black_proof_win(t)) return 0;
        if (t->parent < 0) {
            if (cur != tree_root) return 0;
            if (t->move_pos != h8_pos()) return 0;
            return 1;
        }
        cur = t->parent;
    }
    return 0;
}

static void prune_tree_h8_wl_and_ply(void)
{
    TreeNode *old_nodes = tree_nodes;
    TreeEdge *old_edges = tree_edges;
    int old_count = tree_count;
    int old_edge_count = tree_edge_count;
    int old_root = tree_root;
    int *map;
    int i;
    int kept = 0;
    int trans = 0;

    if (tree_count <= 0) return;
    map = (int *)xmalloc((size_t)old_count * sizeof(int));
    for (i = 0; i < old_count; i++) map[i] = -1;

    for (i = 0; i < old_count; i++) {
        if (!tree_h8_wl_allowed(i)) continue;
        map[i] = -2;
    }

    prune_removed_unlabeled_nodes = 0;
    prune_removed_reverse_label_nodes = 0;
    for (i = 0; i < old_count; i++) {
        if (map[i] == -2) continue;
        if ((int)old_nodes[i].ply <= max_total_ply && !label_is_wl(old_nodes[i].label)) prune_removed_unlabeled_nodes++;
        if ((int)old_nodes[i].ply <= max_total_ply && label_is_black_proof_loss(&old_nodes[i])) prune_removed_reverse_label_nodes++;
    }

    tree_nodes = NULL;
    tree_edges = NULL;
    tree_count = 0;
    tree_cap = 0;
    tree_edge_count = 0;
    tree_edge_cap = 0;
    tree_root = -1;

    for (i = 0; i < old_count; i++) {
        if (map[i] != -2) continue;
        ensure_tree_cap();
        map[i] = tree_count;
        tree_nodes[tree_count] = old_nodes[i];
        tree_nodes[tree_count].parent = -1;
        tree_nodes[tree_count].first_child = -1;
        tree_nodes[tree_count].last_child = -1;
        tree_nodes[tree_count].left = -1;
        tree_nodes[tree_count].right = -1;
        tree_nodes[tree_count].first_edge = -1;
        tree_nodes[tree_count].last_edge = -1;
        tree_nodes[tree_count].next_ply = -1;
        tree_nodes[tree_count].hash_next = -1;
        tree_nodes[tree_count].child_count = 0;
        tree_nodes[tree_count].edge_count = 0;
        tree_count++;
        kept++;
    }

    if (old_root >= 0 && old_root < old_count) tree_root = map[old_root];
    for (i = 0; i < old_edge_count; i++) {
        int p = map[old_edges[i].parent];
        int c = map[old_edges[i].child];
        int is_transpose;
        if (p < 0 || c < 0) continue;
        is_transpose = old_edges[i].is_transpose ? 1 : 0;
        tree_add_edge(p, c, old_edges[i].move_pos, is_transpose);
        if (!is_transpose) tree_link_child(p, c);
        if (is_transpose) trans++;
    }

    prune_removed_nodes = old_count - kept;
    prune_removed_edges = old_edge_count - tree_edge_count;
    tree_transpose_edges = trans;
    tree_found_edges = tree_edge_count;
    tree_reachable_positions = tree_count;
    rebuild_tree_indexes();
    free(map);
    free(old_nodes);
    free(old_edges);
}

int find_tree_by_position(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side)
{
    return tree_hash_find_masks(black, white, side);
}

int find_tree_edge_by_move(int tree_idx, int move_pos)
{
    int e;
    if (tree_idx < 0 || tree_idx >= tree_count) return -1;
    for (e = tree_nodes[tree_idx].first_edge; e >= 0; e = tree_edges[e].next) {
        if (tree_edges[e].move_pos == move_pos) return e;
    }
    return -1;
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
    h.tree_count = tree_count;
    h.edge_count = tree_edge_count;
    h.tree_root = tree_root;
    h.max_ply = tree_max_ply_seen > 0 ? tree_max_ply_seen : max_ply_seen;
    h.defense_radius = defense_radius;
    h.default_ratio_percent = default_ratio_percent;
    h.strict_far = strict_far;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open binary tree output file");
    if (fwrite(&h, sizeof(h), 1, fp) != 1) die("cannot write tree header");
    if (tree_count > 0 && fwrite(tree_nodes, sizeof(TreeNode), (size_t)tree_count, fp) != (size_t)tree_count) die("cannot write tree nodes");
    if (tree_edge_count > 0 && fwrite(tree_edges, sizeof(TreeEdge), (size_t)tree_edge_count, fp) != (size_t)tree_edge_count) die("cannot write tree edges");
    fclose(fp);
}

static void read_tree_binary(const char *path)
{
    FILE *fp;
    TreeFileHeader h;
    fp = fopen(path, "rb");
    if (!fp) die("cannot open binary tree input file");
    if (fread(&h, sizeof(h), 1, fp) != 1) die("cannot read tree header");
    if (memcmp(h.magic, TREE_MAGIC, 8) != 0) die("bad tree file magic");
    if (h.version != TREE_FILE_VERSION) die("unsupported tree file version");
    if (h.board_size != BOARD_SIZE || h.mask_words != MASK_WORDS) die("tree file board size mismatch");
    tree_count = h.tree_count;
    tree_edge_count = h.edge_count;
    tree_cap = tree_count;
    tree_edge_cap = tree_edge_count;
    tree_root = h.tree_root;
    tree_reachable_positions = tree_count;
    defense_radius = h.defense_radius;
    default_ratio_percent = h.default_ratio_percent;
    strict_far = h.strict_far;
    if (tree_nodes) free(tree_nodes);
    if (tree_edges) free(tree_edges);
    tree_nodes = NULL;
    tree_edges = NULL;
    if (tree_count > 0) {
        tree_nodes = (TreeNode *)xmalloc((size_t)tree_count * sizeof(TreeNode));
        if (fread(tree_nodes, sizeof(TreeNode), (size_t)tree_count, fp) != (size_t)tree_count) die("cannot read tree nodes");
    }
    if (tree_edge_count > 0) {
        tree_edges = (TreeEdge *)xmalloc((size_t)tree_edge_count * sizeof(TreeEdge));
        if (fread(tree_edges, sizeof(TreeEdge), (size_t)tree_edge_count, fp) != (size_t)tree_edge_count) die("cannot read tree edges");
    }
    fclose(fp);
    rebuild_tree_indexes();
}


static int has_five_through_pos(const uint64_t mask[MASK_WORDS], int pos)
{
    static const int dx[4] = {1, 0, 1, 1};
    static const int dy[4] = {0, 1, 1, -1};
    int x = pos % BOARD_SIZE;
    int y = pos / BOARD_SIZE;
    int d;
    if (!bit_test(mask, pos)) return 0;
    for (d = 0; d < 4; d++) {
        int count = 1;
        int step;
        for (step = 1; step < 5; step++) {
            int nx = x + dx[d] * step;
            int ny = y + dy[d] * step;
            if (nx < 0 || nx >= BOARD_SIZE || ny < 0 || ny >= BOARD_SIZE) break;
            if (!bit_test(mask, ny * BOARD_SIZE + nx)) break;
            count++;
        }
        for (step = 1; step < 5; step++) {
            int nx = x - dx[d] * step;
            int ny = y - dy[d] * step;
            if (nx < 0 || nx >= BOARD_SIZE || ny < 0 || ny >= BOARD_SIZE) break;
            if (!bit_test(mask, ny * BOARD_SIZE + nx)) break;
            count++;
        }
        if (count >= 5) return 1;
    }
    return 0;
}

static int get_black_five_moves(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int moves[BOARD_CELLS])
{
    int pos;
    int count = 0;
    for (pos = 0; pos < BOARD_CELLS; pos++) {
        uint64_t b2[MASK_WORDS];
        if (bit_test(black, pos) || bit_test(white, pos)) continue;
        if (!is_near_black_local(black, pos, 4)) continue;
        copy_mask(b2, black);
        bit_set(b2, pos);
        if (has_five_through_pos(b2, pos)) moves[count++] = pos;
    }
    return count;
}

static int get_black_vcf_attack_moves(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int moves[BOARD_CELLS])
{
    int pos;
    int count = 0;
    int threats[BOARD_CELLS];

    for (pos = 0; pos < BOARD_CELLS; pos++) {
        uint64_t b2[MASK_WORDS];
        if (bit_test(black, pos) || bit_test(white, pos)) continue;
        copy_mask(b2, black);
        bit_set(b2, pos);
        if (has_five_mask(b2)) continue;
        if (get_black_five_moves(b2, white, threats) > 0) moves[count++] = pos;
    }
    return count;
}

static void init_vcf_cache(void)
{
    int i;
    if (vcf_cache) free(vcf_cache);
    if (vcf_cache_bits < 12) vcf_cache_bits = 12;
    if (vcf_cache_bits > 24) vcf_cache_bits = 24;
    vcf_cache_size = 1 << vcf_cache_bits;
    vcf_cache = (VcfMemoEntry *)xmalloc((size_t)vcf_cache_size * sizeof(VcfMemoEntry));
    for (i = 0; i < vcf_cache_size; i++) vcf_cache[i].used = 0;
}

static int vcf_memo_find(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit, int *depth)
{
    uint64_t h = hash_masks(black, white, side);
    int start;
    int i;
    h = mix64(h, (uint64_t)limit + 101ULL);
    start = (int)(h & (uint64_t)(vcf_cache_size - 1));
    for (i = 0; i < 64; i++) {
        int idx = (start + i) & (vcf_cache_size - 1);
        VcfMemoEntry *e = &vcf_cache[idx];
        if (!e->used) return 0;
        if (e->side == side && e->limit == limit && masks_equal(e->black, black) && masks_equal(e->white, white)) {
            *depth = e->depth;
            vcf_cache_hits++;
            return 1;
        }
    }
    return 0;
}

static void vcf_memo_store(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit, int depth)
{
    uint64_t h = hash_masks(black, white, side);
    int start;
    int i;
    h = mix64(h, (uint64_t)limit + 101ULL);
    start = (int)(h & (uint64_t)(vcf_cache_size - 1));
    for (i = 0; i < 64; i++) {
        int idx = (start + i) & (vcf_cache_size - 1);
        VcfMemoEntry *e = &vcf_cache[idx];
        if (!e->used || (e->side == side && e->limit == limit && masks_equal(e->black, black) && masks_equal(e->white, white))) {
            copy_mask(e->black, black);
            copy_mask(e->white, white);
            e->side = (unsigned char)side;
            e->limit = limit;
            e->depth = depth;
            e->used = 1;
            vcf_cache_stores++;
            return;
        }
    }
}

static int vcf_search_node_limit = 200000;
static int vcf_current_nodes = 0;
static int vcf_abort_search = 0;

static void vcf_report_progress(int force)
{
    time_t now;
    double percent;

    if (progress_interval_sec <= 0) return;
    now = time(NULL);
    if (!force && now - vcf_progress_last_time < progress_interval_sec) return;

    percent = vcf_progress_total > 0 ? (double)vcf_nodes_tested * 100.0 / (double)vcf_progress_total : 100.0;
    printf("VCF progress: %d/%d %.2f%% win=%d cache_hit=%d limit_hit=%d current_nodes=%d elapsed=%ld sec\n",
        vcf_nodes_tested,
        vcf_progress_total,
        percent,
        vcf_nodes_win,
        vcf_cache_hits,
        vcf_node_limit_hits,
        vcf_current_nodes,
        (long)(now - vcf_progress_start_time));
    fflush(stdout);
    vcf_progress_last_time = now;
}

static int vcf_solve_rec(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit)
{
    int cached;
    int win_moves[BOARD_CELLS];
    int win_count;
    int result = -1;
    int pos;

    if (has_five_mask(black)) return 0;
    if (has_five_mask(white)) return -1;
    if (limit <= 0) return -1;
    vcf_current_nodes++;
    if ((vcf_current_nodes & 4095) == 0) vcf_report_progress(0);
    if (vcf_current_nodes > vcf_search_node_limit) {
        vcf_abort_search = 1;
        vcf_node_limit_hits++;
        vcf_report_progress(1);
        return -1;
    }
    if (vcf_memo_find(black, white, side, limit, &cached)) return cached;

    win_count = get_black_five_moves(black, white, win_moves);

    if (side == SIDE_BLACK) {
        int best = INT_MAX;
        if (win_count > 0) {
            vcf_memo_store(black, white, side, limit, 1);
            return 1;
        }
        {
            int attacks[BOARD_CELLS];
            int attack_count = get_black_vcf_attack_moves(black, white, attacks);
            int a;
            for (a = 0; a < attack_count; a++) {
                uint64_t b2[MASK_WORDS];
                int defenses[BOARD_CELLS];
                int defense_count;
                int i;
                int ok = 1;
                int worst = -1;
                pos = attacks[a];
                if (bit_test(black, pos) || bit_test(white, pos)) continue;
                copy_mask(b2, black);
                bit_set(b2, pos);
                if (has_five_mask(b2)) {
                    if (best > 1) best = 1;
                    continue;
                }
                defense_count = get_black_five_moves(b2, white, defenses);
                if (defense_count <= 0) continue;
                if (limit < 2) continue;
                for (i = 0; i < defense_count; i++) {
                uint64_t w2[MASK_WORDS];
                int d;
                int total;
                copy_mask(w2, white);
                bit_set(w2, defenses[i]);
                d = vcf_solve_rec(b2, w2, SIDE_BLACK, limit - 2);
                if (vcf_abort_search) return -1;
                if (d < 0) {
                    ok = 0;
                    break;
                }
                total = d + 2;
                if (total > limit) {
                    ok = 0;
                    break;
                }
                if (total > worst) worst = total;
            }
                if (ok && worst >= 0 && worst < best) best = worst;
            }
        }
        if (best != INT_MAX) result = best;
    } else {
        int i;
        int worst = -1;
        if (win_count <= 0) {
            vcf_memo_store(black, white, side, limit, -1);
            return -1;
        }
        for (i = 0; i < win_count; i++) {
            uint64_t w2[MASK_WORDS];
            int d;
            int total;
            copy_mask(w2, white);
            bit_set(w2, win_moves[i]);
            d = vcf_solve_rec(black, w2, SIDE_BLACK, limit - 1);
            if (vcf_abort_search) return -1;
            if (d < 0) {
                vcf_memo_store(black, white, side, limit, -1);
                return -1;
            }
            total = d + 1;
            if (total > limit) {
                vcf_memo_store(black, white, side, limit, -1);
                return -1;
            }
            if (total > worst) worst = total;
        }
        result = worst;
    }

    if (!vcf_abort_search) vcf_memo_store(black, white, side, limit, result);
    return result;
}

static int vcf_solve_position(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit)
{
    int d;
    vcf_current_nodes = 0;
    vcf_abort_search = 0;
    d = vcf_solve_rec(black, white, side, limit);
    if (vcf_abort_search) return -1;
    return d;
}

static void ensure_tree_vcf_arrays(void)
{
    if (tree_vcf_win) free(tree_vcf_win);
    if (tree_vcf_depth) free(tree_vcf_depth);
    tree_vcf_win = NULL;
    tree_vcf_depth = NULL;
    if (tree_count <= 0) return;
    tree_vcf_win = (unsigned char *)xmalloc((size_t)tree_count * sizeof(unsigned char));
    tree_vcf_depth = (int *)xmalloc((size_t)tree_count * sizeof(int));
    memset(tree_vcf_win, 0, (size_t)tree_count * sizeof(unsigned char));
    memset(tree_vcf_depth, 0xff, (size_t)tree_count * sizeof(int));
}

static int tree_node_vcf_limit(int idx)
{
    int remain;
    if (idx < 0 || idx >= tree_count) return 0;
    remain = vcf_total_ply - (int)tree_nodes[idx].ply;
    if (remain <= 0) return 0;
    if (remain > vcf_max_ply) remain = vcf_max_ply;
    return remain;
}

static int tree_node_should_test_vcf(int idx)
{
    TreeNode *t;
    if (idx < 0 || idx >= tree_count) return 0;
    t = &tree_nodes[idx];
    if (tree_node_vcf_limit(idx) <= 0) return 0;
    if (t->terminal == TERM_WHITE || t->terminal == TERM_BOTH) return 0;
    if (vcf_target_mode == VCF_TARGET_ALL) return 1;
    if (t->edge_count != 0) return 0;
    if (vcf_target_mode == VCF_TARGET_LEAVES) return 1;
    return t->label == LABEL_W;
}


static int append_vcf_proof_rec(int tree_idx, int limit)
{
    TreeNode *t;
    int win_moves[BOARD_CELLS];
    int win_count;
    if (tree_idx < 0 || tree_idx >= tree_count) return -1;
    t = &tree_nodes[tree_idx];
    if (has_five_mask(t->black)) return 0;
    if (has_five_mask(t->white)) return -1;
    if (limit <= 0) return -1;
    win_count = get_black_five_moves(t->black, t->white, win_moves);
    if (t->side == SIDE_BLACK) {
        int best = INT_MAX;
        int best_move = -1;
        int attacks[BOARD_CELLS];
        int attack_count;
        int a;
        if (win_count > 0) {
            uint64_t b2[MASK_WORDS];
            int child;
            copy_mask(b2, t->black);
            bit_set(b2, win_moves[0]);
            child = tree_get_or_add_child(tree_idx, b2, t->white, SIDE_WHITE, win_moves[0]);
            tree_nodes[child].calc = CALC_BWIN;
            tree_nodes[child].calc_depth = 0;
            t->chosen_pos = win_moves[0];
            return 1;
        }
        if (limit < 2) return -1;
        attack_count = get_black_vcf_attack_moves(t->black, t->white, attacks);
        for (a = 0; a < attack_count; a++) {
            uint64_t b2[MASK_WORDS];
            int defenses[BOARD_CELLS];
            int defense_count;
            int i;
            int ok = 1;
            int worst = -1;
            copy_mask(b2, t->black);
            bit_set(b2, attacks[a]);
            defense_count = get_black_five_moves(b2, t->white, defenses);
            if (defense_count <= 0) continue;
            for (i = 0; i < defense_count; i++) {
                uint64_t w2[MASK_WORDS];
                int d;
                copy_mask(w2, t->white);
                bit_set(w2, defenses[i]);
                d = vcf_solve_rec(b2, w2, SIDE_BLACK, limit - 2);
                if (d < 0 || d + 2 > limit) {
                    ok = 0;
                    break;
                }
                if (d + 2 > worst) worst = d + 2;
            }
            if (ok && worst >= 0 && worst < best) {
                best = worst;
                best_move = attacks[a];
            }
        }
        if (best_move >= 0) {
            uint64_t b2[MASK_WORDS];
            int child;
            int defenses[BOARD_CELLS];
            int defense_count;
            int i;
            copy_mask(b2, t->black);
            bit_set(b2, best_move);
            child = tree_get_or_add_child(tree_idx, b2, t->white, SIDE_WHITE, best_move);
            t->chosen_pos = best_move;
            defense_count = get_black_five_moves(b2, t->white, defenses);
            for (i = 0; i < defense_count; i++) {
                uint64_t w2[MASK_WORDS];
                int dchild;
                copy_mask(w2, t->white);
                bit_set(w2, defenses[i]);
                dchild = tree_get_or_add_child(child, b2, w2, SIDE_BLACK, defenses[i]);
                append_vcf_proof_rec(dchild, limit - 2);
            }
            return best;
        }
        return -1;
    } else {
        int i;
        int worst = -1;
        if (win_count <= 0) return -1;
        for (i = 0; i < win_count; i++) {
            uint64_t w2[MASK_WORDS];
            int child;
            int d;
            copy_mask(w2, t->white);
            bit_set(w2, win_moves[i]);
            child = tree_get_or_add_child(tree_idx, t->black, w2, SIDE_BLACK, win_moves[i]);
            d = append_vcf_proof_rec(child, limit - 1);
            if (d < 0 || d + 1 > limit) return -1;
            if (d + 1 > worst) worst = d + 1;
        }
        return worst;
    }
}

static void compute_tree_vcf(void)
{
    int i;

    if (!vcf_enabled || tree_count <= 0) return;
    vcf_original_tree_count = tree_count;
    ensure_tree_vcf_arrays();
    init_vcf_cache();
    vcf_nodes_tested = 0;
    vcf_nodes_win = 0;
    vcf_target_nodes = 0;
    vcf_cache_hits = 0;
    vcf_cache_stores = 0;
    vcf_node_limit_hits = 0;
    vcf_skipped_over_total_ply = 0;

    for (i = 0; i < tree_count; i++) {
        if (tree_node_should_test_vcf(i)) vcf_target_nodes++;
    }

    vcf_progress_total = vcf_target_nodes;
    vcf_progress_start_time = time(NULL);
    vcf_progress_last_time = vcf_progress_start_time;
    vcf_current_nodes = 0;

    vcf_report_progress(1);
    for (i = tree_count - 1; i >= 0; i--) {
        int d;
        int limit;
        if (!tree_node_should_test_vcf(i)) {
            if (i >= 0 && i < tree_count && tree_nodes[i].label == LABEL_W && tree_nodes[i].edge_count == 0 && tree_node_vcf_limit(i) <= 0) vcf_skipped_over_total_ply++;
            continue;
        }
        limit = tree_node_vcf_limit(i);
        vcf_nodes_tested++;
        d = vcf_solve_position(tree_nodes[i].black, tree_nodes[i].white, tree_nodes[i].side, limit);
        if (d >= 0) {
            tree_vcf_win[i] = 1;
            tree_vcf_depth[i] = d;
            vcf_nodes_win++;
            if (record_vcf_branch) {
                append_vcf_proof_rec(i, limit);
                vcf_recorded_roots++;
            }
        }
        vcf_report_progress(0);
    }
    vcf_report_progress(1);
}


static void add_unique_move(int moves[BOARD_CELLS], int *count, int pos)
{
    int i;
    if (pos < 0 || pos >= BOARD_CELLS) return;
    for (i = 0; i < *count; i++) {
        if (moves[i] == pos) return;
    }
    moves[*count] = pos;
    (*count)++;
}

static void init_vct_cache(void)
{
    int i;
    if (vct_cache) free(vct_cache);
    if (vct_cache_bits < 12) vct_cache_bits = 12;
    if (vct_cache_bits > 24) vct_cache_bits = 24;
    vct_cache_size = 1 << vct_cache_bits;
    vct_cache = (VcfMemoEntry *)xmalloc((size_t)vct_cache_size * sizeof(VcfMemoEntry));
    for (i = 0; i < vct_cache_size; i++) vct_cache[i].used = 0;
}

static int vct_memo_find(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit, int *depth)
{
    uint64_t h = hash_masks(black, white, side);
    int start;
    int i;
    if (!vct_cache || vct_cache_size <= 0) return 0;
    h = mix64(h, (uint64_t)limit + 313ULL);
    start = (int)(h & (uint64_t)(vct_cache_size - 1));
    for (i = 0; i < 64; i++) {
        int idx = (start + i) & (vct_cache_size - 1);
        VcfMemoEntry *e = &vct_cache[idx];
        if (!e->used) return 0;
        if (e->side == side && e->limit == limit && masks_equal(e->black, black) && masks_equal(e->white, white)) {
            *depth = e->depth;
            vct_cache_hits++;
            return 1;
        }
    }
    return 0;
}

static void vct_memo_store(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit, int depth)
{
    uint64_t h = hash_masks(black, white, side);
    int start;
    int i;
    if (!vct_cache || vct_cache_size <= 0) return;
    h = mix64(h, (uint64_t)limit + 313ULL);
    start = (int)(h & (uint64_t)(vct_cache_size - 1));
    for (i = 0; i < 64; i++) {
        int idx = (start + i) & (vct_cache_size - 1);
        VcfMemoEntry *e = &vct_cache[idx];
        if (!e->used || (e->side == side && e->limit == limit && masks_equal(e->black, black) && masks_equal(e->white, white))) {
            copy_mask(e->black, black);
            copy_mask(e->white, white);
            e->side = (unsigned char)side;
            e->limit = limit;
            e->depth = depth;
            e->used = 1;
            vct_cache_stores++;
            return;
        }
    }
}

static void vct_report_progress(int force)
{
    time_t now;
    double percent;

    if (progress_interval_sec <= 0) return;
    now = time(NULL);
    if (!force && now - vct_progress_last_time < progress_interval_sec) return;

    percent = vct_progress_total > 0 ? (double)vct_nodes_tested * 100.0 / (double)vct_progress_total : 100.0;
    printf("VCT progress: %d/%d %.2f%% win=%d cache_hit=%d limit_hit=%d current_nodes=%d elapsed=%ld sec\n",
        vct_nodes_tested,
        vct_progress_total,
        percent,
        vct_nodes_win,
        vct_cache_hits,
        vct_node_limit_hits,
        vct_current_nodes,
        (long)(now - vct_progress_start_time));
    fflush(stdout);
    vct_progress_last_time = now;
}

static int get_black_vct_defenses(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int moves[BOARD_CELLS])
{
    int count = 0;
    int wins[BOARD_CELLS];
    int win_count;
    int pos;
    int i;

    win_count = get_black_five_moves(black, white, wins);
    for (i = 0; i < win_count; i++) add_unique_move(moves, &count, wins[i]);

    for (pos = 0; pos < BOARD_CELLS; pos++) {
        uint64_t b2[MASK_WORDS];
        int follow_wins[BOARD_CELLS];
        int follow_count;
        if (bit_test(black, pos) || bit_test(white, pos)) continue;
        if (!is_near_black_local(black, pos, 4)) continue;
        copy_mask(b2, black);
        bit_set(b2, pos);
        if (has_five_mask(b2)) continue;
        follow_count = get_black_five_moves(b2, white, follow_wins);
        if (follow_count >= 2) add_unique_move(moves, &count, pos);
        if (count > vct_max_defenses) return count;
    }
    return count;
}

static int get_black_vct_attack_moves(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int moves[BOARD_CELLS])
{
    int count = 0;
    int pos;
    for (pos = 0; pos < BOARD_CELLS; pos++) {
        uint64_t b2[MASK_WORDS];
        int defenses[BOARD_CELLS];
        int defense_count;
        if (bit_test(black, pos) || bit_test(white, pos)) continue;
        if (!is_near_black_local(black, pos, 4)) continue;
        copy_mask(b2, black);
        bit_set(b2, pos);
        if (has_five_mask(b2)) continue;
        defense_count = get_black_vct_defenses(b2, white, defenses);
        if (defense_count > 0 && defense_count <= vct_max_defenses) {
            add_unique_move(moves, &count, pos);
            if (count >= vct_max_attacks) break;
        }
    }
    return count;
}

static int vct_solve_rec(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit)
{
    int cached;
    int win_moves[BOARD_CELLS];
    int win_count;
    int result = -1;

    if (has_five_mask(black)) return 0;
    if (has_five_mask(white)) return -1;
    if (limit <= 0) return -1;
    vct_current_nodes++;
    if ((vct_current_nodes & 4095) == 0) vct_report_progress(0);
    if (vct_current_nodes > vct_search_node_limit) {
        vct_abort_search = 1;
        vct_node_limit_hits++;
        vct_report_progress(1);
        return -1;
    }
    if (vct_memo_find(black, white, side, limit, &cached)) return cached;

    win_count = get_black_five_moves(black, white, win_moves);

    if (side == SIDE_BLACK) {
        int best = INT_MAX;
        if (win_count > 0) {
            vct_memo_store(black, white, side, limit, 1);
            return 1;
        }
        if (limit >= 2) {
            int attacks[BOARD_CELLS];
            int attack_count = get_black_vct_attack_moves(black, white, attacks);
            int a;
            for (a = 0; a < attack_count; a++) {
                uint64_t b2[MASK_WORDS];
                int defenses[BOARD_CELLS];
                int defense_count;
                int i;
                int ok = 1;
                int worst = -1;
                copy_mask(b2, black);
                bit_set(b2, attacks[a]);
                defense_count = get_black_vct_defenses(b2, white, defenses);
                if (defense_count <= 0 || defense_count > vct_max_defenses) continue;
                for (i = 0; i < defense_count; i++) {
                    uint64_t w2[MASK_WORDS];
                    int d;
                    int total;
                    copy_mask(w2, white);
                    if (bit_test(b2, defenses[i]) || bit_test(w2, defenses[i])) {
                        ok = 0;
                        break;
                    }
                    bit_set(w2, defenses[i]);
                    d = vct_solve_rec(b2, w2, SIDE_BLACK, limit - 2);
                    if (vct_abort_search) return -1;
                    if (d < 0) {
                        ok = 0;
                        break;
                    }
                    total = d + 2;
                    if (total > limit) {
                        ok = 0;
                        break;
                    }
                    if (total > worst) worst = total;
                }
                if (ok && worst >= 0 && worst < best) best = worst;
            }
        }
        if (best != INT_MAX) result = best;
    } else {
        int defenses[BOARD_CELLS];
        int defense_count;
        int i;
        int worst = -1;
        defense_count = get_black_vct_defenses(black, white, defenses);
        if (defense_count <= 0 || defense_count > vct_max_defenses) {
            vct_memo_store(black, white, side, limit, -1);
            return -1;
        }
        for (i = 0; i < defense_count; i++) {
            uint64_t w2[MASK_WORDS];
            int d;
            int total;
            copy_mask(w2, white);
            if (bit_test(black, defenses[i]) || bit_test(w2, defenses[i])) {
                vct_memo_store(black, white, side, limit, -1);
                return -1;
            }
            bit_set(w2, defenses[i]);
            d = vct_solve_rec(black, w2, SIDE_BLACK, limit - 1);
            if (vct_abort_search) return -1;
            if (d < 0) {
                vct_memo_store(black, white, side, limit, -1);
                return -1;
            }
            total = d + 1;
            if (total > limit) {
                vct_memo_store(black, white, side, limit, -1);
                return -1;
            }
            if (total > worst) worst = total;
        }
        result = worst;
    }

    if (!vct_abort_search) vct_memo_store(black, white, side, limit, result);
    return result;
}

static int vct_solve_position(const uint64_t black[MASK_WORDS], const uint64_t white[MASK_WORDS], int side, int limit)
{
    int d;
    vct_current_nodes = 0;
    vct_abort_search = 0;
    d = vct_solve_rec(black, white, side, limit);
    if (vct_abort_search) return -1;
    return d;
}

static void ensure_tree_vct_arrays(void)
{
    if (tree_vct_win) free(tree_vct_win);
    if (tree_vct_depth) free(tree_vct_depth);
    tree_vct_win = NULL;
    tree_vct_depth = NULL;
    if (tree_count <= 0) return;
    tree_vct_win = (unsigned char *)xmalloc((size_t)tree_count * sizeof(unsigned char));
    tree_vct_depth = (int *)xmalloc((size_t)tree_count * sizeof(int));
    memset(tree_vct_win, 0, (size_t)tree_count * sizeof(unsigned char));
    memset(tree_vct_depth, 0xff, (size_t)tree_count * sizeof(int));
}

static int tree_node_vct_limit(int idx)
{
    int remain;
    if (idx < 0 || idx >= tree_count) return 0;
    remain = vct_total_ply - (int)tree_nodes[idx].ply;
    if (remain <= 0) return 0;
    if (remain > vct_max_ply) remain = vct_max_ply;
    return remain;
}

static int tree_node_should_test_vct(int idx)
{
    TreeNode *t;
    if (idx < 0 || idx >= tree_count) return 0;
    t = &tree_nodes[idx];
    if (tree_node_vct_limit(idx) <= 0) return 0;
    if (t->terminal == TERM_WHITE || t->terminal == TERM_BOTH) return 0;
    return t->edge_count == 0;
}

static void compute_tree_vct(void)
{
    int i;

    if (!vct_enabled || tree_count <= 0) return;
    vct_original_tree_count = tree_count;
    ensure_tree_vct_arrays();
    init_vct_cache();
    vct_nodes_tested = 0;
    vct_nodes_win = 0;
    vct_target_nodes = 0;
    vct_cache_hits = 0;
    vct_cache_stores = 0;
    vct_node_limit_hits = 0;
    vct_skipped_over_total_ply = 0;

    for (i = 0; i < tree_count; i++) {
        if (tree_node_should_test_vct(i)) vct_target_nodes++;
        else if (tree_nodes[i].edge_count == 0 && tree_node_vct_limit(i) <= 0) vct_skipped_over_total_ply++;
    }

    vct_progress_total = vct_target_nodes;
    vct_progress_start_time = time(NULL);
    vct_progress_last_time = vct_progress_start_time;
    vct_current_nodes = 0;

    vct_report_progress(1);
    for (i = tree_count - 1; i >= 0; i--) {
        int d;
        int limit;
        if (!tree_node_should_test_vct(i)) continue;
        limit = tree_node_vct_limit(i);
        vct_nodes_tested++;
        d = vct_solve_position(tree_nodes[i].black, tree_nodes[i].white, tree_nodes[i].side, limit);
        if (d >= 0) {
            tree_vct_win[i] = 1;
            tree_vct_depth[i] = d;
            tree_nodes[i].calc = CALC_BWIN;
            tree_nodes[i].calc_depth = d;
            tree_nodes[i].chosen_pos = -1;
            vct_nodes_win++;
        }
        vct_report_progress(0);
    }
    vct_report_progress(1);
}



static int trusted_leaf_result_for_black(const TreeNode *t)
{
    if (!label_is_wl(t->label)) return -1;
    if (label_is_black_proof_win(t)) return 1;
    if (label_is_black_proof_loss(t)) return 0;
    return -1;
}

static void recompute_tree_from_trusted_leaf_labels(void)
{
    int ply;
    int i;
    trusted_w_leaf_count = 0;
    trusted_l_leaf_count = 0;
    trusted_black_win_leaf_count = 0;
    trusted_black_loss_leaf_count = 0;
    trusted_other_leaf_count = 0;
    trusted_internal_ignored_count = 0;
    proof_root_win = 0;
    if (!tree_first_by_ply) build_tree_ply_index();
    for (i = 0; i < tree_count; i++) {
        tree_nodes[i].calc = CALC_FAIL;
        tree_nodes[i].calc_depth = -1;
        tree_nodes[i].chosen_pos = -1;
        if (tree_nodes[i].edge_count > 0 && label_is_wl(tree_nodes[i].label)) trusted_internal_ignored_count++;
    }
    for (ply = tree_max_ply_seen; ply >= 0; ply--) {
        int idx;
        for (idx = tree_first_by_ply[ply]; idx >= 0; idx = tree_nodes[idx].next_ply) {
            TreeNode *n = &tree_nodes[idx];
            int e;
            if (n->terminal == TERM_BLACK) {
                n->calc = CALC_BWIN;
                n->calc_depth = 0;
                continue;
            }
            if (n->terminal == TERM_WHITE || n->terminal == TERM_BOTH) {
                n->calc = CALC_FAIL;
                n->calc_depth = -1;
                continue;
            }
            if (n->edge_count == 0) {
                int leaf_result;
                if (n->label == LABEL_W) trusted_w_leaf_count++;
                else if (n->label == LABEL_L) trusted_l_leaf_count++;
                else trusted_other_leaf_count++;
                leaf_result = trusted_leaf_result_for_black(n);
                if (leaf_result > 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = 0;
                    trusted_black_win_leaf_count++;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                    if (leaf_result == 0) trusted_black_loss_leaf_count++;
                }
                continue;
            }
            if (n->side == SIDE_BLACK) {
                int best = INT_MAX;
                int best_pos = -1;
                int best_orig = INT_MAX;
                for (e = n->first_edge; e >= 0; e = tree_edges[e].next) {
                    TreeNode *ch = &tree_nodes[tree_edges[e].child];
                    int d;
                    int od;
                    if (ch->calc != CALC_BWIN || ch->calc_depth < 0) continue;
                    d = ch->calc_depth + 1;
                    od = ch->orig_depth > 0 ? ch->orig_depth : INT_MAX;
                    if (best_pos < 0 || d < best || (d == best && od < best_orig) || (d == best && od == best_orig && tree_edges[e].move_pos < best_pos)) {
                        best = d;
                        best_pos = tree_edges[e].move_pos;
                        best_orig = od;
                    }
                }
                if (best_pos >= 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = best;
                    n->chosen_pos = best_pos;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                    n->chosen_pos = -1;
                }
            } else {
                int ok = 1;
                int worst = -1;
                int edge_count = 0;
                for (e = n->first_edge; e >= 0; e = tree_edges[e].next) {
                    TreeNode *ch = &tree_nodes[tree_edges[e].child];
                    int d;
                    edge_count++;
                    if (ch->calc != CALC_BWIN || ch->calc_depth < 0) {
                        ok = 0;
                        break;
                    }
                    d = ch->calc_depth + 1;
                    if (d > worst) worst = d;
                }
                if (ok && edge_count > 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = worst;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                }
            }
        }
    }
    if (tree_root >= 0 && tree_root < tree_count && tree_nodes[tree_root].calc == CALC_BWIN) proof_root_win = 1;
}

static int find_best_proof_edge_for_black(int idx)
{
    TreeNode *n;
    int e;
    int best_edge = -1;
    int best = INT_MAX;
    int best_orig = INT_MAX;
    if (idx < 0 || idx >= tree_count) return -1;
    n = &tree_nodes[idx];
    for (e = n->first_edge; e >= 0; e = tree_edges[e].next) {
        TreeNode *ch = &tree_nodes[tree_edges[e].child];
        int d;
        int od;
        if (ch->calc != CALC_BWIN || ch->calc_depth < 0) continue;
        if (n->chosen_pos >= 0 && tree_edges[e].move_pos != n->chosen_pos) continue;
        d = ch->calc_depth + 1;
        od = ch->orig_depth > 0 ? ch->orig_depth : INT_MAX;
        if (best_edge < 0 || d < best || (d == best && od < best_orig) || (d == best && od == best_orig && tree_edges[e].move_pos < tree_edges[best_edge].move_pos)) {
            best = d;
            best_orig = od;
            best_edge = e;
        }
    }
    if (best_edge >= 0) return best_edge;
    for (e = n->first_edge; e >= 0; e = tree_edges[e].next) {
        TreeNode *ch = &tree_nodes[tree_edges[e].child];
        int d;
        int od;
        if (ch->calc != CALC_BWIN || ch->calc_depth < 0) continue;
        d = ch->calc_depth + 1;
        od = ch->orig_depth > 0 ? ch->orig_depth : INT_MAX;
        if (best_edge < 0 || d < best || (d == best && od < best_orig) || (d == best && od == best_orig && tree_edges[e].move_pos < tree_edges[best_edge].move_pos)) {
            best = d;
            best_orig = od;
            best_edge = e;
        }
    }
    return best_edge;
}

static void mark_proof_subtree_rec(int idx, unsigned char *keep_node, unsigned char *keep_edge, unsigned char *visiting)
{
    int e;
    if (idx < 0 || idx >= tree_count) return;
    if (tree_nodes[idx].calc != CALC_BWIN) return;
    if (visiting[idx]) return;
    visiting[idx] = 1;
    if (!keep_node[idx]) {
        keep_node[idx] = 1;
        proof_tree_nodes++;
    }
    if (tree_nodes[idx].edge_count == 0 || tree_nodes[idx].terminal != TERM_NONE) {
        visiting[idx] = 0;
        return;
    }
    if (tree_nodes[idx].side == SIDE_BLACK) {
        e = find_best_proof_edge_for_black(idx);
        if (e >= 0) {
            if (!keep_edge[e]) {
                keep_edge[e] = 1;
                proof_tree_edges++;
            }
            proof_black_choice_nodes++;
            mark_proof_subtree_rec(tree_edges[e].child, keep_node, keep_edge, visiting);
        }
    } else {
        proof_white_cover_nodes++;
        for (e = tree_nodes[idx].first_edge; e >= 0; e = tree_edges[e].next) {
            int child = tree_edges[e].child;
            if (child < 0 || child >= tree_count) continue;
            if (tree_nodes[child].calc != CALC_BWIN) continue;
            if (!keep_edge[e]) {
                keep_edge[e] = 1;
                proof_tree_edges++;
            }
            mark_proof_subtree_rec(child, keep_node, keep_edge, visiting);
        }
    }
    visiting[idx] = 0;
}

static void extract_minimal_label_proof_tree(void)
{
    TreeNode *old_nodes;
    TreeEdge *old_edges;
    int old_count;
    int old_edge_count;
    int old_root;
    int *map;
    unsigned char *keep_node;
    unsigned char *keep_edge;
    unsigned char *visiting;
    int i;
    int trans = 0;

    proof_extracted = 0;
    proof_tree_nodes = 0;
    proof_tree_edges = 0;
    proof_black_choice_nodes = 0;
    proof_white_cover_nodes = 0;
    if (tree_root < 0 || tree_root >= tree_count) return;
    if (tree_nodes[tree_root].calc != CALC_BWIN) return;

    old_count = tree_count;
    old_edge_count = tree_edge_count;
    old_root = tree_root;
    keep_node = (unsigned char *)xmalloc((size_t)old_count * sizeof(unsigned char));
    keep_edge = (unsigned char *)xmalloc((size_t)old_edge_count * sizeof(unsigned char));
    visiting = (unsigned char *)xmalloc((size_t)old_count * sizeof(unsigned char));
    memset(keep_node, 0, (size_t)old_count * sizeof(unsigned char));
    memset(keep_edge, 0, (size_t)old_edge_count * sizeof(unsigned char));
    memset(visiting, 0, (size_t)old_count * sizeof(unsigned char));

    mark_proof_subtree_rec(tree_root, keep_node, keep_edge, visiting);

    old_nodes = tree_nodes;
    old_edges = tree_edges;
    map = (int *)xmalloc((size_t)old_count * sizeof(int));
    for (i = 0; i < old_count; i++) map[i] = -1;

    tree_nodes = NULL;
    tree_edges = NULL;
    tree_count = 0;
    tree_cap = 0;
    tree_edge_count = 0;
    tree_edge_cap = 0;
    tree_root = -1;

    for (i = 0; i < old_count; i++) {
        if (!keep_node[i]) continue;
        ensure_tree_cap();
        map[i] = tree_count;
        tree_nodes[tree_count] = old_nodes[i];
        tree_nodes[tree_count].parent = -1;
        tree_nodes[tree_count].first_child = -1;
        tree_nodes[tree_count].last_child = -1;
        tree_nodes[tree_count].left = -1;
        tree_nodes[tree_count].right = -1;
        tree_nodes[tree_count].first_edge = -1;
        tree_nodes[tree_count].last_edge = -1;
        tree_nodes[tree_count].next_ply = -1;
        tree_nodes[tree_count].hash_next = -1;
        tree_nodes[tree_count].child_count = 0;
        tree_nodes[tree_count].edge_count = 0;
        tree_count++;
    }
    if (old_root >= 0 && old_root < old_count) tree_root = map[old_root];

    for (i = 0; i < old_edge_count; i++) {
        int p;
        int c;
        int is_transpose;
        if (!keep_edge[i]) continue;
        p = map[old_edges[i].parent];
        c = map[old_edges[i].child];
        if (p < 0 || c < 0) continue;
        is_transpose = tree_nodes[c].parent >= 0 ? 1 : 0;
        tree_add_edge(p, c, old_edges[i].move_pos, is_transpose);
        if (!is_transpose) tree_link_child(p, c);
        if (is_transpose) trans++;
    }

    tree_transpose_edges = trans;
    tree_found_edges = tree_edge_count;
    tree_reachable_positions = tree_count;
    rebuild_tree_indexes();
    proof_tree_nodes = tree_count;
    proof_tree_edges = tree_edge_count;
    proof_extracted = 1;

    free(map);
    free(keep_node);
    free(keep_edge);
    free(visiting);
    free(old_nodes);
    free(old_edges);
}

static void recompute_tree_marks(void)
{
    int ply;
    if (!tree_first_by_ply) build_tree_ply_index();
    for (ply = tree_max_ply_seen; ply >= 0; ply--) {
        int idx;
        for (idx = tree_first_by_ply[ply]; idx >= 0; idx = tree_nodes[idx].next_ply) {
            TreeNode *n = &tree_nodes[idx];
            int e;
            int pos;
            if (n->terminal == TERM_BLACK) {
                n->calc = CALC_BWIN;
                n->calc_depth = 0;
                continue;
            }
            if (n->terminal == TERM_WHITE || n->terminal == TERM_BOTH) {
                n->calc = CALC_FAIL;
                n->calc_depth = -1;
                continue;
            }
            if (vcf_enabled && tree_vcf_win && idx < vcf_original_tree_count && tree_vcf_win[idx]) {
                n->calc = CALC_BWIN;
                n->calc_depth = tree_vcf_depth[idx];
                n->chosen_pos = -1;
                continue;
            }
            if (vct_enabled && tree_vct_win && idx < vct_original_tree_count && tree_vct_win[idx]) {
                n->calc = CALC_BWIN;
                n->calc_depth = tree_vct_depth[idx];
                n->chosen_pos = -1;
                continue;
            }
            if (n->side == SIDE_BLACK) {
                int best = INT_MAX;
                int best_pos = -1;
                for (e = n->first_edge; e >= 0; e = tree_edges[e].next) {
                    TreeNode *ch = &tree_nodes[tree_edges[e].child];
                    int d;
                    if (ch->calc != CALC_BWIN || ch->calc_depth < 0) continue;
                    d = ch->calc_depth + 1;
                    if (best_pos < 0 || d < best) {
                        best = d;
                        best_pos = tree_edges[e].move_pos;
                    }
                }
                if (best_pos >= 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = best;
                    n->chosen_pos = best_pos;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                    n->chosen_pos = -1;
                }
            } else {
                int ok = 1;
                int worst = -1;
                int near_total = 0;
                int near_found = 0;
                int near_missing = 0;
                int far_total = 0;
                int far_found = 0;
                int far_assumed = 0;
                int far_explicit_fail = 0;
                int default_count[BOARD_CELLS];
                int default_total = 0;
                int default_pos = -1;
                int default_best_count = 0;
                for (pos = 0; pos < BOARD_CELLS; pos++) default_count[pos] = 0;
                for (pos = 0; pos < BOARD_CELLS; pos++) {
                    int edge;
                    int near;
                    if (bit_test(n->black, pos) || bit_test(n->white, pos)) continue;
                    near = is_near_black(n->black, pos);
                    if (near) near_total++;
                    else far_total++;
                    edge = find_tree_edge_by_move(idx, pos);
                    if (edge < 0) {
                        if (near) {
                            ok = 0;
                            near_missing++;
                        } else {
                            far_assumed++;
                        }
                        continue;
                    }
                    if (near) near_found++;
                    else far_found++;
                    if (tree_nodes[tree_edges[edge].child].calc != CALC_BWIN || tree_nodes[tree_edges[edge].child].calc_depth < 0) {
                        if (near || strict_far) ok = 0;
                        else far_explicit_fail = 1;
                        continue;
                    }
                    if (near && tree_nodes[tree_edges[edge].child].chosen_pos >= 0) {
                        default_count[tree_nodes[tree_edges[edge].child].chosen_pos]++;
                        default_total++;
                    }
                    if (near && tree_nodes[tree_edges[edge].child].calc_depth > worst) worst = tree_nodes[tree_edges[edge].child].calc_depth;
                }
                for (pos = 0; pos < BOARD_CELLS; pos++) {
                    if (default_count[pos] > default_best_count) {
                        default_best_count = default_count[pos];
                        default_pos = pos;
                    }
                }
                n->near_count = near_total > USHRT_MAX ? USHRT_MAX : (unsigned short)near_total;
                n->near_found_count = near_found > USHRT_MAX ? USHRT_MAX : (unsigned short)near_found;
                n->near_missing_count = near_missing > USHRT_MAX ? USHRT_MAX : (unsigned short)near_missing;
                n->far_count = far_total > USHRT_MAX ? USHRT_MAX : (unsigned short)far_total;
                n->far_found_count = far_found > USHRT_MAX ? USHRT_MAX : (unsigned short)far_found;
                n->far_assumed_count = far_assumed > USHRT_MAX ? USHRT_MAX : (unsigned short)far_assumed;
                n->default_count = default_best_count > USHRT_MAX ? USHRT_MAX : (unsigned short)default_best_count;
                n->default_total = default_total > USHRT_MAX ? USHRT_MAX : (unsigned short)default_total;
                n->default_pos = default_pos;
                n->far_explicit_fail = far_explicit_fail ? 1 : 0;
                n->used_default = 0;
                if (far_total > 0) {
                    if (default_pos >= 0 && ratio_ok(default_best_count, default_total)) {
                        n->used_default = 1;
                    } else if (far_assumed > 0 || far_explicit_fail) {
                        ok = 0;
                    }
                }
                if (ok) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = worst >= 0 ? worst + 1 : 1;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                }
            }
        }
    }
}

static void write_tree_output(const char *tree_path)
{
    FILE *fp;
    int i;
    fp = fopen(tree_path, "wb");
    if (!fp) die("cannot open tree output file");
    fprintf(fp, "tree_id,pos_idx,parent,first_child,last_child,left,right,child_count,move,move_side,ply,side,key,orig_label,orig_value,orig_depth,orig_bound,calc_label,calc_depth,vcf_label,vcf_depth,vct_label,vct_depth,chosen_move,default_move,near_missing,far_assumed,used_default,terminal,note\r\n");
    for (i = 0; i < tree_count; i++) {
        TreeNode *t = &tree_nodes[i];
        char key[KEY_BUF_SIZE];
        char move[16] = "";
        char chosen_move[16] = "";
        char default_move[16] = "";
        const char *note = "";
        build_key_from_masks(t->black, t->white, t->side, key, sizeof(key));
        if (t->move_pos >= 0) pos_to_coord(t->move_pos, move);
        if (t->chosen_pos >= 0) pos_to_coord(t->chosen_pos, chosen_move);
        if (t->default_pos >= 0) pos_to_coord(t->default_pos, default_move);
        if (t->near_missing_count > 0) note = "missing_near_defense";
        else if (t->far_explicit_fail) note = "far_explicit_fail_assumed_default";
        else if (t->used_default) note = "far_default_assumed";
        else if (t->terminal == TERM_BLACK) note = "black_five";
        else if (t->terminal == TERM_WHITE) note = "white_five";
        else if (t->terminal == TERM_BOTH) note = "both_five";
        fprintf(fp, "%d,%d,%d,%d,%d,%d,%d,%d,%s,%c,%u,%c,%s,%s,%d,%d,%s,%s,%d,%s,%d,%s,%d,%s,%s,%u,%u,%s,%s,%s\r\n",
            i,
            t->pos_idx,
            t->parent,
            t->first_child,
            t->last_child,
            t->left,
            t->right,
            t->child_count,
            move,
            t->side == SIDE_BLACK ? 'w' : 'b',
            (unsigned)t->ply,
            t->side == SIDE_BLACK ? 'b' : 'w',
            key,
            label_name(t->label),
            t->orig_value,
            t->orig_depth,
            bound_name(t->bound),
            calc_name(t->calc),
            t->calc_depth,
            (vcf_enabled && tree_vcf_win && i < vcf_original_tree_count && tree_vcf_win[i]) ? "vcf" : "none",
            (vcf_enabled && tree_vcf_win && i < vcf_original_tree_count && tree_vcf_win[i]) ? tree_vcf_depth[i] : -1,
            (vct_enabled && tree_vct_win && i < vct_original_tree_count && tree_vct_win[i]) ? "vct" : "none",
            (vct_enabled && tree_vct_win && i < vct_original_tree_count && tree_vct_win[i]) ? tree_vct_depth[i] : -1,
            chosen_move,
            default_move,
            (unsigned)t->near_missing_count,
            (unsigned)t->far_assumed_count,
            t->used_default ? "yes" : "no",
            terminal_name(t->terminal),
            note);
    }
    fclose(fp);
}

static void write_output(const char *out_path)
{
    FILE *fp;
    int i;
    fp = fopen(out_path, "wb");
    if (!fp) die("cannot open output file");
    fprintf(fp, "key,side,ply,orig_label,orig_value,orig_depth,orig_bound,calc_label,calc_depth,chosen_move,default_move,default_count,default_total,near_count,near_found,near_missing,far_count,far_found,far_assumed,terminal,note\r\n");
    for (i = 0; i < node_count; i++) {
        Node *n = &nodes[i];
        char key[KEY_BUF_SIZE];
        char chosen_move[16] = "";
        char default_move[16] = "";
        const char *note = "";
        build_key_from_masks(n->black, n->white, n->side, key, sizeof(key));
        if (n->chosen_pos >= 0) pos_to_coord(n->chosen_pos, chosen_move);
        if (n->default_pos >= 0) pos_to_coord(n->default_pos, default_move);
        if (n->duplicate) note = "duplicate";
        else if (n->near_missing_count > 0) note = "missing_near_defense";
        else if (n->far_explicit_fail) note = "far_explicit_fail_assumed_default";
        else if (n->used_default) note = "far_default_assumed";
        else if (n->orig_depth > 0 && n->calc_depth > n->orig_depth) note = "calc_depth_gt_orig";
        else if (n->terminal == TERM_BLACK) note = "black_five";
        else if (n->terminal == TERM_WHITE) note = "white_five";
        else if (n->terminal == TERM_BOTH) note = "both_five";
        fprintf(fp, "%s,%c,%u,%s,%d,%d,%s,%s,%d,%s,%s,%u,%u,%u,%u,%u,%u,%u,%u,%s,%s\r\n",
            key,
            n->side == SIDE_BLACK ? 'b' : 'w',
            (unsigned)n->ply,
            label_name(n->label),
            n->orig_value,
            n->orig_depth,
            bound_name(n->bound),
            calc_name(n->calc),
            n->calc_depth,
            chosen_move,
            default_move,
            (unsigned)n->default_count,
            (unsigned)n->default_total,
            (unsigned)n->near_count,
            (unsigned)n->near_found_count,
            (unsigned)n->near_missing_count,
            (unsigned)n->far_count,
            (unsigned)n->far_found_count,
            (unsigned)n->far_assumed_count,
            terminal_name(n->terminal),
            note);
    }
    fclose(fp);
}


static void build_tree_path_string(int idx, char *out, int out_size)
{
    int rev[BOARD_CELLS];
    int n = 0;
    int i;
    int used = 0;
    int cur = idx;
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

static void find_root_child_move(int idx, char *out)
{
    int cur = idx;
    int last = -1;
    out[0] = '\0';
    while (cur >= 0 && cur < tree_count && tree_nodes[cur].parent >= 0) {
        last = cur;
        cur = tree_nodes[cur].parent;
    }
    if (last >= 0 && last < tree_count && tree_nodes[last].move_pos >= 0) pos_to_coord(tree_nodes[last].move_pos, out);
}

static int count_failed_children(int idx)
{
    int e;
    int count = 0;
    if (idx < 0 || idx >= tree_count) return 0;
    for (e = tree_nodes[idx].first_edge; e >= 0; e = tree_edges[e].next) {
        int child = tree_edges[e].child;
        if (child >= 0 && child < tree_count && tree_nodes[child].calc != CALC_BWIN) count++;
    }
    return count;
}

static void failed_child_moves_string(int idx, char *out, int out_size)
{
    int e;
    int used = 0;
    out[0] = '\0';
    if (idx < 0 || idx >= tree_count) return;
    for (e = tree_nodes[idx].first_edge; e >= 0; e = tree_edges[e].next) {
        int child = tree_edges[e].child;
        char mv[16];
        if (child < 0 || child >= tree_count) continue;
        if (tree_nodes[child].calc == CALC_BWIN) continue;
        if (used > 0) append_text(out, out_size, &used, " ");
        pos_to_coord(tree_edges[e].move_pos, mv);
        append_text(out, out_size, &used, mv);
    }
}

static const char *fail_reason_name(int idx)
{
    TreeNode *t;
    int failed_children;
    if (idx < 0 || idx >= tree_count) return "bad_index";
    t = &tree_nodes[idx];
    if (t->terminal == TERM_WHITE || t->terminal == TERM_BOTH) return "white_five";
    if (t->edge_count == 0) {
        if (!label_is_wl(t->label)) return "untrusted_leaf";
        if (label_is_black_proof_loss(t)) return "reverse_label_pruned_or_loss";
        if (label_is_black_proof_win(t)) return "trusted_leaf_should_win";
        return "leaf_fail";
    }
    failed_children = count_failed_children(idx);
    if (t->side == SIDE_BLACK) {
        if (failed_children == t->edge_count) return "black_no_winning_child";
        return "black_no_selected_win";
    }
    if (failed_children > 0) return "white_has_failed_reply";
    return "unknown_fail";
}

static void dump_longest_failed_branches(const char *path)
{
    FILE *fp;
    unsigned char *has_failed_descendant;
    int ply;
    int i;

    fail_longest_dump_count = 0;
    if (!path || tree_count <= 0) return;
    if (!tree_first_by_ply) build_tree_ply_index();
    has_failed_descendant = (unsigned char *)xmalloc((size_t)tree_count * sizeof(unsigned char));
    memset(has_failed_descendant, 0, (size_t)tree_count * sizeof(unsigned char));

    for (ply = tree_max_ply_seen; ply >= 0; ply--) {
        int idx;
        for (idx = tree_first_by_ply[ply]; idx >= 0; idx = tree_nodes[idx].next_ply) {
            int e;
            int has = 0;
            for (e = tree_nodes[idx].first_edge; e >= 0; e = tree_edges[e].next) {
                int child = tree_edges[e].child;
                if (child < 0 || child >= tree_count) continue;
                if (tree_nodes[child].calc != CALC_BWIN || has_failed_descendant[child]) {
                    has = 1;
                    break;
                }
            }
            has_failed_descendant[idx] = (unsigned char)has;
        }
    }

    fp = fopen(path, "wb");
    if (!fp) die("cannot open longest failed branch output file");
    fprintf(fp, "tree_id,parent,ply,side,path,root_child,key,orig_label,orig_value,orig_depth,orig_bound,calc_label,calc_depth,edge_count,failed_child_count,failed_child_moves,terminal,reason\r\n");
    for (i = 0; i < tree_count; i++) {
        TreeNode *t = &tree_nodes[i];
        char key[KEY_BUF_SIZE];
        char path_buf[2048];
        char root_child[16];
        char failed_moves[2048];
        if (t->calc == CALC_BWIN) continue;
        if (has_failed_descendant[i]) continue;
        build_key_from_masks(t->black, t->white, t->side, key, sizeof(key));
        build_tree_path_string(i, path_buf, sizeof(path_buf));
        find_root_child_move(i, root_child);
        failed_child_moves_string(i, failed_moves, sizeof(failed_moves));
        fprintf(fp, "%d,%d,%u,%c,%s,%s,%s,%s,%d,%d,%s,%s,%d,%d,%d,%s,%s,%s\r\n",
            i,
            t->parent,
            (unsigned)t->ply,
            t->side == SIDE_BLACK ? 'b' : 'w',
            path_buf,
            root_child,
            key,
            label_name(t->label),
            t->orig_value,
            t->orig_depth,
            bound_name(t->bound),
            calc_name(t->calc),
            t->calc_depth,
            t->edge_count,
            count_failed_children(i),
            failed_moves,
            terminal_name(t->terminal),
            fail_reason_name(i));
        fail_longest_dump_count++;
    }
    fclose(fp);
    free(has_failed_descendant);
}

static void build_edge_path_string(int edge_idx, char *out, int out_size)
{
    char parent_path[2048];
    char mv[16];
    int used;
    out[0] = '\0';
    if (edge_idx < 0 || edge_idx >= tree_edge_count) return;
    build_tree_path_string(tree_edges[edge_idx].parent, parent_path, sizeof(parent_path));
    used = 0;
    if (parent_path[0]) append_text(out, out_size, &used, parent_path);
    if (tree_edges[edge_idx].move_pos >= 0) {
        if (used > 0) append_text(out, out_size, &used, " ");
        pos_to_coord(tree_edges[edge_idx].move_pos, mv);
        append_text(out, out_size, &used, mv);
    }
}

static void write_tree_raw_nodes_output(const char *path)
{
    FILE *fp;
    int i;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open raw tree nodes output file");
    fprintf(fp, "tree_id,pos_idx,parent,move,move_side,ply,side,path,key,orig_label,orig_value,orig_depth,orig_bound,calc_label,calc_depth,chosen_move,default_move,terminal,child_count,edge_count,is_leaf,first_child,last_child,first_edge,last_edge,left,right\r\n");
    for (i = 0; i < tree_count; i++) {
        TreeNode *t = &tree_nodes[i];
        char key[KEY_BUF_SIZE];
        char path_buf[2048];
        char move[16] = "";
        char chosen_move[16] = "";
        char default_move[16] = "";
        build_key_from_masks(t->black, t->white, t->side, key, sizeof(key));
        build_tree_path_string(i, path_buf, sizeof(path_buf));
        if (t->move_pos >= 0) pos_to_coord(t->move_pos, move);
        if (t->chosen_pos >= 0) pos_to_coord(t->chosen_pos, chosen_move);
        if (t->default_pos >= 0) pos_to_coord(t->default_pos, default_move);
        fprintf(fp, "%d,%d,%d,%s,%c,%u,%c,%s,%s,%s,%d,%d,%s,%s,%d,%s,%s,%s,%d,%d,%s,%d,%d,%d,%d,%d,%d\r\n",
            i, t->pos_idx, t->parent, move,
            t->side == SIDE_BLACK ? 'w' : 'b',
            (unsigned)t->ply,
            t->side == SIDE_BLACK ? 'b' : 'w',
            path_buf, key, label_name(t->label), t->orig_value, t->orig_depth,
            bound_name(t->bound), calc_name_raw(t->calc), t->calc_depth,
            chosen_move, default_move, terminal_name(t->terminal),
            t->child_count, t->edge_count, t->edge_count == 0 ? "yes" : "no",
            t->first_child, t->last_child, t->first_edge, t->last_edge, t->left, t->right);
    }
    fclose(fp);
}

static void write_tree_raw_edges_output(const char *path)
{
    FILE *fp;
    int i;
    fp = fopen(path, "wb");
    if (!fp) die("cannot open raw tree edges output file");
    fprintf(fp, "edge_id,parent,child,move,is_transpose,parent_path,edge_path,child_parent_path,parent_key,child_key,parent_side,child_side,parent_ply,child_ply,child_label,child_value,child_depth,child_bound\r\n");
    for (i = 0; i < tree_edge_count; i++) {
        TreeEdge *e = &tree_edges[i];
        TreeNode *pnode;
        TreeNode *cnode;
        char move[16] = "";
        char parent_path[2048];
        char edge_path[2048];
        char child_parent_path[2048];
        char parent_key[KEY_BUF_SIZE];
        char child_key[KEY_BUF_SIZE];
        if (e->parent < 0 || e->parent >= tree_count || e->child < 0 || e->child >= tree_count) continue;
        pnode = &tree_nodes[e->parent];
        cnode = &tree_nodes[e->child];
        if (e->move_pos >= 0) pos_to_coord(e->move_pos, move);
        build_tree_path_string(e->parent, parent_path, sizeof(parent_path));
        build_edge_path_string(i, edge_path, sizeof(edge_path));
        build_tree_path_string(e->child, child_parent_path, sizeof(child_parent_path));
        build_key_from_masks(pnode->black, pnode->white, pnode->side, parent_key, sizeof(parent_key));
        build_key_from_masks(cnode->black, cnode->white, cnode->side, child_key, sizeof(child_key));
        fprintf(fp, "%d,%d,%d,%s,%s,%s,%s,%s,%s,%s,%c,%c,%u,%u,%s,%d,%d,%s\r\n",
            i, e->parent, e->child, move, e->is_transpose ? "yes" : "no",
            parent_path, edge_path, child_parent_path, parent_key, child_key,
            pnode->side == SIDE_BLACK ? 'b' : 'w', cnode->side == SIDE_BLACK ? 'b' : 'w',
            (unsigned)pnode->ply, (unsigned)cnode->ply,
            label_name(cnode->label), cnode->orig_value, cnode->orig_depth, bound_name(cnode->bound));
    }
    fclose(fp);
}

static void write_summary(const char *summary_path)
{
    FILE *fp;
    int i;
    int calc_bwin = 0;
    int calc_fail = 0;
    int exact_count = 0;
    int terminal_black = 0;
    int terminal_white = 0;
    int terminal_both = 0;
    int near_missing_nodes = 0;
    int far_default_nodes = 0;
    int far_explicit_fail_nodes = 0;
    int depth_gt_orig = 0;
    long long near_missing_total = 0;
    long long far_assumed_total = 0;
    int root_idx;
    int tree_calc_bwin = 0;
    int tree_calc_fail = 0;
    int tree_exact_count = 0;
    int tree_terminal_black = 0;
    int tree_terminal_white = 0;
    int tree_terminal_both = 0;
    int tree_near_missing_nodes = 0;
    int tree_far_default_nodes = 0;
    int tree_far_explicit_fail_nodes = 0;
    long long tree_near_missing_total = 0;
    long long tree_far_assumed_total = 0;
    uint64_t empty[MASK_WORDS];
    for (i = 0; i < MASK_WORDS; i++) empty[i] = 0;
    for (i = 0; i < node_count; i++) {
        if (nodes[i].calc == CALC_BWIN) calc_bwin++;
        else calc_fail++;
        if (nodes[i].bound == BOUND_EXACT) exact_count++;
        if (nodes[i].terminal == TERM_BLACK) terminal_black++;
        if (nodes[i].terminal == TERM_WHITE) terminal_white++;
        if (nodes[i].terminal == TERM_BOTH) terminal_both++;
        if (nodes[i].near_missing_count > 0) near_missing_nodes++;
        if (nodes[i].used_default) far_default_nodes++;
        if (nodes[i].far_explicit_fail) far_explicit_fail_nodes++;
        if (nodes[i].orig_depth > 0 && nodes[i].calc_depth > nodes[i].orig_depth) depth_gt_orig++;
        near_missing_total += nodes[i].near_missing_count;
        far_assumed_total += nodes[i].far_assumed_count;
    }
    for (i = 0; i < tree_count; i++) {
        if (tree_nodes[i].calc == CALC_BWIN) tree_calc_bwin++;
        else tree_calc_fail++;
        if (tree_nodes[i].bound == BOUND_EXACT) tree_exact_count++;
        if (tree_nodes[i].terminal == TERM_BLACK) tree_terminal_black++;
        if (tree_nodes[i].terminal == TERM_WHITE) tree_terminal_white++;
        if (tree_nodes[i].terminal == TERM_BOTH) tree_terminal_both++;
        if (tree_nodes[i].near_missing_count > 0) tree_near_missing_nodes++;
        if (tree_nodes[i].used_default) tree_far_default_nodes++;
        if (tree_nodes[i].far_explicit_fail) tree_far_explicit_fail_nodes++;
        tree_near_missing_total += tree_nodes[i].near_missing_count;
        tree_far_assumed_total += tree_nodes[i].far_assumed_count;
    }
    fp = fopen(summary_path, "wb");
    if (!fp) die("cannot open summary file");
    fprintf(fp, "Gomoku33StepsWin near-carpet verifier summary\r\n");
    fprintf(fp, "nodes=%d\r\n", node_count);
    fprintf(fp, "max_ply=%d\r\n", max_ply_seen);
    fprintf(fp, "calc_bwin=%d\r\n", calc_bwin);
    fprintf(fp, "calc_fail=%d\r\n", calc_fail);
    fprintf(fp, "exact_bound=%d\r\n", exact_count);
    fprintf(fp, "terminal_black=%d\r\n", terminal_black);
    fprintf(fp, "terminal_white=%d\r\n", terminal_white);
    fprintf(fp, "terminal_both=%d\r\n", terminal_both);
    fprintf(fp, "defense_radius=%d\r\n", defense_radius);
    fprintf(fp, "default_ratio_percent=%d\r\n", default_ratio_percent);
    fprintf(fp, "strict_far=%s\r\n", strict_far ? "on" : "off");
    fprintf(fp, "white_nodes_with_near_missing=%d\r\n", near_missing_nodes);
    fprintf(fp, "near_missing_total=%lld\r\n", near_missing_total);
    fprintf(fp, "white_nodes_using_far_default=%d\r\n", far_default_nodes);
    fprintf(fp, "far_assumed_total=%lld\r\n", far_assumed_total);
    fprintf(fp, "far_explicit_fail_nodes=%d\r\n", far_explicit_fail_nodes);
    fprintf(fp, "calc_depth_gt_orig=%d\r\n", depth_gt_orig);
    fprintf(fp, "bad_key=%d\r\n", bad_key_count);
    fprintf(fp, "duplicate=%d\r\n", duplicate_count);
    fprintf(fp, "errors=%d\r\n", error_count);
    fprintf(fp, "errors_written_limit=%d\r\n", ERROR_LIMIT);
    fprintf(fp, "guide_original=%s\r\n", guide_original ? "on" : "off");
    fprintf(fp, "max_total_ply=%d\r\n", max_total_ply);
    fprintf(fp, "prune_openings=%s\r\n", prune_openings_enabled ? "on" : "off");
    fprintf(fp, "prune_h8_wl=%s\r\n", prune_h8_wl_enabled ? "on" : "off");
    fprintf(fp, "prune_removed_nodes=%d\r\n", prune_removed_nodes);
    fprintf(fp, "prune_removed_edges=%d\r\n", prune_removed_edges);
    fprintf(fp, "prune_removed_unlabeled_nodes=%d\r\n", prune_removed_unlabeled_nodes);
    fprintf(fp, "prune_removed_reverse_label_nodes=%d\r\n", prune_removed_reverse_label_nodes);
    fprintf(fp, "vcf_enabled=%s\r\n", vcf_enabled ? "on" : "off");
    fprintf(fp, "vcf_target=%s\r\n", vcf_target_name());
    fprintf(fp, "vcf_max_ply=%d\r\n", vcf_max_ply);
    fprintf(fp, "vcf_total_ply=%d\r\n", vcf_total_ply);
    fprintf(fp, "vcf_skipped_over_total_ply=%d\r\n", vcf_skipped_over_total_ply);
    fprintf(fp, "vcf_target_nodes=%d\r\n", vcf_target_nodes);
    fprintf(fp, "vcf_nodes_tested=%d\r\n", vcf_nodes_tested);
    fprintf(fp, "vcf_nodes_win=%d\r\n", vcf_nodes_win);
    fprintf(fp, "vcf_cache_bits=%d\r\n", vcf_cache_bits);
    fprintf(fp, "vcf_cache_hits=%d\r\n", vcf_cache_hits);
    fprintf(fp, "vcf_cache_stores=%d\r\n", vcf_cache_stores);
    fprintf(fp, "vcf_node_limit_hits=%d\r\n", vcf_node_limit_hits);
    fprintf(fp, "progress_interval_sec=%d\r\n", progress_interval_sec);
    fprintf(fp, "vcf_record_branch=%s\r\n", record_vcf_branch ? "on" : "off");
    fprintf(fp, "vcf_recorded_roots=%d\r\n", vcf_recorded_roots);
    fprintf(fp, "vcf_added_nodes=%d\r\n", vcf_added_nodes);
    fprintf(fp, "vcf_added_edges=%d\r\n", vcf_added_edges);
    fprintf(fp, "vct_enabled=%s\r\n", vct_enabled ? "on" : "off");
    fprintf(fp, "vct_max_ply=%d\r\n", vct_max_ply);
    fprintf(fp, "vct_total_ply=%d\r\n", vct_total_ply);
    fprintf(fp, "vct_skipped_over_total_ply=%d\r\n", vct_skipped_over_total_ply);
    fprintf(fp, "vct_target_nodes=%d\r\n", vct_target_nodes);
    fprintf(fp, "vct_nodes_tested=%d\r\n", vct_nodes_tested);
    fprintf(fp, "vct_nodes_win=%d\r\n", vct_nodes_win);
    fprintf(fp, "vct_cache_bits=%d\r\n", vct_cache_bits);
    fprintf(fp, "vct_cache_hits=%d\r\n", vct_cache_hits);
    fprintf(fp, "vct_cache_stores=%d\r\n", vct_cache_stores);
    fprintf(fp, "vct_node_limit_hits=%d\r\n", vct_node_limit_hits);
    fprintf(fp, "vct_max_defenses=%d\r\n", vct_max_defenses);
    fprintf(fp, "vct_max_attacks=%d\r\n", vct_max_attacks);
    fprintf(fp, "trust_leaf_labels=%s\r\n", trust_leaf_labels_enabled ? "on" : "off");
    fprintf(fp, "trusted_w_leaf_count=%d\r\n", trusted_w_leaf_count);
    fprintf(fp, "trusted_l_leaf_count=%d\r\n", trusted_l_leaf_count);
    fprintf(fp, "trusted_black_win_leaf_count=%d\r\n", trusted_black_win_leaf_count);
    fprintf(fp, "trusted_black_loss_leaf_count=%d\r\n", trusted_black_loss_leaf_count);
    fprintf(fp, "trusted_other_leaf_count=%d\r\n", trusted_other_leaf_count);
    fprintf(fp, "trusted_internal_ignored_count=%d\r\n", trusted_internal_ignored_count);
    fprintf(fp, "extract_proof_tree=%s\r\n", extract_proof_tree_enabled ? "on" : "off");
    fprintf(fp, "proof_root_win=%s\r\n", proof_root_win ? "yes" : "no");
    fprintf(fp, "proof_extracted=%s\r\n", proof_extracted ? "yes" : "no");
    fprintf(fp, "proof_tree_nodes=%d\r\n", proof_tree_nodes);
    fprintf(fp, "proof_tree_edges=%d\r\n", proof_tree_edges);
    fprintf(fp, "proof_black_choice_nodes=%d\r\n", proof_black_choice_nodes);
    fprintf(fp, "proof_white_cover_nodes=%d\r\n", proof_white_cover_nodes);
    fprintf(fp, "dump_fail_longest=%s\r\n", fail_longest_dump_enabled ? "on" : "off");
    fprintf(fp, "fail_longest_dump_count=%d\r\n", fail_longest_dump_count);
    fprintf(fp, "tree_root_center=h8\r\n");
    fprintf(fp, "tree_nodes=%d\r\n", tree_count);
    fprintf(fp, "tree_reachable_positions=%d\r\n", tree_reachable_positions);
    fprintf(fp, "tree_edges=%d\r\n", tree_edge_count);
    fprintf(fp, "tree_found_edges=%d\r\n", tree_found_edges);
    fprintf(fp, "tree_transpose_edges_skipped=%d\r\n", tree_transpose_edges);
    fprintf(fp, "tree_calc_bwin=%d\r\n", tree_calc_bwin);
    fprintf(fp, "tree_calc_fail=%d\r\n", tree_calc_fail);
    fprintf(fp, "tree_exact_bound=%d\r\n", tree_exact_count);
    fprintf(fp, "tree_terminal_black=%d\r\n", tree_terminal_black);
    fprintf(fp, "tree_terminal_white=%d\r\n", tree_terminal_white);
    fprintf(fp, "tree_terminal_both=%d\r\n", tree_terminal_both);
    fprintf(fp, "tree_white_nodes_with_near_missing=%d\r\n", tree_near_missing_nodes);
    fprintf(fp, "tree_near_missing_total=%lld\r\n", tree_near_missing_total);
    fprintf(fp, "tree_white_nodes_using_far_default=%d\r\n", tree_far_default_nodes);
    fprintf(fp, "tree_far_assumed_total=%lld\r\n", tree_far_assumed_total);
    fprintf(fp, "tree_far_explicit_fail_nodes=%d\r\n", tree_far_explicit_fail_nodes);
    if (tree_root >= 0) {
        fprintf(fp, "tree_root_id=%d\r\n", tree_root);
        fprintf(fp, "tree_root_pos_idx=%d\r\n", tree_nodes[tree_root].pos_idx);
        fprintf(fp, "tree_root_calc=%s\r\n", calc_name(tree_nodes[tree_root].calc));
        fprintf(fp, "tree_root_depth=%d\r\n", tree_nodes[tree_root].calc_depth);
        if (vcf_enabled && tree_vcf_win && tree_root < vcf_original_tree_count && tree_vcf_win[tree_root]) {
            fprintf(fp, "tree_root_vcf=win\r\n");
            fprintf(fp, "tree_root_vcf_depth=%d\r\n", tree_vcf_depth[tree_root]);
        } else {
            fprintf(fp, "tree_root_vcf=fail\r\n");
            fprintf(fp, "tree_root_vcf_depth=-1\r\n");
        }
        if (vct_enabled && tree_vct_win && tree_root < vct_original_tree_count && tree_vct_win[tree_root]) {
            fprintf(fp, "tree_root_vct=win\r\n");
            fprintf(fp, "tree_root_vct_depth=%d\r\n", tree_vct_depth[tree_root]);
        } else {
            fprintf(fp, "tree_root_vct=fail\r\n");
            fprintf(fp, "tree_root_vct_depth=-1\r\n");
        }
        fprintf(fp, "tree_root_child_count=%d\r\n", tree_nodes[tree_root].child_count);
    } else {
        fprintf(fp, "tree_root_missing=h8\r\n");
    }
    root_idx = node_count > 0 ? hash_find_masks(empty, empty, SIDE_BLACK) : -1;
    if (root_idx >= 0) {
        fprintf(fp, "root_key=f-15-15---b\r\n");
        fprintf(fp, "root_calc=%s\r\n", calc_name(nodes[root_idx].calc));
        fprintf(fp, "root_depth=%d\r\n", nodes[root_idx].calc_depth);
        if (nodes[root_idx].chosen_pos >= 0) {
            char mv[16];
            pos_to_coord(nodes[root_idx].chosen_pos, mv);
            fprintf(fp, "root_chosen_move=%s\r\n", mv);
        }
    } else {
        fprintf(fp, "root_key_missing=f-15-15---b\r\n");
    }
    fclose(fp);
}

static void usage(void)
{
    printf("usage:\n");
    printf("  verify_carpet.exe rapfi_with_depth.txt relabel.csv errors.csv summary.txt [options]\n");
    printf("  verify_carpet.exe --load-treebin tree.g33 tree.csv errors.csv summary.txt [options]\n");
    printf("options:\n");
    printf("  --save-treebin FILE  export generated tree in binary format\n");
    printf("  --load-treebin FILE  load binary tree instead of csv database\n");
    printf("  --tree FILE          export generated tree csv, default tree.csv\n");
    printf("  --no-tree            do not export tree csv\n");
    printf("  --export-tree-raw    export loaded tree nodes exactly as stored, without proof recompute\n");
    printf("  --export-tree-edges FILE export loaded tree edges exactly as stored\n");
    printf("  --no-recompute       skip recomputing tree marks after --load-treebin\n");
    printf("  --no-error           do not create an error CSV unless program aborts\n");
    printf("  --no-guide           do not use original depth as tie breaker\n");
    printf("  --radius N           white defenses only required within N rings from black stones, default 3\n");
    printf("  --default-ratio N    far default requires N percent majority among near replies, default 60\n");
    printf("  --strict-far         explicit far child failure also fails the node\n");
    printf("  --vcf                use VCF solver as proof leaves before tree recursion\n");
    printf("  --vcf-target MODE    VCF targets: wleaves, leaves, all; default wleaves\n");
    printf("  --vcf-ply N          maximum VCF proof length in plies, default 35\n");
    printf("  --vcf-total-ply N    skip VCF leaves whose current ply leaves no room, default 35\n");
    printf("  --max-total-ply N    prune/search total ply limit, default 35\n");
    printf("  --prune-h8-wl        keep H8-rooted W/L-labeled branches only, and <=N ply\n");
    printf("  --prune-openings     keep only <=N ply and the two opening-3 prefixes\n");
    printf("  --opening3 LIST      two 3-move openings, e.g. h8g8f7,h8g8g7\n");
    printf("  --record-vcf         append shortest VCF proof branches into the tree\n");
    printf("  --vct                use VCT solver on tree leaves before tree recursion\n");
    printf("  --vct-ply N          maximum VCT proof length in plies, default 35\n");
    printf("  --vct-total-ply N    final total ply limit for VCT, default 35\n");
    printf("  --vct-cache-bits N   VCT memo table size as 2^N entries, default 20\n");
    printf("  --vct-node-limit N   maximum recursive nodes per VCT leaf, default 200000\n");
    printf("  --vct-defense-limit N maximum VCT defense points, default 16\n");
    printf("  --vct-attack-limit N maximum VCT attack candidates, default 64\n");
    printf("  --trust-leaf-labels trust W/L labels on leaves only and propagate upward\n");
    printf("  --extract-proof-tree keep only the minimal verified proof tree after propagation\n");
    printf("  --dump-fail-longest FILE dump deepest unproved branches after propagation\n");
    printf("  --vcf-cache-bits N   VCF memo table size as 2^N entries, default 20\n");
    printf("  --vcf-node-limit N   maximum recursive nodes per VCF root, default 200000\n");
    printf("  --progress-sec N     print progress every N seconds, 0 disables, default 5\n");
}

int main(int argc, char **argv)
{
    const char *input_path;
    const char *output_path;
    const char *error_path;
    const char *summary_path;
    int i;
    if (argc >= 2 && strcmp(argv[1], "--load-treebin") == 0) {
        if (argc < 6) {
            usage();
            return 1;
        }
        tree_binary_input_path = argv[2];
        output_path = argv[3];
        error_path = argv[4];
        summary_path = argv[5];
        for (i = 6; i < argc; i++) {
            if (strcmp(argv[i], "--export-tree-raw") == 0) export_tree_raw_enabled = 1;
            else if (strcmp(argv[i], "--export-tree-edges") == 0 && i + 1 < argc) {
                tree_edges_output_path = argv[++i];
                write_tree_edges_output_file = 1;
            }
            else if (strcmp(argv[i], "--no-recompute") == 0) no_recompute_enabled = 1;
            else if (strcmp(argv[i], "--no-error") == 0) no_error_file_enabled = 1;
            else if (strcmp(argv[i], "--strict-far") == 0) strict_far = 1;
            else if (strcmp(argv[i], "--vcf") == 0) vcf_enabled = 1;
            else if (strcmp(argv[i], "--vct") == 0) vct_enabled = 1;
        else if (strcmp(argv[i], "--trust-leaf-labels") == 0) trust_leaf_labels_enabled = 1;
        else if (strcmp(argv[i], "--extract-proof-tree") == 0) extract_proof_tree_enabled = 1;
        else if (strcmp(argv[i], "--dump-fail-longest") == 0 && i + 1 < argc) {
            fail_longest_output_path = argv[++i];
            fail_longest_dump_enabled = 1;
        }
            else if (strcmp(argv[i], "--vcf-target") == 0 && i + 1 < argc) {
                const char *mode = argv[++i];
                if (strcmp(mode, "all") == 0) vcf_target_mode = VCF_TARGET_ALL;
                else if (strcmp(mode, "leaves") == 0) vcf_target_mode = VCF_TARGET_LEAVES;
                else vcf_target_mode = VCF_TARGET_WLEAVES;
            }
            else if (strcmp(argv[i], "--vcf-ply") == 0 && i + 1 < argc) {
                vcf_max_ply = atoi(argv[++i]);
                if (vcf_max_ply < 1) vcf_max_ply = 1;
                if (vcf_max_ply > 225) vcf_max_ply = 225;
            } else if (strcmp(argv[i], "--vcf-total-ply") == 0 && i + 1 < argc) {
                vcf_total_ply = atoi(argv[++i]);
                if (vcf_total_ply < 1) vcf_total_ply = 1;
                if (vcf_total_ply > 225) vcf_total_ply = 225;
            } else if (strcmp(argv[i], "--vcf-cache-bits") == 0 && i + 1 < argc) {
                vcf_cache_bits = atoi(argv[++i]);
                if (vcf_cache_bits < 12) vcf_cache_bits = 12;
                if (vcf_cache_bits > 24) vcf_cache_bits = 24;
            } else if (strcmp(argv[i], "--vcf-node-limit") == 0 && i + 1 < argc) {
                vcf_search_node_limit = atoi(argv[++i]);
                if (vcf_search_node_limit < 1000) vcf_search_node_limit = 1000;
            } else if (strcmp(argv[i], "--vct-ply") == 0 && i + 1 < argc) {
                vct_max_ply = atoi(argv[++i]);
                if (vct_max_ply < 1) vct_max_ply = 1;
                if (vct_max_ply > 225) vct_max_ply = 225;
            } else if (strcmp(argv[i], "--vct-total-ply") == 0 && i + 1 < argc) {
                vct_total_ply = atoi(argv[++i]);
                if (vct_total_ply < 1) vct_total_ply = 1;
                if (vct_total_ply > 225) vct_total_ply = 225;
            } else if (strcmp(argv[i], "--vct-cache-bits") == 0 && i + 1 < argc) {
                vct_cache_bits = atoi(argv[++i]);
                if (vct_cache_bits < 12) vct_cache_bits = 12;
                if (vct_cache_bits > 24) vct_cache_bits = 24;
            } else if (strcmp(argv[i], "--vct-node-limit") == 0 && i + 1 < argc) {
                vct_search_node_limit = atoi(argv[++i]);
                if (vct_search_node_limit < 1000) vct_search_node_limit = 1000;
            } else if (strcmp(argv[i], "--vct-defense-limit") == 0 && i + 1 < argc) {
                vct_max_defenses = atoi(argv[++i]);
                if (vct_max_defenses < 1) vct_max_defenses = 1;
                if (vct_max_defenses > BOARD_CELLS) vct_max_defenses = BOARD_CELLS;
            } else if (strcmp(argv[i], "--vct-attack-limit") == 0 && i + 1 < argc) {
                vct_max_attacks = atoi(argv[++i]);
                if (vct_max_attacks < 1) vct_max_attacks = 1;
                if (vct_max_attacks > BOARD_CELLS) vct_max_attacks = BOARD_CELLS;
            } else if (strcmp(argv[i], "--progress-sec") == 0 && i + 1 < argc) {
                progress_interval_sec = atoi(argv[++i]);
                if (progress_interval_sec < 0) progress_interval_sec = 0;
            } else if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) {
                max_total_ply = atoi(argv[++i]);
                if (max_total_ply < 1) max_total_ply = 1;
                if (max_total_ply > 225) max_total_ply = 225;
                vcf_total_ply = max_total_ply;
                vct_total_ply = max_total_ply;
            } else if (strcmp(argv[i], "--prune-openings") == 0) prune_openings_enabled = 1;
            else if (strcmp(argv[i], "--prune-h8-wl") == 0) prune_h8_wl_enabled = 1;
            else if (strcmp(argv[i], "--record-vcf") == 0) record_vcf_branch = 1;
            else if (strcmp(argv[i], "--opening3") == 0 && i + 1 < argc) {
                if (!parse_opening3_string(argv[++i])) die("bad --opening3, expected h8g8f7,h8g8g7");
            } else if (strcmp(argv[i], "--save-treebin") == 0 && i + 1 < argc) {
                tree_binary_output_path = argv[++i];
                write_tree_binary_file = 1;
            } else if (strcmp(argv[i], "--tree") == 0 && i + 1 < argc) tree_output_path = argv[++i];
            else if (strcmp(argv[i], "--no-tree") == 0) write_tree_file = 0;
            else if (strcmp(argv[i], "--radius") == 0 && i + 1 < argc) {
                defense_radius = atoi(argv[++i]);
                if (defense_radius < 0) defense_radius = 0;
                if (defense_radius > 14) defense_radius = 14;
            } else if (strcmp(argv[i], "--default-ratio") == 0 && i + 1 < argc) {
                default_ratio_percent = atoi(argv[++i]);
                if (default_ratio_percent < 1) default_ratio_percent = 1;
                if (default_ratio_percent > 100) default_ratio_percent = 100;
            }
        }
        if (!no_error_file_enabled && !is_nul_path(error_path)) {
            err_fp = fopen(error_path, "wb");
            if (!err_fp) die("cannot open error file");
            fprintf(err_fp, "type,key,detail\r\n");
        }
        printf("loading binary tree.\n");
        read_tree_binary(tree_binary_input_path);
        printf("loaded tree nodes: %d edges: %d\n", tree_count, tree_edge_count);
        if (prune_openings_enabled) {
            printf("pruning tree to two opening-3 branches and max ply %d.\n", max_total_ply);
            prune_tree_openings_and_ply();
            printf("pruned tree nodes: %d edges: %d removed_nodes=%d removed_edges=%d\n", tree_count, tree_edge_count, prune_removed_nodes, prune_removed_edges);
        }
        if (prune_h8_wl_enabled) {
            printf("pruning tree to H8-rooted W/L branches and max ply %d.\n", max_total_ply);
            prune_tree_h8_wl_and_ply();
            printf("pruned tree nodes: %d edges: %d removed_nodes=%d removed_edges=%d\n", tree_count, tree_edge_count, prune_removed_nodes, prune_removed_edges);
        }
        if (vcf_enabled) {
            printf("computing VCF leaves, target=%s.\n", vcf_target_name());
            compute_tree_vcf();
        }
        if (vct_enabled) {
            printf("computing VCT leaves.\n");
            compute_tree_vct();
        }
        if (trust_leaf_labels_enabled) {
            printf("propagating trusted W/L leaf labels.\n");
            recompute_tree_from_trusted_leaf_labels();
            if (fail_longest_dump_enabled && fail_longest_output_path) {
                printf("dumping longest unproved branches.\n");
                dump_longest_failed_branches(fail_longest_output_path);
            }
            if (extract_proof_tree_enabled) {
                printf("extracting minimal trusted-label proof tree.\n");
                extract_minimal_label_proof_tree();
            }
        } else if (no_recompute_enabled || export_tree_raw_enabled) {
            printf("skipping tree mark recompute; exporting loaded tree content as-is.\n");
        } else {
            printf("recomputing tree marks.\n");
            recompute_tree_marks();
        }
        if (write_tree_binary_file && tree_binary_output_path) {
            printf("writing binary tree.\n");
            rebuild_tree_indexes();
            write_tree_binary(tree_binary_output_path);
        }
        if (export_tree_raw_enabled) {
            printf("writing raw tree nodes CSV.\n");
            write_tree_raw_nodes_output(output_path);
            if (write_tree_edges_output_file && tree_edges_output_path) {
                printf("writing raw tree edges CSV.\n");
                write_tree_raw_edges_output(tree_edges_output_path);
            }
        } else {
            printf("writing tree output.\n");
            write_tree_output(output_path);
            if (write_tree_file) write_tree_output(tree_output_path);
        }
        write_summary(summary_path);
        if (err_fp) fclose(err_fp);
        printf("done. errors=%d\n", error_count);
        printf("tree output: %s\n", output_path);
        if (!no_error_file_enabled && !is_nul_path(error_path)) printf("errors: %s\n", error_path);
        printf("summary: %s\n", summary_path);
        if (write_tree_binary_file && tree_binary_output_path) printf("treebin: %s\n", tree_binary_output_path);
        return 0;
    }
    if (argc < 5) {
        usage();
        return 1;
    }
    input_path = argv[1];
    output_path = argv[2];
    error_path = argv[3];
    summary_path = argv[4];
    for (i = 5; i < argc; i++) {
        if (strcmp(argv[i], "--export-tree-raw") == 0) export_tree_raw_enabled = 1;
        else if (strcmp(argv[i], "--export-tree-edges") == 0 && i + 1 < argc) {
            tree_edges_output_path = argv[++i];
            write_tree_edges_output_file = 1;
        }
        else if (strcmp(argv[i], "--no-recompute") == 0) no_recompute_enabled = 1;
        else if (strcmp(argv[i], "--no-error") == 0) no_error_file_enabled = 1;
        else if (strcmp(argv[i], "--no-guide") == 0) guide_original = 0;
        else if (strcmp(argv[i], "--strict-far") == 0) strict_far = 1;
        else if (strcmp(argv[i], "--vcf") == 0) vcf_enabled = 1;
        else if (strcmp(argv[i], "--vct") == 0) vct_enabled = 1;
        else if (strcmp(argv[i], "--trust-leaf-labels") == 0) trust_leaf_labels_enabled = 1;
        else if (strcmp(argv[i], "--extract-proof-tree") == 0) extract_proof_tree_enabled = 1;
        else if (strcmp(argv[i], "--dump-fail-longest") == 0 && i + 1 < argc) {
            fail_longest_output_path = argv[++i];
            fail_longest_dump_enabled = 1;
        }
        else if (strcmp(argv[i], "--vcf-target") == 0 && i + 1 < argc) {
            const char *mode = argv[++i];
            if (strcmp(mode, "all") == 0) vcf_target_mode = VCF_TARGET_ALL;
            else if (strcmp(mode, "leaves") == 0) vcf_target_mode = VCF_TARGET_LEAVES;
            else vcf_target_mode = VCF_TARGET_WLEAVES;
        }
        else if (strcmp(argv[i], "--vcf-ply") == 0 && i + 1 < argc) {
            vcf_max_ply = atoi(argv[++i]);
            if (vcf_max_ply < 1) vcf_max_ply = 1;
            if (vcf_max_ply > 225) vcf_max_ply = 225;
        } else if (strcmp(argv[i], "--vcf-total-ply") == 0 && i + 1 < argc) {
            vcf_total_ply = atoi(argv[++i]);
            if (vcf_total_ply < 1) vcf_total_ply = 1;
            if (vcf_total_ply > 225) vcf_total_ply = 225;
        } else if (strcmp(argv[i], "--vcf-cache-bits") == 0 && i + 1 < argc) {
            vcf_cache_bits = atoi(argv[++i]);
            if (vcf_cache_bits < 12) vcf_cache_bits = 12;
            if (vcf_cache_bits > 24) vcf_cache_bits = 24;
        } else if (strcmp(argv[i], "--vcf-node-limit") == 0 && i + 1 < argc) {
            vcf_search_node_limit = atoi(argv[++i]);
            if (vcf_search_node_limit < 1000) vcf_search_node_limit = 1000;
        } else if (strcmp(argv[i], "--vct-ply") == 0 && i + 1 < argc) {
            vct_max_ply = atoi(argv[++i]);
            if (vct_max_ply < 1) vct_max_ply = 1;
            if (vct_max_ply > 225) vct_max_ply = 225;
        } else if (strcmp(argv[i], "--vct-total-ply") == 0 && i + 1 < argc) {
            vct_total_ply = atoi(argv[++i]);
            if (vct_total_ply < 1) vct_total_ply = 1;
            if (vct_total_ply > 225) vct_total_ply = 225;
        } else if (strcmp(argv[i], "--vct-cache-bits") == 0 && i + 1 < argc) {
            vct_cache_bits = atoi(argv[++i]);
            if (vct_cache_bits < 12) vct_cache_bits = 12;
            if (vct_cache_bits > 24) vct_cache_bits = 24;
        } else if (strcmp(argv[i], "--vct-node-limit") == 0 && i + 1 < argc) {
            vct_search_node_limit = atoi(argv[++i]);
            if (vct_search_node_limit < 1000) vct_search_node_limit = 1000;
        } else if (strcmp(argv[i], "--vct-defense-limit") == 0 && i + 1 < argc) {
            vct_max_defenses = atoi(argv[++i]);
            if (vct_max_defenses < 1) vct_max_defenses = 1;
            if (vct_max_defenses > BOARD_CELLS) vct_max_defenses = BOARD_CELLS;
        } else if (strcmp(argv[i], "--vct-attack-limit") == 0 && i + 1 < argc) {
            vct_max_attacks = atoi(argv[++i]);
            if (vct_max_attacks < 1) vct_max_attacks = 1;
            if (vct_max_attacks > BOARD_CELLS) vct_max_attacks = BOARD_CELLS;
        } else if (strcmp(argv[i], "--progress-sec") == 0 && i + 1 < argc) {
            progress_interval_sec = atoi(argv[++i]);
            if (progress_interval_sec < 0) progress_interval_sec = 0;
        } else if (strcmp(argv[i], "--max-total-ply") == 0 && i + 1 < argc) {
            max_total_ply = atoi(argv[++i]);
            if (max_total_ply < 1) max_total_ply = 1;
            if (max_total_ply > 225) max_total_ply = 225;
            vcf_total_ply = max_total_ply;
            vct_total_ply = max_total_ply;
        } else if (strcmp(argv[i], "--prune-openings") == 0) prune_openings_enabled = 1;
        else if (strcmp(argv[i], "--prune-h8-wl") == 0) prune_h8_wl_enabled = 1;
        else if (strcmp(argv[i], "--record-vcf") == 0) record_vcf_branch = 1;
        else if (strcmp(argv[i], "--opening3") == 0 && i + 1 < argc) {
            if (!parse_opening3_string(argv[++i])) die("bad --opening3, expected h8g8f7,h8g8g7");
        } else if (strcmp(argv[i], "--no-tree") == 0) write_tree_file = 0;
        else if (strcmp(argv[i], "--tree") == 0 && i + 1 < argc) tree_output_path = argv[++i];
        else if (strcmp(argv[i], "--save-treebin") == 0 && i + 1 < argc) {
            tree_binary_output_path = argv[++i];
            write_tree_binary_file = 1;
        }
        else if (strcmp(argv[i], "--radius") == 0 && i + 1 < argc) {
            defense_radius = atoi(argv[++i]);
            if (defense_radius < 0) defense_radius = 0;
            if (defense_radius > 14) defense_radius = 14;
        } else if (strcmp(argv[i], "--default-ratio") == 0 && i + 1 < argc) {
            default_ratio_percent = atoi(argv[++i]);
            if (default_ratio_percent < 1) default_ratio_percent = 1;
            if (default_ratio_percent > 100) default_ratio_percent = 100;
        }
    }
    if (!no_error_file_enabled && !is_nul_path(error_path)) {
        err_fp = fopen(error_path, "wb");
        if (!err_fp) die("cannot open error file");
        fprintf(err_fp, "type,key,detail\r\n");
    }
    printf("loading csv.\n");
    load_csv(input_path);
    printf("loaded nodes: %d\n", node_count);
    printf("max ply: %d\n", max_ply_seen);
    printf("radius: %d\n", defense_radius);
    printf("default ratio: %d\n", default_ratio_percent);
    printf("recomputing marks.\n");
    recompute_marks();
    printf("building tree from center root.\n");
    build_tree_from_positions();
    rebuild_tree_indexes();
    if (prune_openings_enabled) {
        printf("pruning tree to two opening-3 branches and max ply %d.\n", max_total_ply);
        prune_tree_openings_and_ply();
        printf("pruned tree nodes: %d edges: %d removed_nodes=%d removed_edges=%d\n", tree_count, tree_edge_count, prune_removed_nodes, prune_removed_edges);
    }
    if (prune_h8_wl_enabled) {
        printf("pruning tree to H8-rooted W/L branches and max ply %d.\n", max_total_ply);
        prune_tree_h8_wl_and_ply();
        printf("pruned tree nodes: %d edges: %d removed_nodes=%d removed_edges=%d\n", tree_count, tree_edge_count, prune_removed_nodes, prune_removed_edges);
    }
    if (vcf_enabled) {
        printf("computing VCF leaves, target=%s.\n", vcf_target_name());
        compute_tree_vcf();
    }
    if (vct_enabled) {
        printf("computing VCT leaves.\n");
        compute_tree_vct();
    }
    if (trust_leaf_labels_enabled) {
        printf("propagating trusted W/L leaf labels.\n");
        recompute_tree_from_trusted_leaf_labels();
        if (fail_longest_dump_enabled && fail_longest_output_path) {
            printf("dumping longest unproved branches.\n");
            dump_longest_failed_branches(fail_longest_output_path);
        }
        if (extract_proof_tree_enabled) {
            printf("extracting minimal trusted-label proof tree.\n");
            extract_minimal_label_proof_tree();
        }
    } else if (vcf_enabled || vct_enabled) {
        printf("recomputing tree marks.\n");
        recompute_tree_marks();
    }
    export_tree_to_positions();
    if (write_tree_binary_file && tree_binary_output_path) {
        printf("writing binary tree.\n");
        write_tree_binary(tree_binary_output_path);
    }
    if (export_tree_raw_enabled) {
        printf("writing raw tree nodes CSV.\n");
        write_tree_raw_nodes_output(output_path);
        if (write_tree_edges_output_file && tree_edges_output_path) {
            printf("writing raw tree edges CSV.\n");
            write_tree_raw_edges_output(tree_edges_output_path);
        }
    } else {
        printf("writing output.\n");
        write_output(output_path);
        if (write_tree_file) write_tree_output(tree_output_path);
    }
    write_summary(summary_path);
    if (err_fp) fclose(err_fp);
    printf("done. errors=%d\n", error_count);
    printf("output: %s\n", output_path);
    if (!no_error_file_enabled && !is_nul_path(error_path)) printf("errors: %s\n", error_path);
    printf("summary: %s\n", summary_path);
    if (write_tree_file) printf("tree: %s\n", tree_output_path);
    if (write_tree_binary_file && tree_binary_output_path) printf("treebin: %s\n", tree_binary_output_path);
    return 0;
}
