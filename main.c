/*
 * main.c — load a CSV and print metrics for phase A.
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

    printf("Loaded %zu samples from %s\n\n", n, argv[1]);

    for (PhaseId phase = PHASE_A; phase <= PHASE_C; ++phase) {
        double vmin = 0.0, vmax = 0.0;
        get_min_max(samples, n, phase, &vmin, &vmax);
        printf("Phase %c:\n", 'A' + (int)phase);
        printf("    RMS       = %.4f V\n", compute_rms(samples, n, phase));
        printf("    Peak-Peak = %.4f V\n", compute_peak_to_peak(samples, n, phase));
        printf("    DC offset = %.4f V\n", compute_dc_offset(samples, n, phase));
        printf("    min, max  = %.4f, %.4f V\n\n", vmin, vmax);
    }

    free(samples);
    return 0;
}
