/*
 * io.c
 * -----------------------------------------------------------------------------
 * File I/O implementations.
 *
 * The CSV loader is deliberately paranoid:
 *   - missing file            -> clean error, returns NULL
 *   - empty file              -> clean error, returns NULL
 *   - header only, no data    -> clean error, returns NULL
 *   - malformed data rows     -> warning, row skipped, parsing continues
 *   - allocation failure      -> clean error, frees file handle
 *
 * These behaviours are documented in the logbook and exercised by the
 * test inputs listed in the testing-strategy section.
 */

#include "io.h"
#include "waveform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dirent.h>

/* 512 bytes covers any sensibly formatted row of 8 doubles and a newline. */
#define LINE_BUF_SIZE 512

/* How many "top by magnitude" samples to list per phase in the report. */
#define TOP_SAMPLES_LISTED 5

/* -------------------------------------------------------------------------
 * Pass 1 of the CSV loader: count non-blank data rows (skips header).
 * Rewinds the file pointer before returning so pass 2 can start at the top.
 * ------------------------------------------------------------------------- */
static size_t count_data_rows(FILE *f)
{
    char buf[LINE_BUF_SIZE];
    size_t count = 0;
    int line_number = 0;

    while (fgets(buf, sizeof(buf), f)) {
        ++line_number;
        if (line_number == 1) continue;  /* skip CSV header */

        /* Consider the line blank if it contains only whitespace. */
        int blank = 1;
        for (const char *c = buf; *c != '\0'; ++c) {
            if (*c != '\n' && *c != '\r' && *c != ' ' && *c != '\t') {
                blank = 0;
                break;
            }
        }
        if (!blank) ++count;
    }
    rewind(f);
    return count;
}

WaveformSample *load_csv(const char *path, size_t *out_count)
{
    if (path == NULL || out_count == NULL) {
        fprintf(stderr, "load_csv: invalid arguments\n");
        return NULL;
    }
    *out_count = 0;

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "Error: cannot open file '%s'\n", path);
        return NULL;
    }

    size_t n = count_data_rows(f);
    if (n == 0) {
        fprintf(stderr, "Error: file '%s' contains no data rows\n", path);
        fclose(f);
        return NULL;
    }

    WaveformSample *samples = (WaveformSample *)malloc(n * sizeof(WaveformSample));
    if (samples == NULL) {
        fprintf(stderr, "Error: out of memory (tried to allocate %zu samples)\n", n);
        fclose(f);
        return NULL;
    }

    char buf[LINE_BUF_SIZE];

    /* Discard header row. */
    if (fgets(buf, sizeof(buf), f) == NULL) {
        fprintf(stderr, "Error: unable to read header from '%s'\n", path);
        free(samples);
        fclose(f);
        return NULL;
    }

    /* Pass 2: parse data rows. Pointer arithmetic: advance `dst` through
     * the allocated buffer without using an index. */
    WaveformSample *dst = samples;
    WaveformSample *end = samples + n;
    int line_number = 1;   /* line 1 was the header we just skipped */
    size_t good = 0;

    while (dst < end && fgets(buf, sizeof(buf), f)) {
        ++line_number;

        int parsed = sscanf(buf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                            &dst->timestamp,
                            &dst->phase_A_voltage,
                            &dst->phase_B_voltage,
                            &dst->phase_C_voltage,
                            &dst->line_current,
                            &dst->frequency,
                            &dst->power_factor,
                            &dst->thd_percent);

        if (parsed == 8) {
            ++dst;
            ++good;
        } else if (parsed <= 0) {
            /* Blank line or unparseable - ignore quietly. */
        } else {
            fprintf(stderr,
                    "Warning: malformed row at line %d in '%s' (got %d/8 fields), skipping\n",
                    line_number, path, parsed);
        }
    }

    fclose(f);

    if (good == 0) {
        fprintf(stderr, "Error: no valid rows parsed from '%s'\n", path);
        free(samples);
        return NULL;
    }

    *out_count = good;
    return samples;
}

/* -------------------------------------------------------------------------
 * Format the uint8_t status flags as an 8-bit binary string (MSB first)
 * into the caller-provided buffer. buf must hold at least 9 bytes.
 * ------------------------------------------------------------------------- */
static void format_flags_binary(uint8_t flags, char *buf)
{
    for (int bit = 7; bit >= 0; --bit) {
        buf[7 - bit] = ((flags >> bit) & 1u) ? '1' : '0';
    }
    buf[8] = '\0';
}

/* -------------------------------------------------------------------------
 * Render one phase's analysis into the already-open report file.
 * ------------------------------------------------------------------------- */
