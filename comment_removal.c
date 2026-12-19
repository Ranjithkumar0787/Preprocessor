#include "analyzer.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} Buffer;

static int append_char(Buffer *b, char c)
{
    if (b->length + 1 >= b->capacity) {
        size_t new_capacity = b->capacity ? b->capacity * 2 : 128;
        char *new_data = realloc(b->data, new_capacity);
        if (!new_data) return 0;
        b->data = new_data;
        b->capacity = new_capacity;
    }
    b->data[b->length++] = c;
    b->data[b->length] = '\0';
    return 1;
}

char *remove_comments(const char *source)
{
    enum State { NORMAL, STRING, CHARACTER, LINE_COMMENT, BLOCK_COMMENT };
    enum State state = NORMAL;
    Buffer out = {NULL, 0, 0};
    size_t i = 0;

    if (!source) return NULL;
    if (!append_char(&out, '\0')) return NULL;
    out.length = 0;

    while (source[i]) {
        char c = source[i];
        char next = source[i + 1];

        if (state == NORMAL) {
            if (c == '"' ) {
                state = STRING;
                if (!append_char(&out, c)) goto fail;
                i++;
            } else if (c == '\'') {
                state = CHARACTER;
                if (!append_char(&out, c)) goto fail;
                i++;
            } else if (c == '/' && next == '/') {
                state = LINE_COMMENT;
                if (!append_char(&out, ' ') || !append_char(&out, ' ')) goto fail;
                i += 2;
            } else if (c == '/' && next == '*') {
                state = BLOCK_COMMENT;
                if (!append_char(&out, ' ') || !append_char(&out, ' ')) goto fail;
                i += 2;
            } else {
                if (!append_char(&out, c)) goto fail;
                i++;
            }
        } else if (state == STRING || state == CHARACTER) {
            if (!append_char(&out, c)) goto fail;
            if (c == '\\' && source[i + 1]) {
                if (!append_char(&out, source[i + 1])) goto fail;
                i += 2;
            } else {
                if ((state == STRING && c == '"') ||
                    (state == CHARACTER && c == '\'')) {
                    state = NORMAL;
                }
                i++;
            }
        } else if (state == LINE_COMMENT) {
            if (c == '\n') {
                state = NORMAL;
                if (!append_char(&out, '\n')) goto fail;
            }
            i++;
        } else { /* BLOCK_COMMENT */
            if (c == '*' && next == '/') {
                state = NORMAL;
                if (!append_char(&out, ' ') || !append_char(&out, ' ')) goto fail;
                i += 2;
            } else {
                if (c == '\n' && !append_char(&out, '\n')) goto fail;
                i++;
            }
        }
    }

    if (!append_char(&out, '\0')) goto fail;
    return out.data;

fail:
    free(out.data);
    return NULL;
}

