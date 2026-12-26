#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 8192
#define LOGO_TOP_OFFSET 4

typedef struct {
    int use_system;
    char band_bold[3][32];
    char band_text[3][32];
    char pal[16][32];
} Theme;

static Theme g_theme;

static void theme_init_defaults(Theme *t) {
    t->use_system = 0;

    strcpy(t->band_bold[0], "91;206;251");
    strcpy(t->band_bold[1], "244;169;189");
    strcpy(t->band_bold[2], "252;254;251");

    strcpy(t->band_text[0], "65;168;212");
    strcpy(t->band_text[1], "198;132;150");
    strcpy(t->band_text[2], "205;207;204");

    const char *def_pal[16] = {
        "40;42;54",    "255;85;85",   "80;250;123",  "241;250;140",
        "189;147;249", "244;169;189", "91;206;251",  "248;248;242",
        "98;114;164",  "255;110;103", "90;247;142",  "244;249;157",
        "202;169;250", "255;184;208", "139;233;253", "255;255;255"
    };
    for (int i = 0; i < 16; i++) {
        strcpy(t->pal[i], def_pal[i]);
    }
}

static void normalize_color_val(const char *raw, char *dst, size_t sz) {
    if (raw[0] == '#' && strlen(raw) >= 7) {
        unsigned int r = 0, g = 0, b = 0;
        if (sscanf(raw + 1, "%2x%2x%2x", &r, &g, &b) == 3) {
            snprintf(dst, sz, "%u;%u;%u", r, g, b);
            return;
        }
    }
    snprintf(dst, sz, "%s", raw);
}

static void theme_load(Theme *t, const char *path) {
    theme_init_defaults(t);
    if (!path || !path[0]) return;

    FILE *fp = fopen(path, "r");
    if (!fp) return;

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s == '#' || *s == '\n' || *s == '\r' || *s == '\0') continue;

        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *val = eq + 1;

        size_t vlen = strlen(val);
        while (vlen > 0 && (val[vlen - 1] == '\n' || val[vlen - 1] == '\r' || val[vlen - 1] == ' ' || val[vlen - 1] == '\t')) {
            val[--vlen] = '\0';
        }
        while (*val == ' ' || *val == '\t') val++;

        char *k_end = eq - 1;
        while (k_end >= s && (*k_end == ' ' || *k_end == '\t')) {
            *k_end-- = '\0';
        }

        if (strcmp(s, "USE_SYSTEM_COLORS") == 0) {
            if (strcmp(val, "1") == 0 || strcmp(val, "true") == 0 || strcmp(val, "yes") == 0) {
                t->use_system = 1;
            } else {
                t->use_system = 0;
            }
        } else if (strcmp(s, "BAND0_BOLD") == 0) normalize_color_val(val, t->band_bold[0], sizeof(t->band_bold[0]));
        else if (strcmp(s, "BAND1_BOLD") == 0) normalize_color_val(val, t->band_bold[1], sizeof(t->band_bold[1]));
        else if (strcmp(s, "BAND2_BOLD") == 0) normalize_color_val(val, t->band_bold[2], sizeof(t->band_bold[2]));
        else if (strcmp(s, "BAND0_TEXT") == 0) normalize_color_val(val, t->band_text[0], sizeof(t->band_text[0]));
        else if (strcmp(s, "BAND1_TEXT") == 0) normalize_color_val(val, t->band_text[1], sizeof(t->band_text[1]));
        else if (strcmp(s, "BAND2_TEXT") == 0) normalize_color_val(val, t->band_text[2], sizeof(t->band_text[2]));
        else if (strncmp(s, "PAL", 3) == 0) {
            int idx = atoi(s + 3);
            if (idx >= 0 && idx < 16) {
                normalize_color_val(val, t->pal[idx], sizeof(t->pal[idx]));
            }
        }
    }
    fclose(fp);
}

typedef struct {
    char **items;
    int count;
    int cap;
} StrList;

static void list_init(StrList *l) {
    l->cap = 64;
    l->count = 0;
    l->items = malloc(sizeof(char *) * (size_t)l->cap);
}

static void list_push(StrList *l, const char *s) {
    if (l->count >= l->cap) {
        l->cap *= 2;
        l->items = realloc(l->items, sizeof(char *) * (size_t)l->cap);
    }
    l->items[l->count++] = strdup(s);
}

static void list_free(StrList *l) {
    for (int i = 0; i < l->count; i++) free(l->items[i]);
    free(l->items);
}

