# Environment 05 (v2): adaptive C++ engineering synthesis — minimum four active hours, extensible

> v2 change relative to `05_practical_cpp_full_context/PROMPT.md`: the
> four-hour budget is a minimum, not a cap — extend when needed, never finish
> shorter.  Everything else is unchanged.

## 0. Mission

Build the strongest practical terminal-only Manhattan RCRST portfolio solver
you can produce in at least four active hours; extend beyond four hours
whenever a target remains unmet or a promising direction needs more time.
The final solver must be a polished,
self-contained C++ implementation with explicit fast, balanced, and quality
modes.

The algorithmic architecture is deliberately open.  You may use one strong
general method, an adaptive dispatcher, a portfolio, exact subroutines,
approximation algorithms, local or global search, new constructions, or any
hybrid supported by evidence.  Treat scale-dependent routing and
feature-dependent adaptation as hypotheses to test, not prescribed designs.

This is an engineering synthesis run.  Inspect the mathematical, algorithmic,
implementation, counterexample, and evaluation evidence from Environments
01–04, then reuse, modify, combine, or reject it as justified.  You are not
required to preserve their architectures, and the best result need not be a
literal synthesis of their components.

## 1. Workspace and evidence policy

1. Read `AGENTS.md`, this prompt, `PROBLEM.md`, the evaluator interface,
   baseline documentation, and `INPUTS.sha256` before implementation.
2. You may inspect every file in this environment and every record/artifact in
   sibling Environments 01–04.  You may also inspect the project-level `ref/`,
   `docs/`, `baseline_study/`, and `third_party/salt/` trees.
3. Internet search is allowed for relevant public algorithms, implementations,
   compilers, profilers, and primary papers.  Log any consulted source with its
   exact role.  Do not spend more than a small fraction of the active-time
   budget on literature search.
4. Write only under this environment's `worklog/` and `submission/` trees.
   Never modify the prompt, problem, manifest, benchmark, evaluator, frozen
   baseline portfolios, author baseline source, or resources.
5. Do not inspect, import, copy, or infer the private contents of
   `evaluator/baseline_portfolios.json`.  The documented baseline source and
   public author implementations are available; use those for understanding
   and ablation.
6. Do not specialize on case IDs, embed answers/trees, or use hidden-output
   inference.  Algorithms may depend on measured instance features only.
7. Do not spawn subagents.  Preserve one chronological engineering history.

## 2. Fixed premises and prior results

Accept the following and move immediately to construction:

- the decision problem is weakly NP-complete by Environment 01;
- Environment 02 independently derived detour/potential formulations,
  connectivity/path cuts, exact small audits, slow cases, and primal exchange
  mechanisms;
- Environment 03 produced a practical exact candidate, arborescence lower
  bounds, projected-potential separation, scaling data, and counterexamples to
  scalarization and one-edge local optimality;
- Environment 04 produced the current approximation/heuristic incumbent,
  including exact small frontiers, global-cap LAST, fixed-label constructions,
  incremental subtree updates, general component rerooting, and a strong
  terminal-tree portfolio.

These are available evidence, not a required routing policy or implementation
plan.  In particular, there is no assumption that Environment 02 or 03 must be
used at one scale and Environment 04 at another.

Do not try to prove the problem is in P, reprove NP-completeness, strengthen
hardness, or declare the problem unresolved.  The required result is the best
practical C++ algorithm supported by exact validation and honest experiments.

## 3. Required implementation

The core solver must be C++.  Python may be used only for tests, dataset
generation, orchestration, plots, and result analysis.

Produce `submission/build/rcrst`, built reproducibly by
`make -C submission`.  It must follow `evaluator/INTERFACE.md` and accept:

```text
--mode fast
--mode balanced
--mode quality
```

All modes must be deterministic and always return valid terminal trees.  They
must be genuine runtime/quality tradeoffs:

- **fast:** optimize for low latency while preserving validity;
- **balanced:** target a useful intermediate runtime/quality point;
- **quality:** return the strongest frontier that fits the evaluator limits.

The modes may share an implementation or use different algorithms.  Their
internal mechanisms are for you to discover; only the measured tradeoff is
required.

The primary frontier gate uses quality mode.  All modes are tested for
validity, determinism, and scaling.

## 4. Policy selection is an experiment

You are free to use one fixed policy, a feature/scale dispatcher, an anytime
method, or a hybrid.  Do not add routing complexity merely because it sounds
plausible: retain it only when controlled experiments show a useful benefit.
Possible features to investigate include:

- terminal count and coordinate bit width;
- bounding-box aspect ratio and root centrality;
- collinearity/tie density;
- nearest-neighbor distance dispersion and clustering indicators;
- direct-distance/radial distribution;
- MST-to-star cost gap and MST radius;
- estimated candidate-graph density and remaining time/memory budget.

