# Source and license audit

## Solver

`src/rcrst.cpp` is the final self-contained C++20 solver. It does not copy or
link author baseline source. Algorithmic influences and transferred ideas are
described in `docs/ALGORITHM.md` and include:

- classic Prim–Dijkstra tradeoff schedules;
- KRY/LAST shallow-light constructions;
- BRBC/MST height partitions;
- terminal-tree exchange and component reroot neighborhoods;
- exact labeled-tree enumeration through Prüfer codes at the small cutoff.

## Baselines

The public repository redistributes two author-code trees under their original
BSD-3-Clause licenses:

- `baselines/pdrev_author/`, revision
  `dd1de4cc1c8861a9c9788ee146d51aacf35b5c7c`;
- `baselines/mspd_mss_terminal/`, based on revision
  `1407a2605a13a21398f44c628965f0119efd7303`.

The MSPD/MSS terminal adaptation skips post-construction Steinerization and
exports the terminal parent array. The single-thread OpenMP header shim and
C++14 selection are portability-only build choices. Complete provenance and
parameter grids are recorded in `baselines/PROVENANCE.md` and
`baselines/BASELINES.md`.

SALT source is not redistributed. Its classic terminal-only contribution is
represented only in the validated frozen comparison artifact.

## Dependencies

- The solver uses the C++ standard library and header-only
  Boost.Multiprecision.
- Baseline source uses Boost.Geometry and retains its upstream license text.
- Python evaluation and result generation use only the standard library.

## Leakage audit

- source search finds no benchmark case IDs;
- the request `id` is ignored by solver logic;
- dispatch uses the mode, terminal count, and measured geometry features;
- no baseline portfolio or expected metric is compiled into the executable;
- the frozen reference is read only by independent evaluation scripts.
