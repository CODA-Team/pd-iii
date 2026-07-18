# Baseline provenance

## PD-II / PD-Rev

- Paper: C. J. Alpert et al., *Prim-Dijkstra Revisited: Achieving Superior
  Timing-driven Routing Trees*, ISPD 2018.
- Official repository: <https://github.com/The-OpenROAD-Project/PD-Rev>
- Frozen revision: `dd1de4cc1c8861a9c9788ee146d51aacf35b5c7c`
- Revision date: 2021-06-09T03:09:14Z.
- Repository status: archived by its owner on 2021-06-12.
- License: BSD-3-Clause.
- Local frozen source: `pdrev_author/`.
- Author-documented terminal-only invocation: `-bu 1` enables PD-II and
  `-hv` remains off.  Enabling `-hv 1` invokes HVW/DAS Steinerization and is
  outside the primary RCRST comparison.

## Multi-Source PD / MSS

- Paper: A. B. Kahng, S. Thumathy, and M. Woo, *An Effective Cost-Skew
  Tradeoff Heuristic for VLSI Global Routing*, ISQED 2023.
- Official repository:
  <https://github.com/TILOS-AI-Institute/Multi-Source-Prim-Dijkstra>
- Frozen revision: `1407a2605a13a21398f44c628965f0119efd7303`.
- Revision date: 2023-12-26T20:49:06Z.
- License: BSD-3-Clause.
- Local terminal-export source: `mspd_mss_terminal/`, copied from the
  repository's `src/PDRev/MSS` implementation with the exact compatibility
  changes documented in `BASELINES.md`.
- The author pipeline calls HVW/DAS after the multi-source PD spanning-tree
  phase.  The primary RCRST baseline must export the terminal tree immediately
  before that call.  The local source contains this disclosed adaptation; it
  is not a reimplementation.

## Existing classic union

The classic terminal-only Star, RMST, PD, BRBC, and KRY parent arrays were
generated from a separately pinned SALT snapshot (revision
`99f35e51c773c83877ed66d61c845bea24b19b3d`) outside this release and were
independently remeasured before inclusion in the frozen union.  The SALT
source itself is not distributed here.  SALT/FLUTE output with Steiner
vertices remains outside the primary RCRST table.
