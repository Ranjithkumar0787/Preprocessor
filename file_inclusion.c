#include "analyzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} Buffer;

static int append_text(Buffer *b, const char *s)
{
    size_t n = strlen(s);
    if (b->length + n + 1 > b->capacity) {
        size_t cap = b->capacity ? b->capacity : 256;
        while (cap < b->length + n + 1) cap *= 2;
        char *p = realloc(b->data, cap);
        if (!p) return 0;
        b->data = p;
        b->capacity = cap;
    }
    memcpy(b->data + b->length, s, n + 1);
    b->length += n;
    return 1;
}

static char *read_file(const char *path)
{
    FILE *fp = fopen(path, "rb");
    long size;
    char *data;

    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    size = ftell(fp);
    if (size < 0) { fclose(fp); return NULL; }
    rewind(fp);

    data = malloc((size_t)size + 1);
    if (!data) { fclose(fp); return NULL; }
    if (fread(data, 1, (size_t)size, fp) != (size_t)size) {
        free(data); fclose(fp); return NULL;
    }
    data[size] = '\0';
    fclose(fp);
    return data;
}

static void trim_right(char *s)
{
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\r' || isspace((unsigned char)s[n - 1])))
        s[--n] = '\0';
}

static char *join_path(const char *dir, const char *name)
{
    size_t n = strlen(dir) + strlen(name) + 2;
    char *path = malloc(n);
    if (!path) return NULL;
    if (dir[0] == '\0')
        snprintf(path, n, "%s", name);
    else
        snprintf(path, n, "%s/%s", dir, name);
    return path;
}

static char *directory_of(const char *path)
{
    const char *slash = strrchr(path, '/');
    if (!slash) return strdup(".");
    size_t n = (size_t)(slash - path);
    char *dir = malloc(n + 1);
    if (!dir) return NULL;
    memcpy(dir, path, n);
    dir[n] = '\0';
    return dir;
}

static char *expand_file(const char *path, int depth)
{
    char *source, *dir;
    Buffer out = {NULL, 0, 0};
    char *cursor;

    if (depth > 20) {
        fprintf(stderr, "Error: maximum include depth exceeded at %s\n", path);
        return NULL;
    }

    source = read_file(path);
    if (!source) {
        fprintf(stderr, "Error: cannot open input/header file: %s\n", path);
        return NULL;
    }
    dir = directory_of(path);
    if (!dir) { free(source); return NULL; }

    cursor = source;
    while (*cursor) {
        char *line_end = strchr(cursor, '\n');
        size_t len = line_end ? (size_t)(line_end - cursor) : strlen(cursor);
        char *line = malloc(len + 1);

        if (!line) goto fail;
        memcpy(line, cursor, len);
        line[len] = '\0';
        trim_right(line);

        char *p = line;
        while (isspace((unsigned char)*p)) p++;

        if (strncmp(p, "#include", 8) == 0) {
            char *q = p + 8;
            while (isspace((unsigned char)*q)) q++;

            if (*q == '"') {
                char *end = strchr(q + 1, '"');
                if (!end) {
                    fprintf(stderr, "Error: malformed include in %s\n", path);
                    free(line);
                    goto fail;
                }
                *end = '\0';
                char *header_path = join_path(dir, q + 1);
                char *included;
                if (!header_path) { free(line); goto fail; }
                included = expand_file(header_path, depth + 1);
                free(header_path);
                if (!included) { free(line); goto fail; }
                if (!append_text(&out, included)) {
                    free(included); free(line); goto fail;
                }
                free(included);
                if (!append_text(&out, "\n")) { free(line); goto fail; }
            } else {
                /* System headers such as <stdio.h> are retained in the output. */
                if (!append_text(&out, line) || !append_text(&out, "\n")) {
                    free(line); goto fail;
                }
            }
        } else {
            if (!append_text(&out, line) ||
                (line_end && !append_text(&out, "\n"))) {
                free(line); goto fail;
            }
        }

        free(line);
        cursor = line_end ? line_end + 1 : cursor + len;
    }

    free(source);
    free(dir);
    if (!out.data) return strdup("");
    return out.data;

fail:
    free(source);
    free(dir);
    free(out.data);
    return NULL;
}

char *process_includes(const char *source, const char *base_dir)
{
    (void)source;
    (void)base_dir;
    /* This public function is kept for the module interface.
       preprocess_file uses expand_file so relative paths are resolved correctly. */
    return NULL;
}

/* Internal entry point used by preprocess_file in main pipeline. */
char *expand_includes_from_path(const char *input_path)
{
    return expand_file(input_path, 0);
}

