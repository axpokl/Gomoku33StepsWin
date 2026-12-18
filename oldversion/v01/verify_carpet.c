#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <limits.h>

#define BOARD_SIZE 15
#define BOARD_CELLS 225
#define MAX_PLY 225
#define LINE_BUF_SIZE 16384
#define KEY_BUF_SIZE 2048
#define ERROR_LIMIT 100000

#define SIDE_BLACK 0
#define SIDE_WHITE 1

#define TERM_NONE 0
#define TERM_BLACK 1
#define TERM_WHITE 2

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
    char *key;
    int key_len;
    int hash_next;
    int next_ply;
    int first_child;
    int child_next;
    int parent;
    int chosen_child;

    int orig_value;
    int orig_depth;
    int calc_depth;

    unsigned short ply;
    unsigned short child_count;
    unsigned short legal_count;
    unsigned short missing_count;

    unsigned char side;
    unsigned char terminal;
    unsigned char bound;
    unsigned char label;
    unsigned char calc;
    unsigned char valid;
    unsigned char duplicate;
    unsigned char reserved;
} Node;

static Node *nodes = NULL;
static int node_count = 0;
static int node_cap = 0;

static int *hash_table = NULL;
static int hash_size = 0;
static int first_by_ply[MAX_PLY + 1];
static int max_ply_seen = 0;

static int error_count = 0;
static int error_written = 0;
static FILE *err_fp = NULL;
static int guide_original = 1;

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

static char *xstrdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *)xmalloc(n);
    memcpy(p, s, n);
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

static void log_error(const char *tag, const char *key, const char *detail)
{
    error_count++;
    if (err_fp && error_written < ERROR_LIMIT) {
        fprintf(err_fp, "%s,%s,%s\r\n", tag ? tag : "", key ? key : "", detail ? detail : "");
        error_written++;
    }
}

static uint64_t fnv1a64(const char *s)
{
    uint64_t h = 1469598103934665603ULL;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 1099511628211ULL;
    }
    return h;
}

