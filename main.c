#include "analyzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_usage(const char *program)
{
    fprintf(stderr, "Usage: %s <input.c> [output.i]\n", program);
}

int main(int argc, char *argv[])
{
    const char *input_path;
    const char *output_path;
    char default_output[1024];

    if (argc < 2 || argc > 3) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    input_path = argv[1];

    if (argc == 3) {
        output_path = argv[2];
    } else {
        const char *base = strrchr(input_path, '/');
        base = base ? base + 1 : input_path;

        if (snprintf(default_output, sizeof(default_output),
                     "output/%s.i", base) >= (int)sizeof(default_output)) {
            fprintf(stderr, "Error: input filename is too long.\n");
            return EXIT_FAILURE;
        }
        output_path = default_output;
    }

    if (preprocess_file(input_path, output_path) != 0) {
        return EXIT_FAILURE;
    }

    printf("Preprocessing completed successfully.\n");
    printf("Output generated: %s\n", output_path);
    return EXIT_SUCCESS;
}

