/*
 * main.c
 * -----------------------------------------------------------------------------
 * Entry point for the Power Quality Waveform Analyser.
 *
 * main.c contains NO analysis logic. It only:
 *   1. parses command-line arguments
 *   2. decides whether we're in single-file or batch mode
 *   3. delegates to io.c
 *   4. returns an appropriate exit code
 *
 * Usage:
 *     analyser <input.csv>             -> results.txt
 *     analyser <input.csv> <out.txt>   -> <out.txt>
 *     analyser --batch <directory>     -> one report per .csv in the directory
 *     analyser --help                  -> print usage, exit 0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "io.h"

static void print_usage(const char *program)
{
    fprintf(stderr,
        "Power Quality Waveform Analyser\n"
        "-------------------------------\n"
        "Usage:\n"
        "  %s <input.csv>              Analyse one file, write results.txt\n"
        "  %s <input.csv> <output>     Analyse one file, write to <output>\n"
        "  %s --batch <directory>      Process every .csv file in <directory>\n"
        "  %s --help                   Show this message\n"
        "\n",
        program, program, program, program);
}

/* Returns 1 if path exists and is a directory. */
static int is_directory(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}

int main(int argc, char *argv[])
{
    const char *program = (argc > 0) ? argv[0] : "analyser";

    if (argc < 2) {
        fprintf(stderr, "Error: missing argument.\n\n");
        print_usage(program);
        return 1;
    }

    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_usage(program);
        return 0;
    }

    /* ---- Batch mode -------------------------------------------------- */
    if (strcmp(argv[1], "--batch") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: --batch requires a directory argument.\n\n");
            print_usage(program);
            return 1;
        }
        if (!is_directory(argv[2])) {
            fprintf(stderr, "Error: '%s' is not a directory.\n", argv[2]);
            return 1;
        }
        return process_directory(argv[2]);
    }

    /* ---- Single-file mode -------------------------------------------- */
    const char *input_path  = argv[1];
    const char *output_path = (argc >= 3) ? argv[2] : "results.txt";

    if (is_directory(input_path)) {
        fprintf(stderr,
                "Error: '%s' is a directory. Use --batch to process directories.\n\n",
                input_path);
        print_usage(program);
        return 1;
    }

    int rc = process_file(input_path, output_path);
    if (rc == 0) {
        printf("Analysis complete. Report written to '%s'.\n", output_path);
    }
    return rc;
}