static void write_phase_section(FILE *f,
                                const char          *label,
                                const PhaseAnalysis *a,
                                const WaveformSample *samples,
                                size_t              n,
                                PhaseId             phase)
{
    fprintf(f, "  %s\n", label);
    fprintf(f, "    RMS voltage ............... %10.4f V   (nominal %.1f)\n",
            a->rms, NOMINAL_RMS_VOLTAGE);
    fprintf(f, "    Peak-to-peak amplitude .... %10.4f V\n", a->peak_to_peak);
    fprintf(f, "    Minimum voltage ........... %10.4f V\n", a->min_voltage);
    fprintf(f, "    Maximum voltage ........... %10.4f V\n", a->max_voltage);
    fprintf(f, "    DC offset (mean) .......... %10.6f V\n", a->dc_offset);
    fprintf(f, "    Variance .................. %10.4f V^2\n", a->variance);
    fprintf(f, "    Standard deviation ........ %10.4f V\n", a->std_dev);
    fprintf(f, "    Clipping events (|v|>=%.1f V) %6zu samples\n",
            CLIPPING_THRESHOLD, a->clipping_count);
    fprintf(f, "    Within +/- %.0f %% of %.0f V .. %s\n",
            RMS_TOLERANCE_PERCENT, NOMINAL_RMS_VOLTAGE,
            a->in_tolerance ? "YES" : "NO");

    char bits[9];
    format_flags_binary(a->status_flags, bits);
    fprintf(f, "    Status flags (bits 7..0) .. 0b%s   (0x%02X)\n", bits, a->status_flags);
    if (a->status_flags & FLAG_CLIPPING)
        fprintf(f, "      [!] bit 0 set - CLIPPING detected\n");
    if (a->status_flags & FLAG_OUT_OF_TOLERANCE)
        fprintf(f, "      [!] bit 1 set - OUT OF TOLERANCE\n");
    if (a->status_flags & FLAG_DC_OFFSET)
        fprintf(f, "      [!] bit 2 set - SIGNIFICANT DC OFFSET\n");

    /* Distinction-level extension: top N samples by magnitude, via our
     * pointer-based insertion sort. We extract the column first so we do
     * not disturb the caller's sample buffer. */
    double *vs = extract_phase_voltages(samples, n, phase);
    if (vs != NULL) {
        sort_voltages_by_magnitude(vs, n);
        size_t show = (n < TOP_SAMPLES_LISTED) ? n : TOP_SAMPLES_LISTED;
        fprintf(f, "    Top %zu samples by magnitude:\n", show);
        for (size_t i = 0; i < show; ++i) {
            fprintf(f, "        %2zu.  %10.4f V   (|v| = %.4f)\n",
                    i + 1, vs[i], fabs(vs[i]));
        }
        free(vs);
    }
    fprintf(f, "\n");
}

int write_report(const char         *path,
                 const char         *source_filename,
                 const WaveformSample *samples,
                 size_t              n,
                 const PhaseAnalysis *phase_a,
                 const PhaseAnalysis *phase_b,
                 const PhaseAnalysis *phase_c)
{
    if (path == NULL || samples == NULL ||
        phase_a == NULL || phase_b == NULL || phase_c == NULL) {
        fprintf(stderr, "write_report: invalid arguments\n");
        return 1;
    }

    FILE *f = fopen(path, "w");
    if (f == NULL) {
        fprintf(stderr, "Error: cannot write to '%s'\n", path);
        return 1;
    }

    fprintf(f, "============================================================\n");
    fprintf(f, "   POWER QUALITY WAVEFORM ANALYSER  -  RESULTS REPORT\n");
    fprintf(f, "============================================================\n\n");
    fprintf(f, "Source file     : %s\n",
            source_filename ? source_filename : "(unknown)");
    fprintf(f, "Samples analysed: %zu\n", n);
    if (n >= 2) {
        double dt = samples[1].timestamp - samples[0].timestamp;
        fprintf(f, "Time window     : %.6f s to %.6f s  (span %.4f ms)\n",
                samples[0].timestamp, samples[n - 1].timestamp,
                1000.0 * (samples[n - 1].timestamp - samples[0].timestamp));
        if (dt > 0.0) {
            fprintf(f, "Sample rate     : %.1f Hz  (step %.4f ms)\n",
                    1.0 / dt, dt * 1000.0);
        }
    }
    fprintf(f, "\n--- Per-phase analysis -------------------------------------\n\n");

    write_phase_section(f, "PHASE A", phase_a, samples, n, PHASE_A);
    write_phase_section(f, "PHASE B", phase_b, samples, n, PHASE_B);
    write_phase_section(f, "PHASE C", phase_c, samples, n, PHASE_C);

    /* ---------------- Summary section ---------------- */
    fprintf(f, "--- Summary ------------------------------------------------\n\n");

    size_t total_clipping = phase_a->clipping_count
                          + phase_b->clipping_count
                          + phase_c->clipping_count;
    int all_in_tol = phase_a->in_tolerance
                   && phase_b->in_tolerance
                   && phase_c->in_tolerance;
    uint8_t combined = phase_a->status_flags
                     | phase_b->status_flags
                     | phase_c->status_flags;

    fprintf(f, "  Total clipping events across all phases: %zu\n", total_clipping);
    fprintf(f, "  All phases within +/- %.0f %% tolerance : %s\n",
            RMS_TOLERANCE_PERCENT, all_in_tol ? "YES" : "NO");
    fprintf(f, "  Combined status flags (A|B|C)          : 0x%02X\n", combined);

    fprintf(f, "\n  VERDICT: ");
    if (combined == 0) {
        fprintf(f, "OK - all metrics within acceptable range.\n");
    } else if (combined & FLAG_CLIPPING) {
        fprintf(f, "ANOMALY - clipping detected; waveform is saturating the sensor.\n");
    } else if (combined & FLAG_OUT_OF_TOLERANCE) {
        fprintf(f, "OUT OF TOLERANCE - one or more phases outside +/- %.0f %%.\n",
                RMS_TOLERANCE_PERCENT);
    } else {
        fprintf(f, "REVIEW - non-critical status flag(s) set.\n");
    }
    fprintf(f, "\n============================================================\n");

    fclose(f);
    return 0;
}

