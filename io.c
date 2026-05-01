/*
 * io.c
 * -----------------------------------------------------------------------------
 * Initial CSV loader.
 */

#include "io.h"

#include <stdio.h>
#include <stdlib.h>

#define LINE_BUF_SIZE 512

WaveformSample *load_csv(const char *path, size_t *out_count)
{
    if (path == NULL || out_count == NULL) return NULL;
    *out_count = 0;

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "Error: cannot open file '%s'\n", path);
        return NULL;
    }

    WaveformSample *samples = (WaveformSample *)malloc(MAX_SAMPLES * sizeof(WaveformSample));
    if (samples == NULL) {
        fclose(f);
        return NULL;
    }

    char buf[LINE_BUF_SIZE];
    size_t i = 0;

    /* Discard the CSV header row before parsing data. */
    if (fgets(buf, sizeof(buf), f) == NULL) {
        free(samples);
        fclose(f);
        return NULL;
    }

    while (i < MAX_SAMPLES && fgets(buf, sizeof(buf), f)) {
        WaveformSample *s = samples + i;
        int parsed = sscanf(buf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                            &s->timestamp,
                            &s->phase_A_voltage,
                            &s->phase_B_voltage,
                            &s->phase_C_voltage,
                            &s->line_current,
                            &s->frequency,
                            &s->power_factor,
                            &s->thd_percent);
        if (parsed == 8) ++i;
    }

    fclose(f);
    *out_count = i;
    return samples;
}
