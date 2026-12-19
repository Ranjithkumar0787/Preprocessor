#include "analyzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
    char output[100];
    char filename[100];
    char *dot;
    const char *base;

    if (argc != 2)
    {
        printf("Usage: %s input.c\n", argv[0]);
        return 1;
    }

    base = strrchr(argv[1], '/');
    base = (base == NULL) ? argv[1] : base + 1;

    strcpy(filename, base);

    dot = strrchr(filename, '.');
    if (dot != NULL)
        *dot = '\0';

    sprintf(output, "output/%s.i", filename);

    if (preprocess_file(argv[1], output) != 0)
        return 1;

    printf("Preprocessing completed successfully!\n");
    printf("Output file: %s\n", output);

    return 0;
}
