#include "analyzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Implemented in file_inclusion.c; kept internal to this project. */
char *expand_includes_from_path(const char *input_path);

int preprocess_file(const char *input_path, const char *output_path)
{
    char *included, *without_comments, *processed;
    FILE *out;

    included = expand_includes_from_path(input_path);
    if (!included) return -1;

    without_comments = remove_comments(included);
    free(included);
    if (!without_comments) {
        fprintf(stderr, "Error: comment-removal stage failed.\n");
        return -1;
    }

    processed = process_macros_and_conditionals(without_comments);
    free(without_comments);
    if (!processed) {
        fprintf(stderr, "Error: macro/conditional stage failed.\n");
        return -1;
    }

    out = fopen(output_path, "w");
    if (!out) {
        fprintf(stderr, "Error: cannot create output file: %s\n", output_path);
        free(processed);
        return -1;
    }

    if (fputs(processed, out) == EOF) {
        fprintf(stderr, "Error: writing output failed.\n");
        fclose(out);
        free(processed);
        return -1;
    }

    fclose(out);
    free(processed);
    return 0;
}