int process_file(const char *input_path, const char *output_path)
{
    if (input_path == NULL || output_path == NULL) {
        fprintf(stderr, "process_file: invalid arguments\n");
        return 1;
    }

    size_t n = 0;
    WaveformSample *samples = load_csv(input_path, &n);
    if (samples == NULL) return 1;

    PhaseAnalysis a = analyse_phase(samples, n, PHASE_A);
    PhaseAnalysis b = analyse_phase(samples, n, PHASE_B);
    PhaseAnalysis c = analyse_phase(samples, n, PHASE_C);

    int rc = write_report(output_path, input_path, samples, n, &a, &b, &c);

    free(samples);   /* single point of release; paired with malloc in load_csv */
    return rc;
}

/* Case-insensitive ".csv" suffix test. */
static int has_csv_extension(const char *name)
{
    size_t len = strlen(name);
    if (len < 4) return 0;
    const char *ext = name + len - 4;
    return (ext[0] == '.')
        && (ext[1] == 'c' || ext[1] == 'C')
        && (ext[2] == 's' || ext[2] == 'S')
        && (ext[3] == 'v' || ext[3] == 'V');
}

int process_directory(const char *dir_path)
{
    if (dir_path == NULL) {
        fprintf(stderr, "process_directory: null path\n");
        return 1;
    }

    DIR *d = opendir(dir_path);
    if (d == NULL) {
        fprintf(stderr, "Error: cannot open directory '%s'\n", dir_path);
        return 1;
    }

    int  overall   = 0;
    int  processed = 0;
    size_t dlen    = strlen(dir_path);
    struct dirent *entry;

    while ((entry = readdir(d)) != NULL) {
        if (!has_csv_extension(entry->d_name)) continue;

        size_t nlen = strlen(entry->d_name);

        /* +2: '/' separator and null terminator. */
        char *input_path = (char *)malloc(dlen + nlen + 2);
        if (input_path == NULL) { overall = 1; continue; }
        sprintf(input_path, "%s/%s", dir_path, entry->d_name);

        /* Output: replace ".csv" with "_results.txt".
         * +16 covers "_results.txt\0" with room to spare. */
        char *output_path = (char *)malloc(dlen + nlen + 16);
        if (output_path == NULL) { free(input_path); overall = 1; continue; }

        /* nlen >= 4 because has_csv_extension returned true. */
        size_t base_len = nlen - 4;
        /* Write "dir/base_results.txt". */
        sprintf(output_path, "%s/%.*s_results.txt",
                dir_path, (int)base_len, entry->d_name);

        printf("Processing: %s\n", input_path);
        printf("   -> %s\n", output_path);

        int rc = process_file(input_path, output_path);
        if (rc != 0) overall = rc;
        else ++processed;

        free(input_path);
        free(output_path);
    }

    closedir(d);
    printf("\nBatch complete: %d file(s) processed successfully.\n", processed);
    return overall;
}