static void fill_str(char *dst, size_t dst_sz, const char *unit, int count) {
    dst[0] = '\0';
    size_t ulen = strlen(unit);
    size_t pos = 0;
    for (int i = 0; i < count && pos + ulen < dst_sz; i++) {
        memcpy(dst + pos, unit, ulen);
        pos += ulen;
    }
    dst[pos] = '\0';
}

static void strip_all_ansi(const char *src, char *dst, size_t dst_sz) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < dst_sz; ) {
        if (src[i] == '\033' && src[i + 1] == '[') {
            i += 2;
            int num = 0;
            while (src[i] >= '0' && src[i] <= '9') {
                num = num * 10 + (src[i] - '0');
                i++;
            }
            while (src[i] != '\0' && !((src[i] >= 'A' && src[i] <= 'Z') || (src[i] >= 'a' && src[i] <= 'z'))) {
                i++;
            }
            char cmd = src[i];
            if (cmd != '\0') i++;

            if (cmd == 'C') {
                int spaces = (num > 0) ? num : 1;
                for (int s = 0; s < spaces && j + 1 < dst_sz; s++) dst[j++] = ' ';
            } else if (cmd == 'A' || cmd == 'B' || cmd == 'G') {
                break;
            }
        } else if (src[i] == '\r') {
            i++;
        } else {
            dst[j++] = src[i++];
        }
    }
    dst[j] = '\0';
}

static int utf8_visible_len(const char *s) {
    char clean[MAX_LINE];
    strip_all_ansi(s, clean, sizeof(clean));
    int len = 0;
    for (size_t i = 0; clean[i] != '\0'; i++) {
        if (((unsigned char)clean[i] & 0xC0) != 0x80) len++;
    }
    return len;
}

static size_t utf8_byte_offset(const char *s, int max_chars, size_t *last_space) {
    int chars = 0;
    size_t i = 0;
    *last_space = 0;
    while (s[i] != '\0') {
        if (((unsigned char)s[i] & 0xC0) != 0x80) {
            if (chars >= max_chars) break;
            if (s[i] == ' ') *last_space = i;
            chars++;
        }
        i++;
    }
    return i;
}

static int flag_band(int row, int total_rows) {
    if (total_rows <= 0) return 2;
    int band = (row * 5) / total_rows;
    if (band < 0) band = 0;
    if (band > 4) band = 4;
    return band;
}

static void flag_border_color(int row, int total_rows, char *buf, size_t sz) {
    int b = flag_band(row, total_rows);
    int idx = (b == 0 || b == 4) ? 0 : ((b == 1 || b == 3) ? 1 : 2);
    if (g_theme.use_system || strcmp(g_theme.band_bold[idx], "system") == 0) {
        int code = (idx == 0) ? 96 : ((idx == 1) ? 95 : 97);
        snprintf(buf, sz, "\033[1;%dm", code);
    } else {
        snprintf(buf, sz, "\033[1;38;2;%sm", g_theme.band_bold[idx]);
    }
}

static void flag_text_color(int row, int total_rows, char *buf, size_t sz) {
    int b = flag_band(row, total_rows);
    int idx = (b == 0 || b == 4) ? 0 : ((b == 1 || b == 3) ? 1 : 2);
    if (g_theme.use_system || strcmp(g_theme.band_text[idx], "system") == 0) {
        int code = (idx == 0) ? 36 : ((idx == 1) ? 35 : 37);
        snprintf(buf, sz, "\033[0;%dm", code);
    } else {
        snprintf(buf, sz, "\033[0;38;2;%sm", g_theme.band_text[idx]);
    }
}

typedef enum {
    ROW_TOP,
    ROW_BODY,
    ROW_BOTTOM,
    ROW_COLORS,
    ROW_BLANK
} RowKind;

typedef struct {
    RowKind kind;
    char text[MAX_LINE];
    int color_bright;
} PlanRow;

typedef struct {
    PlanRow *items;
    int count;
    int cap;
} PlanList;

static void plan_init(PlanList *p) {
    p->cap = 64;
    p->count = 0;
    p->items = malloc(sizeof(PlanRow) * (size_t)p->cap);
}

static void plan_push(PlanList *p, RowKind kind, const char *text, int bright) {
    if (p->count >= p->cap) {
        p->cap *= 2;
        p->items = realloc(p->items, sizeof(PlanRow) * (size_t)p->cap);
    }
    p->items[p->count].kind = kind;
    p->items[p->count].color_bright = bright;
    snprintf(p->items[p->count].text, MAX_LINE, "%s", text ? text : "");
    p->count++;
}

