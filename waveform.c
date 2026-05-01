/*
 * waveform.c
 * -----------------------------------------------------------------------------
 * Implementation of all signal analysis routines. Every loop traverses the
 * sample array through a pointer, never a counter-indexed array, so the
 * module cleanly demonstrates the pointer-arithmetic requirement of the
 * brief. There are no global variables.
 */

#include "waveform.h"

#include <math.h>
#include <stdlib.h>

/* -------------------------------------------------------------------------
 * Internal helper: read the voltage for one phase from a single sample.
 *
 * We cannot simply offset into the struct with pointer arithmetic because
 * C does not guarantee that successive struct members lie at predictable
 * offsets (padding is implementation-defined). A switch is the
 * safe choice.
 * ------------------------------------------------------------------------- */
static double sample_voltage(const WaveformSample *s, PhaseId phase)
{
    switch (phase) {
        case PHASE_A: return s->phase_A_voltage;
        case PHASE_B: return s->phase_B_voltage;
        case PHASE_C: return s->phase_C_voltage;
    }
    return 0.0;  /* unreachable; silences a warning on some compilers */
}

/* -------------------------------------------------------------------------
 * RMS = sqrt( (1/n) * sum(v^2) )
 *
 * Single-pass accumulation walked by pointer. A naive index-based version
 * would read samples[i].phase_A_voltage; this version advances a pointer
 * from `samples` to `samples + n`, which is exactly the arithmetic the
 * brief asks us to use.
 * ------------------------------------------------------------------------- */
double compute_rms(const WaveformSample *samples, size_t n, PhaseId phase)
{
    if (samples == NULL || n == 0) return 0.0;

    double sum_sq = 0.0;
    const WaveformSample *end = samples + n;
    for (const WaveformSample *p = samples; p < end; ++p) {
        double v = sample_voltage(p, phase);
        sum_sq += v * v;
    }
    return sqrt(sum_sq / (double)n);
}

/* ------------------------------------------------------------------------- */
double compute_peak_to_peak(const WaveformSample *samples, size_t n, PhaseId phase)
{
    double vmin = 0.0, vmax = 0.0;
    get_min_max(samples, n, phase, &vmin, &vmax);
    return vmax - vmin;
}

/* -------------------------------------------------------------------------
 * DC offset = arithmetic mean of the voltage samples.
 * For a clean AC signal this should be very close to zero; a non-zero
 * result indicates DC superimposed on the waveform.
 * ------------------------------------------------------------------------- */
double compute_dc_offset(const WaveformSample *samples, size_t n, PhaseId phase)
{
    if (samples == NULL || n == 0) return 0.0;

    double sum = 0.0;
    const WaveformSample *end = samples + n;
    for (const WaveformSample *p = samples; p < end; ++p) {
        sum += sample_voltage(p, phase);
    }
    return sum / (double)n;
}

/* -------------------------------------------------------------------------
 * Population variance, two-pass algorithm:
 *
 *   mean   = (1/n) * sum(v)
 *   var    = (1/n) * sum( (v - mean)^2 )
 *
 * Two passes are used intentionally: the single-pass "sum of squares minus
 * square of sum" formulation is numerically unstable for data whose mean
 * is large relative to its spread (catastrophic cancellation). For power-
 * quality signals whose voltages swing to +/-325 V this matters.
 * ------------------------------------------------------------------------- */
double compute_variance(const WaveformSample *samples, size_t n, PhaseId phase)
{
    if (samples == NULL || n == 0) return 0.0;

    double mean = compute_dc_offset(samples, n, phase);

    double sum_sq_dev = 0.0;
    const WaveformSample *end = samples + n;
    for (const WaveformSample *p = samples; p < end; ++p) {
        double dev = sample_voltage(p, phase) - mean;
        sum_sq_dev += dev * dev;
    }
    return sum_sq_dev / (double)n;
}

/* ------------------------------------------------------------------------- */
double compute_std_dev(const WaveformSample *samples, size_t n, PhaseId phase)
{
    return sqrt(compute_variance(samples, n, phase));
}

/* -------------------------------------------------------------------------
 * Count samples whose absolute voltage meets or exceeds the clipping
 * threshold. We use >= (not >) because the sensor saturates AT the
 * threshold, not above it.
 * ------------------------------------------------------------------------- */
size_t count_clipping(const WaveformSample *samples, size_t n, PhaseId phase)
{
    if (samples == NULL || n == 0) return 0;

    size_t count = 0;
    const WaveformSample *end = samples + n;
    for (const WaveformSample *p = samples; p < end; ++p) {
        if (fabs(sample_voltage(p, phase)) >= CLIPPING_THRESHOLD) {
            ++count;
        }
    }
    return count;
}

/* -------------------------------------------------------------------------
 * Single-pass min/max. Writes results through out-parameters so a single
 * traversal produces both values
 * ------------------------------------------------------------------------- */
