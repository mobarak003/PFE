# Power Quality Waveform Analyser

A command-line C program that reads three-phase power-quality log data
from a CSV file, computes voltage metrics per phase (RMS, peak-to-peak,
DC offset, variance, standard deviation, min/max, clipping count),
checks tolerance compliance against a 230 V nominal, packs the results
into bitwise status flags, and writes a plain-text report.

**Repository:** <https://github.com/mobarak003/PFE>

**Author:** Mbarak Alajami
**Language / standard:** C (ISO C99)
**Build:** GCC with `-Wall -Wextra -Wpedantic`, or via CMake 3.10+.

## Project structure

```
.
├── CMakeLists.txt        Build configuration (CMake)
├── main.c                Entry point - argument parsing only
├── waveform.h            WaveformSample, PhaseAnalysis, FLAG_* macros
├── waveform.c            All signal-analysis functions (pointer-based)
├── io.h                  CSV loader and report writer prototypes
├── io.c                  File I/O, error handling, batch helper
├── tests/                Test fixture CSVs (referenced by the logbook)
├── test_outputs/         Captured report outputs from the test fixtures
├── README.md             This file
└── .gitignore
```

## Features

- Three-phase RMS, peak-to-peak, DC offset, population variance,
  standard deviation, min/max, and clipping count.
- Tolerance check against 230 V +/- 10 %.
- Bitwise status flags packed into a `uint8_t`
  (clipping / out-of-tolerance / DC-offset bits).
- Per-phase "top N samples by magnitude" via a hand-written, pointer-based
  insertion sort (no `qsort`).
- Single-file mode and batch directory mode (`--batch <dir>`).
- Defensive CSV loader: handles missing files, empty files, header-only
  files, malformed rows (warning + skip), and allocation failure.

## Build

### With GCC (Linux/macOS or MinGW on Windows)

```bash
gcc -std=c99 -Wall -Wextra -Wpedantic -o analyser main.c waveform.c io.c -lm
```

### With CMake

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

The resulting binary is `analyser` (or `analyser.exe` on Windows).

### In CLion

Open the project folder. CLion will pick up `CMakeLists.txt` automatically.
Build with `Ctrl+F9`, run with `Shift+F10`. To pass an input file:
`Run` → `Edit Configurations...` → set `Program arguments` to the CSV
path and `Working directory` to the folder containing it.

## Usage

```
analyser <input.csv>             Analyse one file, write to results.txt
analyser <input.csv> <output>    Analyse one file, write to <output>
analyser --batch <directory>     Process every .csv in <directory>
analyser --help                  Show usage
```

For a single file, the output is a plain-text report containing one
section per phase (with the bitwise status flags rendered as both
binary and hex), a summary section, and a verdict line.

For batch mode, each `foo.csv` in the directory produces a sibling
`foo_results.txt`.

## Testing

The `tests/` directory contains the CSV fixtures referenced by the
development logbook (sections 5, 6 and 7). To reproduce a single test:

```bash
./analyser tests/test_02_rms_sine.csv test_02_out.txt
diff test_02_out.txt test_outputs/test_02_rms_sine_out.txt
```

To re-run every fixture in batch mode:

```bash
./analyser --batch tests
```

The expected report contents for each fixture are stored in
`test_outputs/`.

## Documentation

The full design rationale, module breakdown, function descriptions,
test strategy, and version-control history are in
`Development_Logbook.docx` (submitted alongside this repository).
