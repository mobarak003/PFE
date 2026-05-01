/*
 * io.h
 * -----------------------------------------------------------------------------
 * File I/O for the power-quality analyser.
 */

#ifndef IO_H
#define IO_H

#include <stddef.h>
#include "waveform.h"

#define MAX_SAMPLES 10000

/*
 * Load a CSV file into a newly allocated array of WaveformSample.
 *
 *   path       path to the CSV.
 *   out_count  written with the number of rows successfully parsed.
 *
 * Returns a malloc'd pointer on success (caller must free) or NULL on error.
 */
WaveformSample *load_csv(const char *path, size_t *out_count);

#endif /* IO_H */
