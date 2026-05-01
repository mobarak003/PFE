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

/*
 * One row from the CSV. Fields are in the same order as the file header
 * which makes the parser trivial and keeps the struct easy to reason about.
 */
typedef struct {
    double timestamp;        /* seconds                                      */
    double phase_A_voltage;  /* volts                                        */
    double phase_B_voltage;  /* volts                                        */
    double phase_C_voltage;  /* volts                                        */
    double line_current;     /* amperes                                      */
    double frequency;        /* hertz                                        */
    double power_factor;     /* dimensionless, 0..1                          */
    double thd_percent;      /* %                                            */
} WaveformSample;

/* Selector for which phase a function should operate on. */
typedef enum {
    PHASE_A = 0,
    PHASE_B = 1,
    PHASE_C = 2
} PhaseId;

/* All metrics for a single phase. (Status flags will be added later.) */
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

#endif /* WAVEFORM_H */
