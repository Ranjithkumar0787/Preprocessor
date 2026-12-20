
#include "analyzer.h"
#include <stdio.h>
#include <stdlib.h>

char *expand_includes_from_path(const char *input_path);

int preprocess_file(const char *input_path, const char *output_path)
{
    char *included;
    char *without_comments;
    char *processed;
    FILE *fp;

    /* Step 1: Include header files */

    included = expand_includes_from_path(input_path);

    if (included == NULL)
    {
        printf("File inclusion failed\n");
        return 1;
    }

    /* Step 2: Remove comments */

    without_comments = remove_comments(included);

    free(included);

    if (without_comments == NULL)
    {
        printf("Comment removal failed\n");
        return 1;
    }

    /* Step 3: Process macros and conditions */

    processed = process_macros_and_conditionals(without_comments);

    free(without_comments);

    if (processed == NULL)
    {
        printf("Macro processing failed\n");
        return 1;
    }

    /* Step 4: Write output file */

    fp = fopen(output_path, "w");

    if (fp == NULL)
    {
        printf("Cannot create output file\n");
        free(processed);
        return 1;
    }

    fputs(processed, fp);

    fclose(fp);

    free(processed);

    printf("Preprocessing completed successfully\n");

    return 0;
}

