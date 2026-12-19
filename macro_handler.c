#include "analyzer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *name;
    char *value;
    int function_like;
    char **params;
    size_t param_count;
} Macro;

typedef struct {
    Macro *items;
    size_t count;
    size_t capacity;
} MacroTable;

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} Buffer;

static int putn(Buffer *b, const char *s, size_t n)
{
    if (b->length + n + 1 > b->capacity) {
        size_t cap = b->capacity ? b->capacity : 256;
        while (cap < b->length + n + 1) cap *= 2;
        char *p = realloc(b->data, cap);
        if (!p) return 0;
        b->data = p; b->capacity = cap;
    }
    memcpy(b->data + b->length, s, n);
    b->length += n;
    b->data[b->length] = '\0';
    return 1;
}

static int putc_buf(Buffer *b, char c) { return putn(b, &c, 1); }

static char *slice(const char *s, size_t n)
{
    char *p = malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n); p[n] = '\0';
    return p;
}

static void free_macro(Macro *m)
{
    size_t i;
    free(m->name); free(m->value);
    for (i = 0; i < m->param_count; i++) free(m->params[i]);
    free(m->params);
}

static void table_free(MacroTable *t)
{
    size_t i;
    for (i = 0; i < t->count; i++) free_macro(&t->items[i]);
    free(t->items);
}

static Macro *find_macro(MacroTable *t, const char *name, size_t n)
{
    size_t i;
    for (i = 0; i < t->count; i++)
        if (strlen(t->items[i].name) == n &&
            strncmp(t->items[i].name, name, n) == 0)
            return &t->items[i];
    return NULL;
}

static int set_macro(MacroTable *t, Macro *m)
{
    Macro *old = find_macro(t, m->name, strlen(m->name));
    if (old) {
        free_macro(old);
        *old = *m;
        memset(m, 0, sizeof(*m));
        return 1;
    }
    if (t->count == t->capacity) {
        size_t cap = t->capacity ? t->capacity * 2 : 16;
        Macro *p = realloc(t->items, cap * sizeof(*p));
        if (!p) return 0;
        t->items = p; t->capacity = cap;
    }
    t->items[t->count++] = *m;
    memset(m, 0, sizeof(*m));
    return 1;
}

static void undef_macro(MacroTable *t, const char *name)
{
    size_t i;
    for (i = 0; i < t->count; i++) {
        if (strcmp(t->items[i].name, name) == 0) {
            free_macro(&t->items[i]);
            memmove(&t->items[i], &t->items[i + 1],
                    (t->count - i - 1) * sizeof(Macro));
            t->count--;
            return;
        }
    }
}

