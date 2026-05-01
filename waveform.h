/*
 * waveform.h
 * -----------------------------------------------------------------------------
 * Power Quality Waveform Analyser - analysis module header.
 *
 * Declares the data types used throughout the project: the WaveformSample
 * record (one row of the CSV), the PhaseId enum (which phase we are
 * looking at), and the PhaseAnalysis struct (the bundle of metrics
 * produced for a single phase).
 */

#ifndef WAVEFORM_H
#define WAVEFORM_H

#include <stddef.h>
#include <stdint.h>

/* ------------------------------------------------------------------------- */
/* Power-quality constants                                                   */
/* ------------------------------------------------------------------------- */
#define NOMINAL_RMS_VOLTAGE    230.0    /* V, nominal line voltage           */
#define RMS_TOLERANCE_PERCENT   10.0    /* +/- 10 % of nominal               */
#define CLIPPING_THRESHOLD     324.9    /* V, sensor hard-limit              */
#define DC_OFFSET_THRESHOLD      1.0    /* V, |mean| above this is flagged   */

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

double compute_rms(const WaveformSample *samples, size_t n, PhaseId phase);

#endif /* WAVEFORM_H */