void get_min_max(const WaveformSample *samples, size_t n, PhaseId phase,
                 double *out_min, double *out_max)
{
    if (out_min == NULL || out_max == NULL) return;
    if (samples == NULL || n == 0) {
        *out_min = 0.0;
        *out_max = 0.0;
        return;
    }

    double vmin = sample_voltage(samples, phase);
    double vmax = vmin;
    const WaveformSample *end = samples + n;
    for (const WaveformSample *p = samples + 1; p < end; ++p) {
        double v = sample_voltage(p, phase);
        if (v < vmin) vmin = v;
        if (v > vmax) vmax = v;
    }
    *out_min = vmin;
    *out_max = vmax;
}

/* -------------------------------------------------------------------------
 * Tolerance check: RMS must lie within NOMINAL +/- RMS_TOLERANCE_PERCENT %.
 * Returns 1 (true) if compliant, 0 otherwise.
 * ------------------------------------------------------------------------- */
int check_tolerance(double rms)
{
    double margin = NOMINAL_RMS_VOLTAGE * (RMS_TOLERANCE_PERCENT / 100.0);
    double lower  = NOMINAL_RMS_VOLTAGE - margin;
    double upper  = NOMINAL_RMS_VOLTAGE + margin;
    return (rms >= lower && rms <= upper) ? 1 : 0;
}

/* -------------------------------------------------------------------------
 * Pack the analysis results into a bitwise status word. This is the
 * Distinction-level "bitwise status flags" extension; each concern gets
 * one bit so the phase's overall state can be tested with a single &.
 *
 * Example usage:
 *   if (a->status_flags & FLAG_CLIPPING) { ... }
 * ------------------------------------------------------------------------- */
uint8_t compute_status_flags(const PhaseAnalysis *a)
{
    if (a == NULL) return 0;
    uint8_t flags = 0;
    if (a->clipping_count > 0)                    flags |= FLAG_CLIPPING;
    if (!a->in_tolerance)                         flags |= FLAG_OUT_OF_TOLERANCE;
    if (fabs(a->dc_offset) > DC_OFFSET_THRESHOLD) flags |= FLAG_DC_OFFSET;
    return flags;
}

/* -------------------------------------------------------------------------
 * Top-level convenience: run every metric for one phase and return a
 * populated PhaseAnalysis by value. We intentionally return by value -
 * the struct is small (<100 bytes) and copying it keeps the ownership
 * story simple: no caller ever needs to free() the result.
 * ------------------------------------------------------------------------- */
PhaseAnalysis analyse_phase(const WaveformSample *samples, size_t n, PhaseId phase)
{
    PhaseAnalysis a;
    a.rms          = compute_rms(samples, n, phase);
    a.peak_to_peak = compute_peak_to_peak(samples, n, phase);
    a.dc_offset    = compute_dc_offset(samples, n, phase);
    a.variance     = compute_variance(samples, n, phase);
    a.std_dev      = sqrt(a.variance);
    get_min_max(samples, n, phase, &a.min_voltage, &a.max_voltage);
    a.clipping_count = count_clipping(samples, n, phase);
    a.in_tolerance   = check_tolerance(a.rms);
    a.status_flags   = compute_status_flags(&a);
    return a;
}

/* -------------------------------------------------------------------------
 * Extract the voltage column for one phase into a new malloc'd array.
 * Used by the sorting extension. Caller must free() the returned pointer.
 *
 * On allocation failure returns NULL and the caller gets no partial state.
 * ------------------------------------------------------------------------- */
double *extract_phase_voltages(const WaveformSample *samples, size_t n, PhaseId phase)
{
    if (samples == NULL || n == 0) return NULL;

    double *out = (double *)malloc(n * sizeof(double));
    if (out == NULL) return NULL;

    double *dst = out;
    const WaveformSample *end = samples + n;
    for (const WaveformSample *p = samples; p < end; ++p, ++dst) {
        *dst = sample_voltage(p, phase);
    }
    return out;
}

/* -------------------------------------------------------------------------
 * Insertion sort, descending by absolute value, written with pointer
 * arithmetic from end to end. No array indexing anywhere in the function.
 *
 * Why insertion sort, not qsort?
 *   - The brief forbids qsort for this extension.
 *   - Insertion sort is in-place (zero extra allocations), stable, and
 *     trivial to implement correctly.
 *   - Complexity is O(n^2) worst-case. For n = 1000 that is ~5*10^5
 *     comparisons - instantaneous on any modern CPU.
 *   - For larger datasets we would switch to merge- or heap-sort.
 * ------------------------------------------------------------------------- */
void sort_voltages_by_magnitude(double *values, size_t n)
{
    if (values == NULL || n < 2) return;

    double *end = values + n;
    for (double *i = values + 1; i < end; ++i) {
        double key     = *i;
        double key_mag = fabs(key);

        /* Shift elements with smaller magnitude one slot right. */
        double *j = i;
        while (j > values && fabs(*(j - 1)) < key_mag) {
            *j = *(j - 1);
            --j;
        }
        *j = key;
    }
}
