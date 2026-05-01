/*
 * io.h
 * -----------------------------------------------------------------------------
 * File I/O for the power-quality analyser.
 *
 *   load_csv         - parse a CSV into a heap-allocated array of WaveformSample
 *   write_report     - render the analysis to a plain-text results file
 *   process_file     - load -> analyse -> write, single file
 *   process_directory- Distinction extension: batch-process every .csv in a dir
 */

#ifndef IO_H
#define IO_H

#include <stddef.h>
#include "waveform.h"

/*
 * Load a CSV file into a newly allocated array of WaveformSample.
 *
 *   path       absolute or relative path to the CSV.
 *   out_count  written with the number of rows successfully parsed.
 *
 * Returns a malloc'd pointer on success (caller must free) or NULL on
 * any error. All error paths emit a diagnostic to stderr and free any
 * intermediate allocations before returning.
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

/*
 * Batch mode : scan dir_path for *.csv files
 * and run process_file() on each. For an input  foo.csv  the output is
 * written alongside it as  foo_results.txt.
 *
 * Returns 0 if every file processed successfully, non-zero otherwise.
 */
int process_directory(const char *dir_path);

#endif /* IO_H */
