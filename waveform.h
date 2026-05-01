/*
 * waveform.h
 * -----------------------------------------------------------------------------
 * Power Quality Waveform Analyser - analysis module header.
 *
 * Declares:
 *   - WaveformSample   : one row of the CSV dataset
 *   - PhaseAnalysis    : the set of metrics computed for a single phase
 *   - PhaseId          : an enum identifying which phase to analyse
 *   - Bitwise status flag macros (FLAG_*)
 *   - All core analysis function prototypes
 *
 * All analysis functions take a pointer + length, not a global. This is
 * deliberate: it keeps the module reusable and testable, and forces
 * pointer-based access throughout.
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
/* Bitwise status flags (packed into PhaseAnalysis.status_flags, a uint8_t)  */
/*                                                                           */
/*   bit 0 - clipping detected on this phase                                 */
/*   bit 1 - RMS outside +/- 10 % tolerance                                  */
/*   bit 2 - significant DC offset present                                   */
/*   bits 3..7 - reserved for future use                                     */
/* ------------------------------------------------------------------------- */
#define FLAG_CLIPPING          0x01u
#define FLAG_OUT_OF_TOLERANCE  0x02u
#define FLAG_DC_OFFSET         0x04u

/* ------------------------------------------------------------------------- */
/* Data types                                                                */
/* ------------------------------------------------------------------------- */

/*
 * One row from the CSV. Fields are in the same order as the file header
 * which makes the parser trivial and keeps the struct easy to reason about.
 */
typedef struct {
    double timestamp;        /* seconds, starts at 0.0, step 0.0002         */
    double phase_A_voltage;  /* volts                                        */
    double phase_B_voltage;  /* volts                                        */
    double phase_C_voltage;  /* volts                                        */
    double line_current;     /* amperes                                      */
    double frequency;        /* hertz                                        */
    double power_factor;     /* dimensionless, 0..1                          */
    double thd_percent;      /* %                                            */
} WaveformSample;

/*
 * Selector for which phase a function should operate on. Using an enum
 * keeps the call sites readable: compute_rms(samples, n, PHASE_A).
 */
typedef enum {
    PHASE_A = 0,
    PHASE_B = 1,
    PHASE_C = 2
} PhaseId;

/*
 * All metrics for a single phase, produced by analyse_phase().
 */
typedef struct {
    double  rms;
    double  peak_to_peak;
    double  dc_offset;         /* mean voltage                               */
    double  variance;          /* population variance, V^2                   */
    double  std_dev;           /* sqrt(variance), V                          */
    double  min_voltage;
    double  max_voltage;
    size_t  clipping_count;    /* number of samples with |v| >= threshold    */
    int     in_tolerance;      /* 1 if RMS within +/- 10%, 0 otherwise       */
    uint8_t status_flags;      /* bitwise combination of FLAG_* macros       */
} PhaseAnalysis;

/* ------------------------------------------------------------------------- */
/* Core analysis - primitives                                                */
/* ------------------------------------------------------------------------- */

double  compute_rms          (const WaveformSample *samples, size_t n, PhaseId phase);
double  compute_peak_to_peak (const WaveformSample *samples, size_t n, PhaseId phase);
double  compute_dc_offset    (const WaveformSample *samples, size_t n, PhaseId phase);
double  compute_variance     (const WaveformSample *samples, size_t n, PhaseId phase);
double  compute_std_dev      (const WaveformSample *samples, size_t n, PhaseId phase);
size_t  count_clipping       (const WaveformSample *samples, size_t n, PhaseId phase);

void    get_min_max          (const WaveformSample *samples, size_t n, PhaseId phase,
                              double *out_min, double *out_max);

int     check_tolerance      (double rms);             /* returns 1/0 */

uint8_t compute_status_flags (const PhaseAnalysis *analysis);

/* ------------------------------------------------------------------------- */
/* High-level wrapper: run every analysis for one phase                      */
/* ------------------------------------------------------------------------- */
PhaseAnalysis analyse_phase  (const WaveformSample *samples, size_t n, PhaseId phase);

/* ------------------------------------------------------------------------- */
/* Distinction extensions                                                    */
/* ------------------------------------------------------------------------- */

/*
 * Extract the voltage column for one phase into a freshly allocated array.
 * Caller owns the returned pointer and must free() it.
 * Returns NULL on allocation failure or when n == 0.
 */
double *extract_phase_voltages(const WaveformSample *samples, size_t n, PhaseId phase);

/*
 * Pointer-based insertion sort. Orders the given array in-place, descending
 * by absolute value. Chosen over qsort because the brief requires us to
 * implement sorting ourselves; see logbook for the trade-off discussion.
 */
void sort_voltages_by_magnitude(double *values, size_t n);

#endif /* WAVEFORM_H */
