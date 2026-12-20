
#include "analyzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char *append_text(char *output, const char *text)
{
    size_t old_len = output ? strlen(output) : 0;
    size_t new_len = strlen(text);

    char *temp = realloc(output, old_len + new_len + 1);

    if (temp == NULL)
    {
        free(output);
        return NULL;
    }

    memcpy(temp + old_len, text, new_len + 1);

    return temp;
}

static char *read_file(const char *filename)
{
    FILE *fp;
    char *data;
    long size;

    fp = fopen(filename, "r");

    if (fp == NULL)
        return NULL;

    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    rewind(fp);

    if (size < 0)
    {
        fclose(fp);
        return NULL;
    }

    data = malloc(size + 1);

    if (data == NULL)
    {
        fclose(fp);
        return NULL;
    }

    size_t count = fread(data, 1, size, fp);

    if (count != (size_t)size)
    {
        free(data);
        fclose(fp);
        return NULL;
    }

    data[size] = '\0';

    fclose(fp);

    return data;
}

static char *get_directory(const char *path)
{
    char *dir;
    const char *slash = strrchr(path, '/');

    if (slash == NULL)
    {
        dir = malloc(2);

        if (dir != NULL)
            strcpy(dir, ".");

        return dir;
    }

    size_t len = slash - path;

    dir = malloc(len + 1);

    if (dir == NULL)
        return NULL;

    strncpy(dir, path, len);
    dir[len] = '\0';

    if (dir[0] == '\0')
    {
        free(dir);
        dir = malloc(2);

        if (dir != NULL)
            strcpy(dir, "/");
    }

    return dir;
}

static char *expand_file(const char *filename, int depth)
{
    FILE *fp;
    char line[1024];
    char *output = NULL;
    char *dir;

    if (depth > 20)
    {
        printf("Maximum include depth exceeded: %s\n", filename);
        return NULL;
    }

    fp = fopen(filename, "r");

    if (fp == NULL)
    {
        printf("Cannot open file: %s\n", filename);
        return NULL;
    }

    dir = get_directory(filename);

    if (dir == NULL)
    {
        fclose(fp);
        return NULL;
    }

    while (fgets(line, sizeof(line), fp))
    {
        char *p = line;

        while (isspace((unsigned char)*p))
            p++;

        if (strncmp(p, "#include", 8) == 0)
        {
            char *start = strchr(p, '"');

            if (start != NULL)
            {
                char *end = strchr(start + 1, '"');

                if (end == NULL)
                {
                    printf("Invalid include statement\n");
                    goto fail;
                }

                *end = '\0';

                char header[1024];

                snprintf(header, sizeof(header),
                         "%s/%s", dir, start + 1);

                char *included = expand_file(header, depth + 1);

                if (included == NULL)
                    goto fail;

                char *temp = append_text(output, included);

                if (temp == NULL)
                {
                    free(included);
                    output = NULL;
                    goto fail;
                }

                output = temp;

                free(included);

                temp = append_text(output, "\n");

                if (temp == NULL)
                {
                    output = NULL;
                    goto fail;
                }

                output = temp;
            }
            else
            {
                /* Keep system headers such as <stdio.h> */

                char *temp = append_text(output, line);

                if (temp == NULL)
                {
                    output = NULL;
                    goto fail;
                }

                output = temp;
            }
        }
        else
        {
            char *temp = append_text(output, line);

            if (temp == NULL)
            {
                output = NULL;
                goto fail;
            }

            output = temp;
        }
    }

    fclose(fp);
    free(dir);

    if (output == NULL)
    {
        output = malloc(1);

        if (output != NULL)
            output[0] = '\0';
    }

    return output;

fail:

    fclose(fp);
    free(dir);
    free(output);

    return NULL;
}

char *process_includes(const char *source, const char *base_dir)
{
    (void)source;
    (void)base_dir;

    return NULL;
}

char *expand_includes_from_path(const char *input_path)
{
    return expand_file(input_path, 0);
}