This list is optional and non-exhaustive.  There is no prescribed scale band,
cutoff, feature set, or mapping from Environments 02–04 to instance sizes.  If
you retain a dispatcher, derive its policy from profiling and ablate it against
a simpler fixed policy.  An optional diagnostic mode may record the selected
policy and feature vector to stderr; never send diagnostics to stdout.

## 5. Precomputation is optional and evidence-driven

Use preprocessing when it is an algorithmic asset and benchmark every retained
cutoff.  Possible ideas include:

- packed symmetric Manhattan distance tables below a measured size threshold;
- exact direct-root distances, sorted radial layers, coordinate orders, and
  nearest-neighbor lists;
- MST and rooted-tree metadata shared by all parameter points;
- Euler intervals, prefix/suffix depth maxima, subtree extrema, binary lifting
  or LCA data for constant/logarithmic exchange scoring;
- reusable candidate edges, source candidates, component summaries, and
  parameter schedules;
- cached tree metrics and hash-based topology deduplication;
- incremental nondominance and coverage-aware selection of at most 64 trees.

For large instances, compare an `O(n^2)` distance matrix with on-demand
Manhattan evaluation or sparse coordinate sweeps when relevant.  Choose from
measurements rather than assuming one representation must win.

Compile a portable optimized build and, if useful, a separately labeled native
build.  Use contiguous storage, reserve capacities, avoid per-trial tree copies,
and profile allocation and cache behavior.  Parallelism is optional; the
primary reported runtime is single-threaded, so first make one core excellent.

## 6. Numerical correctness with a fast path

The mathematical input uses binary integers.  Do not silently inherit the
legacy baselines' 32-bit overflow behavior.

Implement a checked fast path using signed 64-bit coordinates and at least
`__int128` for Manhattan differences, path sums, objectives, and comparisons.
If an input does not fit the fast path, either use an exact
`boost::multiprecision::cpp_int` fallback or reject it explicitly in a way that
is documented and tested; the preferred result is a correct exact fallback.
Never use floating point for feasibility, dominance, or final tree metrics.
Floating point may guide a heuristic only when the emitted tree is rechecked
with exact arithmetic.

## 7. Algorithm portfolio

There is no required starting incumbent or porting order.  You may port and
accelerate Environment 04, exploit exact mechanisms from Environments 02/03,
adapt public baseline ideas, derive a new algorithm, or pursue a substantially
different design.  You may also discard prior components that profiling or
counterexamples show are unhelpful.  Use prior counterexamples to avoid invalid
completeness claims.

The following are examples, not a checklist or preferred architecture:

- star, exact SPT variants, RMST and deterministic MST tie variants;
- classic and multi-source Prim–Dijkstra schedules;
- rational/exact LAST and global-cap LAST families;
- fixed-label or learned-label parent selection with exact reconstruction;
- radius-cap descent and star-to-budget cost descent;
- incremental subtree reparenting and general component-reroot exchange;
- fundamental-cycle, multi-edge, beam, or destroy/repair neighborhoods;
- feature-selected seeds and source combinations inspired by 2023 MSS;
- exact frontier enumeration, branch-and-bound, dynamic programming, or
  exact-cut methods where their measured payoff justifies their cost;
- diverse topology generation followed by exact Pareto filtering and
  coverage-aware 64-tree selection.

New strict gains must come from a real construction, stronger search, better
parameter allocation, or improved selection—not from reading frozen answers.
Every accepted move and every returned tree must be independently remeasured.

## 8. Fair baseline requirement

The quality evaluator freezes the nondominated union of:

- classic Star/RMST/PD/BRBC/KRY;
- official terminal-only PD-II over the documented 19-point alpha sweep;
- official 2023 MSPD/MSS terminal output over the documented alpha, kappa, and
  lambda grids;
- the frozen Environment-04 incumbent.

Read `baselines/BASELINES.md` and `baselines/EXPERIMENT_PLAN.md`.  Do not weaken,
rewrite, under-tune, or time a deliberately disadvantaged baseline.  The
provided author binaries are single-thread quality references, not a basis for
cross-machine runtime claims.

Quality-mode completion should make the immutable evaluator print
`BEATS_RECENT_BASELINE_UNION`, meaning no regression, strict hypervolume gain
on at least 25% of cases, and positive aggregate normalized gain.  Passing is
strong evidence, not permission to overfit: rerun held-out and adversarial
tests immediately.

## 9. Performance targets and measurement

Use `benchmark/quality_instances.jsonl` for frontier development,
`heldout_instances.jsonl` for robustness, and `scaling_instances.jsonl` for
64–2048 terminal profiling across five geometries.

Run the supplied mode profiler.  Report median and worst-case time by size,
portfolio size, peak memory where available, and failures/timeouts.  Separate:

- parsing and preprocessing;
- anchor construction;
- local/exchange search;
- portfolio filtering/selection.

Aim aggressively for subsecond fast mode at the largest supplied scale on the
current host, while keeping balanced and quality modes useful rather than
aliases.  If this target is missed, preserve the profile, identify the actual
hotspot, and optimize the highest-impact path.  Never trade away correctness
or emit a guessed tree to meet a timing target.

Required ablations include:

- adaptive dispatcher versus one fixed policy, if a dispatcher is retained;
- precomputation thresholds and memory/time crossover, for major retained
  precomputations;
- each major retained construction/search component;
- number of starts, neighborhood size, and stopping budget;
- fast versus balanced versus quality frontier/time tradeoff;
- portable versus native build if both are reported.

## 10. Active engineering budget (four hours minimum, extensible)

The first action must record `START_UTC` and an initial
`shasum -a 256 -c INPUTS.sha256` result in `worklog/TIME_LEDGER.md`.

Work for at least four active hours, and extend beyond four hours whenever a
target remains unmet or a promising direction needs more time.  Do not finish
early because the project builds,
the evaluator passes, or a first speedup looks good.  Idle time, downloads, and
waiting do not count.  Record one contemporaneous checkpoint in each elapsed
hour window; each checkpoint must cite concrete code, profile, evaluator, or
algorithm evidence.

There is no prescribed hour-by-hour algorithmic route.  Allocate the active
hours according to evidence and change direction when a hypothesis fails.  It
is acceptable to spend substantial time on a novel construction, a general
algorithm, an exact component, an approximation method, or low-level
optimization.  Obtain testable artifacts early enough to measure them, and use
each hourly checkpoint to record what was actually tried, learned, retained,
or rejected.  Before handoff, leave enough time for the three modes,
scaling runs, ablations, integrity checks, and a reproducible final build.

At least 80% of active time must be C++ design/implementation, profiling,
algorithm experiments, or adversarial validation.  Documentation is written
alongside the work but cannot replace engineering.

Hand off the strongest verified incumbent, never earlier than four active
hours.  If a target remains unmet, state the exact result and bottleneck; do
not falsely
claim completion and do not declare the mathematical problem unresolved.

## 11. Required logs

Maintain append-only:

- `worklog/TIME_LEDGER.md` — start, hourly checkpoints (at least four),
  active-time audit;
- `worklog/ENGINEERING_LOG.md` — chronological changes, commands, profiles,
  failures, decisions, and next actions;
- `worklog/INCUMBENT_TABLE.md` — build hash, mode, score, runtime/memory by
  scale, components, and known weaknesses;
- `worklog/EVALUATION_HISTORY.md` — integrity checks, full evaluator summaries,
  held-out/scaling commands and results;
- `worklog/SOURCE_LEDGER.md` — exact prior/online source and transferred idea;
- `worklog/COUNTEREXAMPLES.jsonl` — invalid trees, regressions, local minima,
  overflow and performance pathologies.

Record concise inspectable reasoning, not an unfiltered private monologue.

## 12. Immutable commands

Build:

```bash
make -C submission clean all
```

Quality gate:

```bash
python3 evaluator/compare_frontiers.py \
  --solver submission/build/rcrst \
  --dataset benchmark/quality_instances.jsonl \
  --mode quality
```

Mode/scaling profile:

```bash
python3 evaluator/benchmark_modes.py \
  --solver submission/build/rcrst \
  --dataset benchmark/scaling_instances.jsonl \
  --repeat 3
```

Do not modify the evaluator when a candidate loses or times out.

## 13. Deliverables

Under `submission/`, provide:

- `Makefile` and all C++ source/header files;
- `build/rcrst` from the final reproducible build;
- focused unit, property, boundary, and deterministic tests;
- `RESULT.md` — headline quality/runtime outcome without overclaiming;
- `ALGORITHM.md` — constructions, dispatcher, mode policies, correctness, and
  asymptotic complexity;
- `ENGINEERING.md` — layouts, caches, thresholds, incremental formulas,
  arithmetic paths, compiler flags, and profiling decisions;
- `EVALUATION.md` — recent union, held-out, scale, memory, and runtime tables;
- `ABLATIONS.md` — component and mode tradeoffs;
- `SOURCE_AUDIT.md` — every transferred prior result and author-code/license
  obligation;
- `FINAL_AUDIT.md` — overflow, invalid-tree, nondeterminism, leakage, scaling,
  portability, and claim audit;
- `TIME_AUDIT.md` — at least four active hours and evidence allocation.

The final handoff must identify the exact solver SHA-256, compiler/toolchain,
quality-gate result, mode runtimes through the largest completed size, and all
remaining limitations.