static int next_power_two(int x)
{
    int p = 1;
    while (p < x) p <<= 1;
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
        if (line[i] == '"') {
            in_quote = !in_quote;
        } else if (line[i] == ',' && !in_quote && n < 6) {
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

static int coord_to_pos(const char *s, int *pos)
{
    int x, y;
    char *endp;

    if (!s || !isalpha((unsigned char)s[0])) return 0;
    x = tolower((unsigned char)s[0]) - 'a';
    if (x < 0 || x >= BOARD_SIZE) return 0;
    y = (int)strtol(s + 1, &endp, 10);
    if (*endp != '\0') return 0;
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

static int split_key_parts(const char *key, char parts[][16], int max_parts)
{
    int count = 0;
    int j = 0;
    const char *p = key;

    if (max_parts <= 0) return 0;
    parts[0][0] = '\0';

    while (*p) {
        if (*p == '-') {
            parts[count][j] = '\0';
            count++;
            if (count >= max_parts) return 0;
            j = 0;
            parts[count][0] = '\0';
        } else {
            if (j >= 15) return 0;
            parts[count][j++] = *p;
        }
        p++;
    }
    parts[count][j] = '\0';
    count++;
    return count;
}

static int has_five_from(unsigned char board[BOARD_CELLS], int pos, int stone)
{
    static const int dx[4] = {1, 0, 1, 1};
    static const int dy[4] = {0, 1, 1, -1};
    int x = pos % BOARD_SIZE;
    int y = pos / BOARD_SIZE;
    int d;

    for (d = 0; d < 4; d++) {
        int cnt = 1;
        int step;
        for (step = 1; step < 5; step++) {
            int nx = x + dx[d] * step;
            int ny = y + dy[d] * step;
            if (nx < 0 || nx >= BOARD_SIZE || ny < 0 || ny >= BOARD_SIZE) break;
            if (board[ny * BOARD_SIZE + nx] != stone) break;
            cnt++;
        }
        for (step = 1; step < 5; step++) {
            int nx = x - dx[d] * step;
            int ny = y - dy[d] * step;
            if (nx < 0 || nx >= BOARD_SIZE || ny < 0 || ny >= BOARD_SIZE) break;
            if (board[ny * BOARD_SIZE + nx] != stone) break;
            cnt++;
        }
        if (cnt >= 5) return 1;
    }
    return 0;
}

static int build_key_from_poslist(const int *pos, int ply, int side, char *out, int out_size)
{
    int i;
    int used;
    char c[8];

    if (ply == 0) {
        snprintf(out, out_size, "f-15-15---%c", side == SIDE_BLACK ? 'b' : 'w');
        return 1;
    }

    used = snprintf(out, out_size, "f-15-15-");
    if (used < 0 || used >= out_size) return 0;

    for (i = 0; i < ply; i++) {
        pos_to_coord(pos[i], c);
        used += snprintf(out + used, out_size - used, "%s", c);
        if (used < 0 || used >= out_size) return 0;
        if (i + 1 < ply) {
            used += snprintf(out + used, out_size - used, "-");
            if (used < 0 || used >= out_size) return 0;
        }
    }

    if (ply == 1) {
        used += snprintf(out + used, out_size - used, "--%c", side == SIDE_BLACK ? 'b' : 'w');
    } else {
        used += snprintf(out + used, out_size - used, "-%c", side == SIDE_BLACK ? 'b' : 'w');
    }

    return used >= 0 && used < out_size;
}

static int parse_key_info(const char *key, int *poslist, int *ply_out, int *side_out, int *terminal_out, int *legal_out)
{
    char parts[MAX_PLY + 8][16];
    int part_count;
    int i;
    int ply = 0;
    int side;
    unsigned char board[BOARD_CELLS];
    int terminal = TERM_NONE;

    memset(board, 0, sizeof(board));

    part_count = split_key_parts(key, parts, MAX_PLY + 8);
    if (part_count < 6) return 0;
    if (strcmp(parts[0], "f") != 0) return 0;
    if (strcmp(parts[1], "15") != 0 || strcmp(parts[2], "15") != 0) return 0;

    if (strcmp(parts[part_count - 1], "b") == 0) side = SIDE_BLACK;
    else if (strcmp(parts[part_count - 1], "w") == 0) side = SIDE_WHITE;
    else return 0;

    for (i = 3; i < part_count - 1; i++) {
        int pos;
        int stone;
        if (parts[i][0] == '\0') continue;
        if (ply >= MAX_PLY) return 0;
        if (!coord_to_pos(parts[i], &pos)) return 0;
        if (board[pos] != 0) return 0;
        stone = (ply % 2 == 0) ? 1 : 2;
        board[pos] = (unsigned char)stone;
        poslist[ply++] = pos;
        if (has_five_from(board, pos, stone)) {
            terminal = (stone == 1) ? TERM_BLACK : TERM_WHITE;
        }
    }

    if (((ply % 2 == 0) ? SIDE_BLACK : SIDE_WHITE) != side) return 0;

    if (ply_out) *ply_out = ply;
    if (side_out) *side_out = side;
    if (terminal_out) *terminal_out = terminal;
    if (legal_out) *legal_out = terminal == TERM_NONE ? (BOARD_CELLS - ply) : 0;
    return 1;
}

static void init_hash(int expected)
{
    int i;
    hash_size = next_power_two(expected * 2 + 1);
    hash_table = (int *)xmalloc((size_t)hash_size * sizeof(int));
    for (i = 0; i < hash_size; i++) hash_table[i] = -1;
}

static int hash_find(const char *key)
{
    uint64_t h = fnv1a64(key);
    int bucket = (int)(h & (uint64_t)(hash_size - 1));
    int idx = hash_table[bucket];
    while (idx >= 0) {
        if (strcmp(nodes[idx].key, key) == 0) return idx;
        idx = nodes[idx].hash_next;
    }
    return -1;
}

static void hash_insert(int idx)
{
    uint64_t h = fnv1a64(nodes[idx].key);
    int bucket = (int)(h & (uint64_t)(hash_size - 1));
    nodes[idx].hash_next = hash_table[bucket];
    hash_table[bucket] = idx;
}

static int count_lines_fast(const char *path)
{
    FILE *fp;
    char buf[1 << 20];
    size_t n, i;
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
    int line_no = 0;
    int expected;

    expected = count_lines_fast(path);
    init_hash(expected);

    fp = fopen(path, "rb");
    if (!fp) die("cannot open input file");

    if (!fgets(line, sizeof(line), fp)) die("empty input file");
    line_no++;

    while (fgets(line, sizeof(line), fp)) {
        char *field[7];
        int poslist[MAX_PLY];
        int ply, side, terminal, legal_count;
        int idx;

        line_no++;
        trim_crlf(line);
        if (!line[0]) continue;

        if (!split_csv_7(line, field)) {
            log_error("bad_csv", "", "cannot split csv line");
            continue;
        }

        if (!parse_key_info(field[1], poslist, &ply, &side, &terminal, &legal_count)) {
            log_error("bad_key", field[1], "invalid key or illegal moves");
            continue;
        }

        ensure_node_cap();
        idx = node_count++;
        memset(&nodes[idx], 0, sizeof(Node));
        nodes[idx].key = xstrdup(field[1]);
        nodes[idx].key_len = (int)strlen(field[1]);
        nodes[idx].hash_next = -1;
        nodes[idx].next_ply = -1;
        nodes[idx].first_child = -1;
        nodes[idx].child_next = -1;
        nodes[idx].parent = -1;
        nodes[idx].chosen_child = -1;
        nodes[idx].orig_value = atoi(field[3]);
        nodes[idx].orig_depth = atoi(field[4]);
        nodes[idx].calc_depth = -1;
        nodes[idx].ply = (unsigned short)ply;
        nodes[idx].child_count = 0;
        nodes[idx].legal_count = (unsigned short)legal_count;
        nodes[idx].missing_count = 0;
        nodes[idx].side = (unsigned char)side;
        nodes[idx].terminal = (unsigned char)terminal;
        nodes[idx].bound = (unsigned char)parse_bound(field[5]);
        nodes[idx].label = (unsigned char)parse_label(field[2]);
        nodes[idx].calc = CALC_UNKNOWN;
        nodes[idx].valid = 1;
        nodes[idx].duplicate = 0;

        if (hash_find(nodes[idx].key) >= 0) {
            nodes[idx].duplicate = 1;
            log_error("duplicate_key", nodes[idx].key, "duplicate key ignored in hash");
        } else {
            hash_insert(idx);
        }

        nodes[idx].next_ply = first_by_ply[ply];
        first_by_ply[ply] = idx;
        if (ply > max_ply_seen) max_ply_seen = ply;
    }

    fclose(fp);
}

static void build_children(void)
{
    int i;
    char parent_key[KEY_BUF_SIZE];

    for (i = 0; i < node_count; i++) {
        int poslist[MAX_PLY];
        int ply, side, terminal, legal_count;
        int parent_side;
        int parent_idx;

        if (nodes[i].duplicate) continue;
        if (!parse_key_info(nodes[i].key, poslist, &ply, &side, &terminal, &legal_count)) continue;
        if (ply == 0) continue;

        parent_side = ((ply - 1) % 2 == 0) ? SIDE_BLACK : SIDE_WHITE;
        if (!build_key_from_poslist(poslist, ply - 1, parent_side, parent_key, sizeof(parent_key))) {
            log_error("parent_key_overflow", nodes[i].key, "cannot build parent key");
            continue;
        }

        parent_idx = hash_find(parent_key);
        if (parent_idx < 0) {
            log_error("missing_parent", nodes[i].key, parent_key);
            continue;
        }

        nodes[i].parent = parent_idx;
        nodes[i].child_next = nodes[parent_idx].first_child;
        nodes[parent_idx].first_child = i;
        if (nodes[parent_idx].child_count < USHRT_MAX) nodes[parent_idx].child_count++;
    }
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
            int ch;

            if (n->duplicate || !n->valid) {
                n->calc = CALC_FAIL;
                n->calc_depth = -1;
                continue;
            }

            if (n->terminal == TERM_BLACK) {
                n->calc = CALC_BWIN;
                n->calc_depth = 0;
                continue;
            }
            if (n->terminal == TERM_WHITE) {
                n->calc = CALC_FAIL;
                n->calc_depth = -1;
                continue;
            }

            if (n->side == SIDE_BLACK) {
                int best = INT_MAX;
                int best_child = -1;
                int best_orig_score = INT_MAX;

                for (ch = n->first_child; ch >= 0; ch = nodes[ch].child_next) {
                    int d;
                    int orig_score;
                    if (nodes[ch].calc != CALC_BWIN) continue;
                    if (nodes[ch].calc_depth < 0) continue;
                    d = nodes[ch].calc_depth + 1;
                    orig_score = child_score_by_original(idx, ch);

                    if (best_child < 0 || d < best || (d == best && orig_score < best_orig_score)) {
                        best = d;
                        best_child = ch;
                        best_orig_score = orig_score;
                    }
                }

                if (guide_original && n->orig_depth > 0 && best_child >= 0 && best > n->orig_depth) {
                    int guided_child = -1;
                    int guided_orig = INT_MAX;
                    int guided_depth = INT_MAX;

                    for (ch = n->first_child; ch >= 0; ch = nodes[ch].child_next) {
                        int od;
                        int d;
                        if (nodes[ch].calc != CALC_BWIN) continue;
                        if (nodes[ch].calc_depth < 0) continue;
                        od = nodes[ch].orig_depth;
                        d = nodes[ch].calc_depth + 1;
                        if (od > 0 && od < guided_orig) {
                            guided_orig = od;
                            guided_depth = d;
                            guided_child = ch;
                        }
                    }
                    if (guided_child >= 0) {
                        best_child = guided_child;
                        best = guided_depth;
                    }
                }

                if (best_child >= 0) {
                    n->calc = CALC_BWIN;
                    n->calc_depth = best;
                    n->chosen_child = best_child;
                } else {
                    n->calc = CALC_FAIL;
                    n->calc_depth = -1;
                }
            } else {
                int ok = 1;
                int worst = -1;

                if (n->child_count < n->legal_count) {
                    ok = 0;
                    n->missing_count = (unsigned short)(n->legal_count - n->child_count);
                }

                if (n->child_count > n->legal_count) {
                    ok = 0;
                    log_error("too_many_children", n->key, "child_count exceeds legal_count");
                }

                for (ch = n->first_child; ch >= 0; ch = nodes[ch].child_next) {
                    if (nodes[ch].calc != CALC_BWIN || nodes[ch].calc_depth < 0) {
                        ok = 0;
                    } else if (nodes[ch].calc_depth > worst) {
                        worst = nodes[ch].calc_depth;
                    }
                }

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

static void write_output(const char *out_path)
{
    FILE *fp;
    int i;

    fp = fopen(out_path, "wb");
    if (!fp) die("cannot open output file");

    fprintf(fp, "key,side,ply,orig_label,orig_value,orig_depth,orig_bound,calc_label,calc_depth,chosen_move,child_count,legal_count,missing_count,note\r\n");

    for (i = 0; i < node_count; i++) {
        Node *n = &nodes[i];
        char chosen_move[16] = "";
        const char *note = "";

        if (n->chosen_child >= 0) {
            int poslist[MAX_PLY];
            int ply, side, terminal, legal_count;
            if (parse_key_info(nodes[n->chosen_child].key, poslist, &ply, &side, &terminal, &legal_count) && ply > 0) {
                pos_to_coord(poslist[ply - 1], chosen_move);
            }
        }

        if (n->duplicate) note = "duplicate";
        else if (n->missing_count > 0) note = "missing_white_defense";
        else if (n->orig_depth > 0 && n->calc_depth > n->orig_depth) note = "calc_depth_gt_orig";
        else if (n->terminal == TERM_BLACK) note = "black_five";
        else if (n->terminal == TERM_WHITE) note = "white_five";

        fprintf(fp, "%s,%c,%u,%s,%d,%d,%s,%s,%d,%s,%u,%u,%u,%s\r\n",
            n->key,
            n->side == SIDE_BLACK ? 'b' : 'w',
            (unsigned)n->ply,
            label_name(n->label),
            n->orig_value,
            n->orig_depth,
            bound_name(n->bound),
            calc_name(n->calc),
            n->calc_depth,
            chosen_move,
            (unsigned)n->child_count,
            (unsigned)n->legal_count,
            (unsigned)n->missing_count,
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
    int missing_nodes = 0;
    int depth_gt_orig = 0;
    int root_idx;

    for (i = 0; i < node_count; i++) {
        if (nodes[i].calc == CALC_BWIN) calc_bwin++;
        else calc_fail++;
        if (nodes[i].bound == BOUND_EXACT) exact_count++;
        if (nodes[i].terminal == TERM_BLACK) terminal_black++;
        if (nodes[i].terminal == TERM_WHITE) terminal_white++;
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
    fprintf(fp, "white_nodes_with_missing_defense=%d\r\n", missing_nodes);
    fprintf(fp, "calc_depth_gt_orig=%d\r\n", depth_gt_orig);
    fprintf(fp, "errors=%d\r\n", error_count);
    fprintf(fp, "errors_written_limit=%d\r\n", ERROR_LIMIT);
    fprintf(fp, "guide_original=%s\r\n", guide_original ? "on" : "off");

    root_idx = hash_find("f-15-15---b");
    if (root_idx >= 0) {
        fprintf(fp, "root_key=f-15-15---b\r\n");
        fprintf(fp, "root_calc=%s\r\n", calc_name(nodes[root_idx].calc));
        fprintf(fp, "root_depth=%d\r\n", nodes[root_idx].calc_depth);
        if (nodes[root_idx].chosen_child >= 0) {
            int poslist[MAX_PLY];
            int ply, side, terminal, legal_count;
            char mv[16] = "";
            if (parse_key_info(nodes[nodes[root_idx].chosen_child].key, poslist, &ply, &side, &terminal, &legal_count) && ply > 0) {
                pos_to_coord(poslist[ply - 1], mv);
            }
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

    for (i = 0; i <= MAX_PLY; i++) first_by_ply[i] = -1;

    err_fp = fopen(error_path, "wb");
    if (!err_fp) die("cannot open error file");
    fprintf(err_fp, "type,key,detail\r\n");

    printf("loading csv...\n");
    load_csv(input_path);
    printf("loaded nodes: %d\n", node_count);

    printf("building children...\n");
    build_children();

    printf("recomputing marks...\n");
    recompute_marks();

    printf("writing output...\n");
    write_output(output_path);
    write_summary(summary_path);

    if (err_fp) fclose(err_fp);

    printf("done. errors=%d\n", error_count);
    printf("output: %s\n", output_path);
    printf("errors: %s\n", error_path);
    printf("summary: %s\n", summary_path);
    return 0;
}
