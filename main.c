/*
 * main.c — load CSV, analyse, write a report.
 */

#include <stdio.h>
#include <stdlib.h>

#include "io.h"

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input.csv> [output.txt]\n", argv[0]);
        return 1;
    }

    const char *input_path  = argv[1];
    const char *output_path = (argc >= 3) ? argv[2] : "results.txt";

    int rc = process_file(input_path, output_path);
    if (rc == 0) {
        printf("Analysis complete. Report written to '%s'.\n", output_path);
    }
    return rc;
}
