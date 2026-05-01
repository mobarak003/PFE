/*
 * io.h
 * -----------------------------------------------------------------------------
 * File I/O for the power-quality analyser.
 *
 *   load_csv      - parse a CSV into a heap-allocated array of WaveformSample
 *   write_report  - render the analysis to a plain-text results file
 *   process_file  - load -> analyse -> write, single file
 */

#ifndef IO_H
#define IO_H

#include <stddef.h>
#include "waveform.h"

/*
 * Load a CSV file into a newly allocated array of WaveformSample.
 * Returns a malloc'd pointer on success (caller must free) or NULL on
 * any error. All error paths emit a diagnostic to stderr.
 */
WaveformSample *load_csv(const char *path, size_t *out_count);

/*
 * Write a full analysis report to path.
 * Returns 0 on success, non-zero on error.
 */
int write_report(const char         *path,
                 const char         *source_filename,
                 const WaveformSample *samples,
                 size_t              n,
                 const PhaseAnalysis *phase_a,
                 const PhaseAnalysis *phase_b,
                 const PhaseAnalysis *phase_c);

/*
 * Convenience: load the CSV at input_path, analyse all three phases, and
 * write a report to output_path. Handles all memory lifecycle.
 */
int process_file(const char *input_path, const char *output_path);

#endif /* IO_H */
