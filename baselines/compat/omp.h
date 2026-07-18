#pragma once

/*
 * Single-thread portability shim for hosts without an OpenMP runtime.
 * The pinned PD-Rev/MSPD sources include <omp.h>, but make no active omp_*
 * API calls.  Compiling without -fopenmp makes the compiler ignore OpenMP
 * pragmas, so this header changes scheduling only, not tree construction.
 * It must not be used for multithreaded runtime claims.
 */
