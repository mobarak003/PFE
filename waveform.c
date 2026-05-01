/*
 * waveform.c
 * -----------------------------------------------------------------------------
 * Implementation of signal analysis routines.
 */

#include "waveform.h"

#include <math.h>

static double sample_voltage(const WaveformSample *s, PhaseId phase)
{
    switch (phase) {
        case PHASE_A: return s->phase_A_voltage;
        case PHASE_B: return s->phase_B_voltage;
        case PHASE_C: return s->phase_C_voltage;
    }
    return 0.0;
}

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

double compute_peak_to_peak(const WaveformSample *samples, size_t n, PhaseId phase)
{
    double vmin = 0.0, vmax = 0.0;
    get_min_max(samples, n, phase, &vmin, &vmax);
    return vmax - vmin;
}

/* Population variance, two-pass algorithm:
 *
 *   mean = (1/n) * sum(v)
 *   var  = (1/n) * sum( (v - mean)^2 )
 *
 * Two passes are used intentionally. The single-pass "sum of squares
 * minus square of sum" formulation is numerically unstable when the
 * mean is large relative to the spread (catastrophic cancellation).
 * Mains voltages swing to +/- 325 V around an RMS of 230 V, so the
 * single-pass form gives garbage variance for clean sine inputs. */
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

double compute_std_dev(const WaveformSample *samples, size_t n, PhaseId phase)
{
    return sqrt(compute_variance(samples, n, phase));
}
