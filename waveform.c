/*
 * waveform.c
 * -----------------------------------------------------------------------------
 * Implementation of signal analysis routines.
 */

#include "waveform.h"

#include <math.h>

/* RMS = sqrt( (1/n) * sum(v^2) )
 * Walked through a pointer rather than indexed.
 *
 * NOTE: the `phase` argument is currently ignored - we always read
 * phase_A_voltage. This will be generalised in the next iteration. */
double compute_rms(const WaveformSample *samples, size_t n, PhaseId phase)
{
    (void)phase;  /* unused for now */
    if (samples == NULL || n == 0) return 0.0;

    double sum_sq = 0.0;
    const WaveformSample *end = samples + n;
    for (const WaveformSample *p = samples; p < end; ++p) {
        double v = p->phase_A_voltage;
        sum_sq += v * v;
    }
    return sqrt(sum_sq / (double)n);
}