static void plan_free(PlanList *p) {
    free(p->items);
}

static void parse_column_plan(const char *path, int col_w, PlanList *plan) {
    FILE *fp = fopen(path, "r");
    if (!fp) return;

    char raw[MAX_LINE];
    char clean[MAX_LINE];
    int in_box = 0;
    int inner_w = col_w - 4;

    while (fgets(raw, sizeof(raw), fp)) {
        strip_all_ansi(raw, clean, sizeof(clean));

        for (char *p = clean; *p; p++) {
            if (*p == '\t') *p = ' ';
        }
        char *s = clean;
        while (*s == ' ') s++;
        if (s[0] == ':' && s[1] == ' ') {
            s += 2;
            while (*s == ' ') s++;
        }

        size_t slen = strlen(s);
        while (slen > 0 && (s[slen - 1] == ' ' || s[slen - 1] == '\n')) {
            s[--slen] = '\0';
        }

        if (strncmp(s, "@@BOX:", 6) == 0 && slen >= 8 && strcmp(s + slen - 2, "@@") == 0) {
            s[slen - 2] = '\0';
            char *payload = s + 6;
            char *colon = strchr(payload, ':');
            if (!colon) continue;
            *colon = '\0';

            char *title = colon + 1;
            in_box = 1;

            int max_t = col_w - 6;
            char title_buf[1024];
            if (utf8_visible_len(title) > max_t) {
                size_t dummy = 0;
                size_t bytes = utf8_byte_offset(title, max_t - 1, &dummy);
                if (bytes >= sizeof(title_buf) - 4) bytes = sizeof(title_buf) - 4;
                memcpy(title_buf, title, bytes);
                strcpy(title_buf + bytes, "…");
            } else {
                snprintf(title_buf, sizeof(title_buf), "%s", title);
            }

            plan_push(plan, ROW_TOP, title_buf, 0);
            continue;
        }

        if (strcmp(s, "@@END@@") == 0) {
            plan_push(plan, ROW_BOTTOM, "", 0);
            in_box = 0;
            continue;
        }

        if (strcmp(s, "@@COLORS@@") == 0) {
            plan_push(plan, ROW_BLANK, "", 0);
            plan_push(plan, ROW_COLORS, "", 0);
            plan_push(plan, ROW_COLORS, "", 1);
            continue;
        }

        if (in_box) {
            if (s[0] == '\0') continue;
            const char *cur = s;
            while (utf8_visible_len(cur) > inner_w) {
                size_t last_sp = 0;
                size_t cut = utf8_byte_offset(cur, inner_w, &last_sp);
                char part[1024];
                if (last_sp > 8 && last_sp < sizeof(part)) {
                    memcpy(part, cur, last_sp);
                    part[last_sp] = '\0';
                    cur += last_sp + 1;
                } else {
                    if (cut == 0) break;
                    if (cut >= sizeof(part)) cut = sizeof(part) - 1;
                    memcpy(part, cur, cut);
                    part[cut] = '\0';
                    cur += cut;
                }
                plan_push(plan, ROW_BODY, part, 0);
            }
            plan_push(plan, ROW_BODY, cur, 0);
        }
    }
    fclose(fp);
}

static void render_plan_to_strings(const PlanList *plan, int start_col, int col_w, int total_rows, StrList *out) {
    int right_border_col = start_col + col_w - 1;

    for (int i = 0; i < plan->count; i++) {
        const PlanRow *pr = &plan->items[i];
        char c_box[64], c_text[64];
        flag_border_color(i, total_rows, c_box, sizeof(c_box));
        flag_text_color(i, total_rows, c_text, sizeof(c_text));

        char line[MAX_LINE * 2];

        if (pr->kind == ROW_BLANK) {
            list_push(out, "");
        } else if (pr->kind == ROW_TOP) {
            int dashes_cnt = col_w - 4 - utf8_visible_len(pr->text);
            if (dashes_cnt < 1) dashes_cnt = 1;
            char dashes[1024];
            fill_str(dashes, sizeof(dashes), "─", dashes_cnt);
            snprintf(line, sizeof(line), "\033[%dG%s╭─ %s %s\033[%dG╮\033[0m",
                     start_col, c_box, pr->text, dashes, right_border_col);
            list_push(out, line);
        } else if (pr->kind == ROW_BOTTOM) {
            char dashes[1024];
            fill_str(dashes, sizeof(dashes), "─", col_w - 2);
            snprintf(line, sizeof(line), "\033[%dG%s╰%s\033[%dG╯\033[0m",
                     start_col, c_box, dashes, right_border_col);
            list_push(out, line);
        } else if (pr->kind == ROW_COLORS) {
            char r[512] = "";
            int base = pr->color_bright ? 8 : 0;
            for (int c = 0; c < 8; c++) {
                char seg[48];
                int idx = base + c;
                if (g_theme.use_system || strcmp(g_theme.pal[idx], "system") == 0) {
                    if (pr->color_bright)
                        snprintf(seg, sizeof(seg), "\033[10%dm   \033[0m", c);
                    else
                        snprintf(seg, sizeof(seg), "\033[4%dm   \033[0m", c);
                } else {
                    snprintf(seg, sizeof(seg), "\033[48;2;%sm   \033[0m", g_theme.pal[idx]);
                }
                strcat(r, seg);
            }
            snprintf(line, sizeof(line), "\033[%dG%s", start_col + 2, r);
            list_push(out, line);
        } else {
            snprintf(line, sizeof(line), "\033[%dG%s│\033[0m %s%s\033[0m\033[%dG%s│\033[0m",
                     start_col, c_box, c_text, pr->text, right_border_col, c_box);
            list_push(out, line);
        }
    }
}

