# Baselines

This directory contains redistributable BSD-3-Clause source for the two recent
published terminal-tree methods used by the quality comparison:

- `pdrev_author/`: PD-Rev / PD-II at the pinned revision documented in
  `PROVENANCE.md`;
- `mspd_mss_terminal/`: the 2023 MSPD/MSS author implementation with the
  disclosed terminal-only export adaptation.

Each source directory retains its upstream license. No precompiled executable
is committed. Build the reference executables with:

```sh
make -C baselines
```

`compat/omp.h` is a single-thread portability shim for systems without an
OpenMP runtime. The comparison translates every instance by a common offset
before invoking legacy 32-bit author code; Manhattan distances are unchanged.
The public Makefile selects C++14 because current Boost.Geometry releases no
longer accept C++11; the author sources require C++11 or newer, so this is a
toolchain compatibility choice rather than an algorithm change.

The frozen quality portfolio in `evaluation/baseline_portfolios.json` records
the complete nondominated union used by the public checker. It contains no
runtime measurements. This repository therefore makes no candidate-to-baseline
runtime ratio claim.
