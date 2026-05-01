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

int check_tolerance(double rms)
{
    double margin = NOMINAL_RMS_VOLTAGE * (RMS_TOLERANCE_PERCENT / 100.0);
    double lower  = NOMINAL_RMS_VOLTAGE - margin;
    double upper  = NOMINAL_RMS_VOLTAGE + margin;
    return (rms >= lower && rms <= upper) ? 1 : 0;
}

/* Pack the analysis into a bitwise status word. Each concern gets one
 * bit so the phase's overall state can be tested with a single &. */
uint8_t compute_status_flags(const PhaseAnalysis *a)
{
    if (a == NULL) return 0;
    uint8_t flags = 0;
    if (a->clipping_count > 0)                    flags |= FLAG_CLIPPING;
    if (!a->in_tolerance)                         flags |= FLAG_OUT_OF_TOLERANCE;
    if (fabs(a->dc_offset) > DC_OFFSET_THRESHOLD) flags |= FLAG_DC_OFFSET;
    return flags;
}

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
