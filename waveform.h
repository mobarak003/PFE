/*
 * waveform.h
 * -----------------------------------------------------------------------------
 * Power Quality Waveform Analyser - analysis module header.
 */

#ifndef WAVEFORM_H
#define WAVEFORM_H

#include <stddef.h>
#include <stdint.h>

/* ------------------------------------------------------------------------- */
/* Power-quality constants                                                   */
/* ------------------------------------------------------------------------- */
#define NOMINAL_RMS_VOLTAGE    230.0
#define RMS_TOLERANCE_PERCENT   10.0
#define CLIPPING_THRESHOLD     324.9
#define DC_OFFSET_THRESHOLD      1.0

/* ------------------------------------------------------------------------- */
/* Data types                                                                */
/* ------------------------------------------------------------------------- */

typedef struct {
    double timestamp;
    double phase_A_voltage;
    double phase_B_voltage;
    double phase_C_voltage;
    double line_current;
    double frequency;
    double power_factor;
    double thd_percent;
} WaveformSample;

typedef enum {
    PHASE_A = 0,
    PHASE_B = 1,
    PHASE_C = 2
} PhaseId;

typedef struct {
    double  rms;
    double  peak_to_peak;
    double  dc_offset;
    double  variance;
    double  std_dev;
    double  min_voltage;
    double  max_voltage;
    size_t  clipping_count;
    int     in_tolerance;
} PhaseAnalysis;

/* ------------------------------------------------------------------------- */
/* Core analysis - primitives                                                */
/* ------------------------------------------------------------------------- */

double compute_rms          (const WaveformSample *samples, size_t n, PhaseId phase);
double compute_peak_to_peak (const WaveformSample *samples, size_t n, PhaseId phase);
double compute_dc_offset    (const WaveformSample *samples, size_t n, PhaseId phase);

void   get_min_max          (const WaveformSample *samples, size_t n, PhaseId phase,
                             double *out_min, double *out_max);

#endif /* WAVEFORM_H */
