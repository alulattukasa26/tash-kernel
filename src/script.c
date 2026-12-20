#include "../include/script.h"
#include "../include/kcommands.h"
#include "../include/vga.h"

#define MAX_VARS 15
#define MAX_VAR_NAME 15
#define MAX_SCRIPT_LINES 128
#define MAX_LINE_LEN 128
#define MAX_LOOP_DEPTH 8

typedef struct {
    char name[MAX_VAR_NAME];
    int32_t val;
    uint8_t used;
} script_var_t;

static script_var_t vars[MAX_VARS];

static int sc_streq(const char* s1, const char* s2) {
    int i = 0;
    while (s1[i] && s2[i]) {
        if (s1[i] != s2[i]) return 0;
        i++;
    }
    return s1[i] == s2[i];
}

static int sc_strncmp(const char* s1, const char* s2, int n) {
    for (int i = 0; i < n; i++) {
        if (s1[i] != s2[i]) return (unsigned char)s1[i] - (unsigned char)s2[i];
        if (s1[i] == '\0') return 0;
    }
    return 0;
}

static void sc_strcpy(char* dst, const char* src, int max_len) {
    int i = 0;
    while (src[i] != '\0' && i < max_len - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void sc_print_i32(int32_t n, uint8_t fg, uint8_t bg) {
    if (n < 0) {
        kputchar('-', fg, bg);
        n = -n;
    }
    if (n == 0) {
        kputchar('0', fg, bg);
        return;
    }
    char buf[12];
    int i = 0;
    uint32_t u = (uint32_t)n;
    while (u > 0) {
        buf[i++] = '0' + (u % 10);
        u /= 10;
    }
    while (i > 0) {
        kputchar(buf[--i], fg, bg);
    }
}

static int int_to_str(int32_t n, char* out) {
    int pos = 0;
    if (n < 0) {
        out[pos++] = '-';
        n = -n;
    }
    if (n == 0) {
        out[pos++] = '0';
        out[pos] = '\0';
        return pos;
    }
    char buf[12];
    int i = 0;
    uint32_t u = (uint32_t)n;
    while (u > 0) {
        buf[i++] = '0' + (u % 10);
        u /= 10;
    }
    while (i > 0) {
        out[pos++] = buf[--i];
    }
    out[pos] = '\0';
    return pos;
}

void script_set_var(const char* name, int32_t value) {
    if (!name || name[0] == '\0') return;
    for (int i = 0; i < MAX_VARS; i++) {
        if (vars[i].used && sc_streq(vars[i].name, name)) {
            vars[i].val = value;
            return;
        }
    }
    for (int i = 0; i < MAX_VARS; i++) {
        if (!vars[i].used) {
            sc_strcpy(vars[i].name, name, MAX_VAR_NAME);
            vars[i].val = value;
            vars[i].used = 1;
            return;
        }
    }
}

int script_get_var(const char* name, int32_t* out_val) {
    for (int i = 0; i < MAX_VARS; i++) {
        if (vars[i].used && sc_streq(vars[i].name, name)) {
            *out_val = vars[i].val;
            return 1;
        }
    }
    return 0;
}

void script_list_vars(void) {
    int count = 0;
    kprint("Script Variables:\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    for (int i = 0; i < MAX_VARS; i++) {
        if (vars[i].used) {
            kprint("  $", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kprint(vars[i].name, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
            kprint(" = ", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            sc_print_i32(vars[i].val, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            kputchar('\n', VGA_COLOR_WHITE, VGA_COLOR_BLACK);
            count++;
        }
    }
    if (count == 0) {
        kprint("  (none)\n", VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
}

static int is_alnum(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||c == '_';
}

void script_expand_vars(const char* src, char* dst, int max_len) {
    int si = 0, di = 0;
    while (src[si] != '\0' && di < max_len - 1) {
        if (src[si] == '$' && is_alnum(src[si + 1])) {
            si++;
            char vname[MAX_VAR_NAME];
            int vi = 0;
            while (is_alnum(src[si]) && vi < MAX_VAR_NAME - 1) {
                vname[vi++] = src[si++];
            }
            vname[vi] = '\0';

            int32_t val = 0;
            if (script_get_var(vname, &val)) {
                char num_str[16];
                int nlen = int_to_str(val, num_str);
                for (int k = 0; k < nlen && di < max_len - 1; k++) {
                    dst[di++] = num_str[k];
                }
            } else {
                dst[di++] = '0';
            }
        } else {
            dst[di++] = src[si++];
        }
    }
    dst[di] = '\0';
}

static int32_t parse_num_token(const char** p, int* ok) {
    const char* s = *p;
    while (*s == ' ') s++;

    int sign = 1;
    if (*s == '-') {
        sign = -1;
        s++;
    } else if (*s == '+') {
        s++;
    }

    int32_t res = 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
        if (!((*s >= '0' && *s <= '9') || (*s >= 'a' && *s <= 'f') || (*s >= 'A' && *s <= 'F'))) {
            *ok = 0;
            return 0;
        }
        while (*s) {
            if (*s >= '0' && *s <= '9') res = (res << 4) | (*s - '0');
            else if (*s >= 'a' && *s <= 'f') res = (res << 4) | (*s - 'a' + 10);
            else if (*s >= 'A' && *s <= 'F') res = (res << 4) | (*s - 'A' + 10);
            else break;
            s++;
        }
    } else {
        if (!(*s >= '0' && *s <= '9')) {
            *ok = 0;
            return 0;
        }
        while (*s >= '0' && *s <= '9') {
            res = res * 10 + (*s - '0');
            s++;
        }
    }

    *p = s;
    return res * sign;
}

int32_t script_eval_expr(const char* expr, int* ok) {
    char expanded[MAX_LINE_LEN];
    script_expand_vars(expr, expanded, MAX_LINE_LEN);

    *ok = 1;
    const char* p = expanded;
    int32_t a = parse_num_token(&p, ok);
    if (!(*ok)) return 0;

    while (*p == ' ') p++;
    if (*p == '\0') return a;

    char op = *p++;
    int32_t b = parse_num_token(&p, ok);
    if (!(*ok)) return 0;

    if (op == '+') return a + b;
    if (op == '-') return a - b;
    if (op == '*') return a * b;
    if (op == '/') {
        if (b == 0) { *ok = 0; return 0; }
        return a / b;
    }
    if (op == '%') {
        if (b == 0) { *ok = 0; return 0; }
        return a % b;
    }

    *ok = 0;
    return 0;
}

static int eval_condition(const char* cond_str) {
    char expanded[MAX_LINE_LEN];
    script_expand_vars(cond_str, expanded, MAX_LINE_LEN);

    int ok = 1;
    const char* p = expanded;
    int32_t a = parse_num_token(&p, &ok);
    if (!ok) return 0;

    while (*p == ' ') p++;

    int op = 0; // 1:==, 2:!=, 3:<, 4:>, 5:<=, 6:>=
    if (p[0] == '=' && p[1] == '=') { op = 1; p += 2; }
    else if (p[0] == '!' && p[1] == '=') { op = 2; p += 2; }
    else if (p[0] == '<' && p[1] == '=') { op = 5; p += 2; }
    else if (p[0] == '>' && p[1] == '=') { op = 6; p += 2; }
    else if (p[0] == '<') { op = 3; p += 1; }
    else if (p[0] == '>') { op = 4; p += 1; }
    else return (a != 0);

    int32_t b = parse_num_token(&p, &ok);
    if (!ok) return 0;

    if (op == 1) return a == b;
    if (op == 2) return a != b;
    if (op == 3) return a < b;
    if (op == 4) return a > b;
    if (op == 5) return a <= b;
    if (op == 6) return a >= b;
    return 0;
}

void script_run(const char* code) {
    static char lines[MAX_SCRIPT_LINES][MAX_LINE_LEN];
    int line_count = 0;
    int col = 0;

    for (int i = 0; ; i++) {
        char c = code[i];
        if (c == '\n' || c == ';' || c == '\0') {
            lines[line_count][col] = '\0';
            if (col > 0 && line_count < MAX_SCRIPT_LINES - 1) {
                line_count++;
            }
            col = 0;
            if (c == '\0') break;
        } else if (c != '\r' && col < MAX_LINE_LEN - 1) {
            lines[line_count][col++] = c;
        }
    }

    int loop_start[MAX_LOOP_DEPTH];
    int loop_rem[MAX_LOOP_DEPTH];
    int loop_sp = 0;

    for (int pc = 0; pc < line_count; pc++) {
        char* raw = lines[pc];
        while (*raw == ' ' || *raw == '\t') raw++;

        if (*raw == '\0' || *raw == '#') continue;

        if (sc_strncmp(raw, "!if ", 4) == 0) {
            if (!eval_condition(raw + 4)) {
                int depth = 1;
                while (pc + 1 < line_count && depth > 0) {
                    pc++;
                    char* s = lines[pc];
                    while (*s == ' ' || *s == '\t') s++;
                    if (sc_strncmp(s, "!if ", 4) == 0) depth++;
                    else if (sc_streq(s, "!endif")) depth--;
                }
            }
            continue;
        }

        if (sc_streq(raw, "!endif")) {
            continue;
        }

        if (sc_strncmp(raw, "!repeat ", 8) == 0) {
            int ok = 1;
            int32_t count = script_eval_expr(raw + 8, &ok);
            if (!ok || count <= 0) {
                int depth = 1;
                while (pc + 1 < line_count && depth > 0) {
                    pc++;
                    char* s = lines[pc];
                    while (*s == ' ' || *s == '\t') s++;
                    if (sc_strncmp(s, "!repeat ", 8) == 0) depth++;
                    else if (sc_streq(s, "!end")) depth--;
                }
            } else if (loop_sp < MAX_LOOP_DEPTH) {
                loop_start[loop_sp] = pc;
                loop_rem[loop_sp] = count;
                loop_sp++;
            }
            continue;
        }

        if (sc_streq(raw, "!end")) {
            if (loop_sp > 0) {
                loop_rem[loop_sp - 1]--;
                if (loop_rem[loop_sp - 1] > 0) {
                    pc = loop_start[loop_sp - 1];
                } else {
                    loop_sp--;
                }
            }
            continue;
        }

        char expanded_cmd[MAX_LINE_LEN];
        script_expand_vars(raw, expanded_cmd, MAX_LINE_LEN);
        execute_command(expanded_cmd);
    }
}