static char *trim(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

static int is_ident_start(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static int is_ident_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

static int parse_define(MacroTable *table, char *text)
{
    Macro m = {0};
    char *p = text;
    char *start;

    while (isspace((unsigned char)*p)) p++;
    if (!is_ident_start(*p)) return 1;
    start = p++;
    while (is_ident_char(*p)) p++;
    m.name = slice(start, (size_t)(p - start));
    if (!m.name) return 0;

    /* A function-like macro requires '(' immediately after its name. */
    if (*p == '(') {
        m.function_like = 1;
        p++;
        while (1) {
            while (isspace((unsigned char)*p)) p++;
            if (*p == ')') { p++; break; }
            start = p;
            while (is_ident_char(*p)) p++;
            if (p == start) { free_macro(&m); return 0; }
            char **new_params = realloc(m.params,
                (m.param_count + 1) * sizeof(char *));
            if (!new_params) { free_macro(&m); return 0; }
            m.params = new_params;
            m.params[m.param_count] = slice(start, (size_t)(p - start));
            if (!m.params[m.param_count]) { free_macro(&m); return 0; }
            m.param_count++;
            while (isspace((unsigned char)*p)) p++;
            if (*p == ',') { p++; continue; }
            if (*p == ')') { p++; break; }
            free_macro(&m); return 0;
        }
    }

    m.value = strdup(trim(p));
    if (!m.value) { free_macro(&m); return 0; }
    if (!set_macro(table, &m)) { free_macro(&m); return 0; }
    return 1;
}

static char *replace_params(const Macro *m, char **args)
{
    Buffer out = {0};
    const char *p = m->value;

    while (*p) {
        if (is_ident_start(*p)) {
            const char *start = p++;
            while (is_ident_char(*p)) p++;
            size_t n = (size_t)(p - start), i;
            int replaced = 0;
            for (i = 0; i < m->param_count; i++) {
                if (strlen(m->params[i]) == n &&
                    strncmp(m->params[i], start, n) == 0) {
                    if (!putn(&out, args[i], strlen(args[i]))) goto fail;
                    replaced = 1; break;
                }
            }
            if (!replaced && !putn(&out, start, n)) goto fail;
        } else {
            if (!putc_buf(&out, *p++)) goto fail;
        }
    }
    return out.data ? out.data : strdup("");
fail:
    free(out.data); return NULL;
}

static char *expand_text(MacroTable *table, const char *line, int depth)
{
    Buffer out = {0};
    const char *p = line;

    if (depth > 20) return strdup(line);
    while (*p) {
        if (*p == '"' || *p == '\'') {
            char quote = *p;
            if (!putc_buf(&out, *p++)) goto fail;
            while (*p) {
                char c = *p++;
                if (!putc_buf(&out, c)) goto fail;
                if (c == '\\' && *p) {
                    if (!putc_buf(&out, *p++)) goto fail;
                } else if (c == quote) break;
            }
        } else if (is_ident_start(*p)) {
            const char *start = p++;
            while (is_ident_char(*p)) p++;
            size_t n = (size_t)(p - start);
            Macro *m = find_macro(table, start, n);
            if (!m) {
                if (!putn(&out, start, n)) goto fail;
            } else if (!m->function_like) {
                char *expanded = expand_text(table, m->value, depth + 1);
                if (!expanded || !putn(&out, expanded, strlen(expanded))) {
                    free(expanded); goto fail;
                }
                free(expanded);
            } else {
                const char *q = p;
                while (isspace((unsigned char)*q)) q++;
                if (*q != '(') {
                    if (!putn(&out, start, n)) goto fail;
                } else {
                    char **args = calloc(m->param_count ? m->param_count : 1,
                                         sizeof(char *));
                    size_t argc = 0;
                    int level = 0;
                    const char *arg_start = q + 1;
                    q++;
                    for (;; q++) {
                        if (*q == '\0') { break; }
                        if (*q == '(') level++;
                        else if (*q == ')') {
                            if (level == 0) {
                                if (argc < m->param_count || q > arg_start) {
                                    if (argc < m->param_count)
                                        args[argc++] = trim(slice(arg_start,
                                            (size_t)(q - arg_start)));
                                }
                                q++;
                                break;
                            }
                            level--;
                        } else if (*q == ',' && level == 0) {
                            if (argc < m->param_count)
                                args[argc++] = trim(slice(arg_start,
                                    (size_t)(q - arg_start)));
                            arg_start = q + 1;
                        }
                    }
                    if (argc != m->param_count) {
                        size_t consumed = (size_t)(q - p);
                        if (!putn(&out, start, n) ||
                            !putn(&out, p, consumed)) {
                            for (size_t k=0;k<argc;k++) free(args[k]);
                            free(args); goto fail;
                        }
                    } else {
                        char *replacement = replace_params(m, args);
                        char *expanded = replacement ?
                            expand_text(table, replacement, depth + 1) : NULL;
                        if (!expanded || !putn(&out, expanded, strlen(expanded))) {
                            free(replacement); free(expanded);
                            for (size_t k=0;k<argc;k++) free(args[k]);
                            free(args); goto fail;
                        }
                        free(replacement); free(expanded);
                    }
                    for (size_t k=0;k<argc;k++) free(args[k]);
                    free(args);
                    p = q;
                }
            }
        } else {
            if (!putc_buf(&out, *p++)) goto fail;
        }
    }
    return out.data ? out.data : strdup("");
fail:
    free(out.data); return NULL;
}

static int condition_value(MacroTable *table, char *expr)
{
    expr = trim(expr);
    if (strncmp(expr, "defined", 7) == 0) {
        char *p = trim(expr + 7);
        if (*p == '(') {
            p++;
            while (isspace((unsigned char)*p)) p++;
            char *end = p;
            while (is_ident_char(*end)) end++;
            return find_macro(table, p, (size_t)(end - p)) != NULL;
        }
        char *end = p;
        while (is_ident_char(*end)) end++;
        return find_macro(table, p, (size_t)(end - p)) != NULL;
    }
    char *expanded = expand_text(table, expr, 0);
    if (!expanded) return 0;
    char *end;
    long value = strtol(expanded, &end, 0);
    while (isspace((unsigned char)*end)) end++;
    int result = (*end == '\0' && end != expanded) ? value != 0 : 0;
    free(expanded);
    return result;
}

char *process_macros_and_conditionals(const char *source)
{
    MacroTable table = {0};
    Buffer out = {0};
    struct Cond { int parent_active, condition, in_else; } stack[64];
    int level = 0, active = 1;
    const char *cursor = source;

    while (*cursor) {
        const char *end = strchr(cursor, '\n');
        size_t len = end ? (size_t)(end - cursor) : strlen(cursor);
        char *line = slice(cursor, len);
        if (!line) goto fail;
        char *p = trim(line);

        if (*p == '#') {
            p++;
            while (isspace((unsigned char)*p)) p++;
            if (strncmp(p, "ifdef", 5) == 0 && isspace((unsigned char)p[5])) {
                char *name = trim(p + 5);
                int cond = find_macro(&table, name, strlen(name)) != NULL;
                if (level >= 64) { free(line); goto fail; }
                stack[level++] = (struct Cond){active, cond, 0};
                active = active && cond;
            } else if (strncmp(p, "ifndef", 6) == 0 && isspace((unsigned char)p[6])) {
                char *name = trim(p + 6);
                int cond = find_macro(&table, name, strlen(name)) == NULL;
                if (level >= 64) { free(line); goto fail; }
                stack[level++] = (struct Cond){active, cond, 0};
                active = active && cond;
            } else if (strncmp(p, "if", 2) == 0 && isspace((unsigned char)p[2])) {
                int cond = condition_value(&table, p + 2);
                if (level >= 64) { free(line); goto fail; }
                stack[level++] = (struct Cond){active, cond, 0};
                active = active && cond;
            } else if (strcmp(p, "else") == 0) {
                if (level > 0 && !stack[level-1].in_else) {
                    stack[level-1].in_else = 1;
                    active = stack[level-1].parent_active &&
                             !stack[level-1].condition;
                }
            } else if (strcmp(p, "endif") == 0) {
                if (level > 0) {
                    active = stack[level-1].parent_active;
                    level--;
                }
            } else if (strncmp(p, "define", 6) == 0 && isspace((unsigned char)p[6])) {
                if (active && !parse_define(&table, p + 6)) {
                    free(line); goto fail;
                }
            } else if (strncmp(p, "undef", 5) == 0 && isspace((unsigned char)p[5])) {
                if (active) undef_macro(&table, trim(p + 5));
            } else if (active) {
                /* Keep other directives, e.g. system #include, unchanged. */
                if (!putn(&out, line, strlen(line))) { free(line); goto fail; }
                if (end && !putc_buf(&out, '\n')) { free(line); goto fail; }
            }
        } else if (active) {
            char *expanded = expand_text(&table, line, 0);
            if (!expanded || !putn(&out, expanded, strlen(expanded))) {
                free(expanded); free(line); goto fail;
            }
            free(expanded);
            if (end && !putc_buf(&out, '\n')) { free(line); goto fail; }
        }

        free(line);
        cursor = end ? end + 1 : cursor + len;
    }

    table_free(&table);
    return out.data ? out.data : strdup("");

fail:
    table_free(&table);
    free(out.data);
    return NULL;
}

