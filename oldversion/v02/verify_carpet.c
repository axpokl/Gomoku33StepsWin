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
#define ERROR_LIMIT 100000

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

typedef struct Node {
    uint64_t black[MASK_WORDS];
    uint64_t white[MASK_WORDS];
    int hash_next;
    int next_ply;
    int chosen_pos;
    int orig_value;
    int orig_depth;
    int calc_depth;
    unsigned short ply;
    unsigned short legal_count;
    unsigned short missing_count;
    unsigned short child_found_count;
    unsigned char side;
    unsigned char terminal;
    unsigned char bound;
    unsigned char label;
    unsigned char calc;
    unsigned char duplicate;
    unsigned char reserved1;
    unsigned char reserved2;
} Node;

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
static FILE *err_fp = NULL;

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
                int missing = 0;
                int found = 0;
                for (pos = 0; pos < BOARD_CELLS; pos++) {
                    uint64_t w2[MASK_WORDS];
                    int child;
                    if (bit_test(n->black, pos) || bit_test(n->white, pos)) continue;
                    copy_mask(w2, n->white);
                    bit_set(w2, pos);
                    child = hash_find_masks(n->black, w2, SIDE_BLACK);
                    if (child < 0 || nodes[child].duplicate) {
                        ok = 0;
                        missing++;
                        continue;
                    }
                    found++;
                    if (nodes[child].calc != CALC_BWIN || nodes[child].calc_depth < 0) {
                        ok = 0;
                    } else if (nodes[child].calc_depth > worst) {
                        worst = nodes[child].calc_depth;
                    }
                }
                n->child_found_count = (unsigned short)found;
                n->missing_count = missing > USHRT_MAX ? USHRT_MAX : (unsigned short)missing;
                if (ok) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = worst + 1;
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

static const char *terminal_name(int terminal)
{
    switch (terminal) {
    case TERM_BLACK: return "black_five";
    case TERM_WHITE: return "white_five";
    case TERM_BOTH: return "both_five";
    default: return "none";
    }
}

static void write_output(const char *out_path)
{
    FILE *fp;
    int i;
    fp = fopen(out_path, "wb");
    if (!fp) die("cannot open output file");
    fprintf(fp, "key,side,ply,orig_label,orig_value,orig_depth,orig_bound,calc_label,calc_depth,chosen_move,child_found,legal_count,missing_count,terminal,note\r\n");
    for (i = 0; i < node_count; i++) {
        Node *n = &nodes[i];
        char key[KEY_BUF_SIZE];
        char chosen_move[16] = "";
        const char *note = "";
        build_key_from_masks(n->black, n->white, n->side, key, sizeof(key));
        if (n->chosen_pos >= 0) pos_to_coord(n->chosen_pos, chosen_move);
        if (n->duplicate) note = "duplicate";
        else if (n->missing_count > 0) note = "missing_white_defense";
        else if (n->orig_depth > 0 && n->calc_depth > n->orig_depth) note = "calc_depth_gt_orig";
        else if (n->terminal == TERM_BLACK) note = "black_five";
        else if (n->terminal == TERM_WHITE) note = "white_five";
        else if (n->terminal == TERM_BOTH) note = "both_five";
        fprintf(fp, "%s,%c,%u,%s,%d,%d,%s,%s,%d,%s,%u,%u,%u,%s,%s\r\n",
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
            (unsigned)n->child_found_count,
            (unsigned)n->legal_count,
            (unsigned)n->missing_count,
            terminal_name(n->terminal),
            note);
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
    int missing_nodes = 0;
    int depth_gt_orig = 0;
    int root_idx;
    uint64_t empty[MASK_WORDS];
    for (i = 0; i < MASK_WORDS; i++) empty[i] = 0;
    for (i = 0; i < node_count; i++) {
        if (nodes[i].calc == CALC_BWIN) calc_bwin++;
        else calc_fail++;
        if (nodes[i].bound == BOUND_EXACT) exact_count++;
        if (nodes[i].terminal == TERM_BLACK) terminal_black++;
        if (nodes[i].terminal == TERM_WHITE) terminal_white++;
        if (nodes[i].terminal == TERM_BOTH) terminal_both++;
        if (nodes[i].missing_count > 0) missing_nodes++;
        if (nodes[i].orig_depth > 0 && nodes[i].calc_depth > nodes[i].orig_depth) depth_gt_orig++;
    }
    fp = fopen(summary_path, "wb");
    if (!fp) die("cannot open summary file");
    fprintf(fp, "Gomoku33StepsWin carpet verifier summary\r\n");
    fprintf(fp, "nodes=%d\r\n", node_count);
    fprintf(fp, "max_ply=%d\r\n", max_ply_seen);
    fprintf(fp, "calc_bwin=%d\r\n", calc_bwin);
    fprintf(fp, "calc_fail=%d\r\n", calc_fail);
    fprintf(fp, "exact_bound=%d\r\n", exact_count);
    fprintf(fp, "terminal_black=%d\r\n", terminal_black);
    fprintf(fp, "terminal_white=%d\r\n", terminal_white);
    fprintf(fp, "terminal_both=%d\r\n", terminal_both);
    fprintf(fp, "white_nodes_with_missing_defense=%d\r\n", missing_nodes);
    fprintf(fp, "calc_depth_gt_orig=%d\r\n", depth_gt_orig);
    fprintf(fp, "bad_key=%d\r\n", bad_key_count);
    fprintf(fp, "duplicate=%d\r\n", duplicate_count);
    fprintf(fp, "errors=%d\r\n", error_count);
    fprintf(fp, "errors_written_limit=%d\r\n", ERROR_LIMIT);
    fprintf(fp, "guide_original=%s\r\n", guide_original ? "on" : "off");
    root_idx = hash_find_masks(empty, empty, SIDE_BLACK);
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
    printf("  verify_carpet.exe rapfi_with_depth.txt relabel.csv errors.csv summary.txt [--no-guide]\n");
}

int main(int argc, char **argv)
{
    const char *input_path;
    const char *output_path;
    const char *error_path;
    const char *summary_path;
    int i;
    if (argc < 5) {
        usage();
        return 1;
    }
    input_path = argv[1];
    output_path = argv[2];
    error_path = argv[3];
    summary_path = argv[4];
    for (i = 5; i < argc; i++) {
        if (strcmp(argv[i], "--no-guide") == 0) guide_original = 0;
    }
    err_fp = fopen(error_path, "wb");
    if (!err_fp) die("cannot open error file");
    fprintf(err_fp, "type,key,detail\r\n");
    printf("loading csv.\n");
    load_csv(input_path);
    printf("loaded nodes: %d\n", node_count);
    printf("max ply: %d\n", max_ply_seen);
    printf("recomputing marks.\n");
    recompute_marks();
    printf("writing output.\n");
    write_output(output_path);
    write_summary(summary_path);
    if (err_fp) fclose(err_fp);
    printf("done. errors=%d\n", error_count);
    printf("output: %s\n", output_path);
    printf("errors: %s\n", error_path);
    printf("summary: %s\n", summary_path);
    return 0;
}
