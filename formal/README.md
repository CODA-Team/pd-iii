# Lean formalization

This directory intentionally exposes only the completed, `sorry`-free part of
the formal development:

- `Rcrst/Basic.lean`: metric and rooted-tree definitions, plus the elementary
  lower bounds;
- `Rcrst/Parity.lean`: the Manhattan parity lemma;
- `Rcrst/Gcd.lean`: the length-lattice divisibility lemma.

The approximation theorem, lower-bound construction, and NP-completeness
reduction are not included here because their Lean proofs are incomplete.
Accordingly, this repository does **not** claim that its main results are
formally verified. These files are provided as a completed-proof source
snapshot and are not part of the repository's required build or experiment
workflow.
