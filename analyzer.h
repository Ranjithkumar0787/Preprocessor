#ifndef ANALYZER_H
#define ANALYZER_H

#include <stddef.h>

/* Remove // and  ... * / comments while preserving string literals. */
char *remove_comments(const char *source);

/* Expand quoted user-header includes recursively. */
char *process_includes(const char *source, const char *base_dir);

/* Process #define, #undef and conditional compilation directives. */
char *process_macros_and_conditionals(const char *source);

/* Run all preprocessing stages and write the .i output file. */
int preprocess_file(const char *input_path, const char *output_path);

#endif

