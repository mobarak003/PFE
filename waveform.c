/*
 * waveform.c
 * -----------------------------------------------------------------------------
 * Implementation of signal analysis routines.
 */

#include "waveform.h"

#include <math.h>

/* Read the voltage for one phase from a single sample. We cannot offset
 * into the struct with pointer arithmetic - C does not guarantee struct
 * member offsets - so a switch is the safe choice. */
static double sample_voltage(const WaveformSample *s, PhaseId phase)
{
    switch (phase) {
        case PHASE_A: return s->phase_A_voltage;
        case PHASE_B: return s->phase_B_voltage;
        case PHASE_C: return s->phase_C_voltage;
    }
    return 0.0;
}

/* RMS = sqrt( (1/n) * sum(v^2) ), pointer-walked. */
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