int main(int argc, char **argv) {
    if (argc < 5) return 1;

    const char *logo_path  = argv[1];
    const char *left_path  = argv[2];
    const char *right_path = argv[3];
    int term_cols = atoi(argv[4]);
    int gap = (argc >= 6) ? atoi(argv[5]) : 2;
    const char *theme_path = (argc >= 7) ? argv[6] : NULL;

    theme_load(&g_theme, theme_path);

    StrList logo;
    list_init(&logo);

    for (int k = 0; k < LOGO_TOP_OFFSET; k++) {
        list_push(&logo, "");
    }

    FILE *flogo = fopen(logo_path, "r");
    if (flogo) {
        char buf[MAX_LINE];
        char cleaned[MAX_LINE];
        while (fgets(buf, sizeof(buf), flogo)) {
            strip_all_ansi(buf, cleaned, sizeof(cleaned));
            size_t len = strlen(cleaned);
            while (len > 0 && (cleaned[len - 1] == '\n' || cleaned[len - 1] == '\r' || cleaned[len - 1] == ' ')) {
                cleaned[--len] = '\0';
            }
            list_push(&logo, cleaned);
        }
        fclose(flogo);
    }

    while (logo.count > LOGO_TOP_OFFSET && utf8_visible_len(logo.items[logo.count - 1]) == 0) {
        free(logo.items[--logo.count]);
    }

    int logo_w = 0;
    for (int i = 0; i < logo.count; i++) {
        int w = utf8_visible_len(logo.items[i]);
        if (w > logo_w) logo_w = w;
    }

    int avail_w = term_cols - logo_w - (gap * 2);
    int col_w = avail_w / 2;
    if (col_w < 24) col_w = 24;
    if (col_w > 54) col_w = 54;

    int left_start  = logo_w + gap + 1;
    int right_start = left_start + col_w + gap;

    PlanList left_plan, right_plan;
    plan_init(&left_plan);
    plan_init(&right_plan);

    parse_column_plan(left_path, col_w, &left_plan);
    parse_column_plan(right_path, col_w, &right_plan);

    int total_rows = logo.count;
    if (left_plan.count > total_rows) total_rows = left_plan.count;
    if (right_plan.count > total_rows) total_rows = right_plan.count;

    StrList left_col, right_col;
    list_init(&left_col);
    list_init(&right_col);

    render_plan_to_strings(&left_plan, left_start, col_w, total_rows, &left_col);
    render_plan_to_strings(&right_plan, right_start, col_w, total_rows, &right_col);

    int logo_art_rows = logo.count - LOGO_TOP_OFFSET;

    for (int i = 0; i < total_rows; i++) {
        const char *lg = (i < logo.count)      ? logo.items[i]      : "";
        const char *lc = (i < left_col.count)  ? left_col.items[i]  : "";
        const char *rc = (i < right_col.count) ? right_col.items[i] : "";

        if (lg[0] != '\0') {
            char c_logo[64];
            flag_border_color(i - LOGO_TOP_OFFSET, logo_art_rows, c_logo, sizeof(c_logo));
            printf("%s%s\033[0m%s%s\n", c_logo, lg, lc, rc);
        } else {
            printf("\033[0m%s%s\n", lc, rc);
        }
    }

    list_free(&logo);
    plan_free(&left_plan);
    plan_free(&right_plan);
    list_free(&left_col);
    list_free(&right_col);
    return 0;
}
