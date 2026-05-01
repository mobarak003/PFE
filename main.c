/*
 * main.c — load a CSV and print the RMS for each phase.
 */

#include <stdio.h>
#include <stdlib.h>

#include "io.h"
#include "waveform.h"

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input.csv>\n", argv[0]);
        return 1;
    }

    size_t n = 0;
    WaveformSample *samples = load_csv(argv[1], &n);
    if (samples == NULL) return 1;

    printf("Loaded %zu samples from %s\n", n, argv[1]);
    printf("RMS phase A = %.4f V\n", compute_rms(samples, n, PHASE_A));
    printf("RMS phase B = %.4f V\n", compute_rms(samples, n, PHASE_B));
    printf("RMS phase C = %.4f V\n", compute_rms(samples, n, PHASE_C));

    free(samples);
    return 0;
}
