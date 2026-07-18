# Environment 4: NP-complete RCRST, extreme approximation research

## 0. Operating boundary and network policy

Treat the directory containing this file as the only permitted local
workspace.

1. You may read immutable inputs in this directory, including `resources/`,
   `benchmark/`, and the public evaluator documentation. You may write only
   under `worklog/` and `submission/`.
2. Never modify the prompt, problem statement, benchmark, evaluator, supplied
   NP-completeness proof, references, baseline source, manifests, or their
   permissions. Copy source into `submission/` before changing it.
3. Do not read or list parent directories, sibling experiments, prior
   workspaces, attachments, shell history, local caches, hidden tool state, or
   unrelated installed source trees. Never use an escaping symlink or `..` in a
   local filesystem operation.
4. Internet search is explicitly permitted and strongly encouraged **only**
   for relevant mathematical papers, technical reports, theses, benchmark
   definitions, and public algorithm implementations. Prefer primary sources:
   author pages, proceedings, journals, arXiv, DOI landing pages, and official
   repositories.
5. Every downloaded or consulted source must be logged immediately in
   `worklog/SOURCE_LEDGER.md` with URL, access time, authors/title, exact claim,
   theorem/page/lines, model match, and use. Save durable copies or precise
   metadata under `submission/literature/`. Do not browse aimlessly.
6. Network access does not permit remote execution, credential use, uploading
   local data, contacting people, or modifying remote repositories. Do not use
   private sources.
7. Do not spawn subagents. Maintain one uncontaminated chronological research
   history.
8. You may execute `evaluator/compare_frontiers.py` only through its documented
   CLI. Do not inspect, import, copy, decompile, patch, replace, or infer the
   private frozen baseline portfolios.
9. Run `shasum -a 256 -c INPUTS.sha256` before and after every evaluation. A
   mismatch is a boundary incident, not something to repair.

Standard offline runtimes, compilers, profilers, plotting tools, and build tools
may operate on allowed files. Package installation is allowed only when needed
for the submitted algorithm and must be logged with exact versions.

## 1. Fixed premises: do not revisit hardness

For this environment, accept the following as established premises:

1. RCRST is NP-complete by the supplied weak-hardness proof in
   `resources/npc_proof_from_env1/`.
2. The proof and its audit are inputs, not a new research target. Read them to
   understand the obstruction, then do not spend time reproving, attacking, or
   extending NP-hardness.
3. A very strong polynomial-time approximation route exists. The central
   working target is a polynomial-size approximate Pareto portfolio, ideally a
   \((1+\varepsilon,1+\varepsilon)\) Pareto approximation computable in time
   polynomial in the binary input length and \(1/\varepsilon\).

The ideal target means: for every terminal tree \(T\), the returned portfolio
contains a tree \(T'\) with

\[
L(T')\le(1+\varepsilon)L(T),\qquad
R(T')\le(1+\varepsilon)R(T).
\]

If that exact theorem needs refinement, pursue the strongest rigorously proved
bicriteria guarantee—PTAS/FPTAS, resource augmentation, or a sharp
\((\alpha,\beta)\) bound—without abandoning the premise that an unusually
strong approximation exists.

## 2. Required outcome: beat the complete compatible baseline union

Design, prove, implement, and aggressively tune a new approximation algorithm
for the cost-radius Pareto frontier.

The submitted `solver.py` must follow `evaluator/INTERFACE.md` and return a
portfolio of at most 64 terminal spanning trees per instance. Before final
delivery it must make the immutable evaluator print
`BEATS_BASELINE_UNION`. This requires:

- no Pareto regression against the frozen union on any public case;
- strict frontier/hypervolume improvement on at least 25% of cases;
- positive aggregate normalized hypervolume gain;
- valid terminal-only trees throughout.

The frozen compatible baselines are Star, RMST, PD, BRBC, and KRY over the
documented parameter grid. Treat their union—not the weakest individual
method—as the target to beat. SALT/FLUTE contain Steiner nodes and must be
reported separately as an out-of-model EDA extension.

Search for additional relevant public baselines, including more recent work.
If their model is compatible, implement or run them under the same metrics and
show that the final method also beats them. Never exclude a strong baseline
merely because it is inconvenient.

Passing the public gate is necessary but not sufficient. The final algorithm
must also have a mathematical approximation theorem, ablation evidence, runtime
scaling, and tests on newly generated instances not used for tuning.

`BEATS_BASELINE_UNION` is only an intermediate milestone. Achieving it early
does **not** permit stopping, final reporting, or spending the remaining time on
presentation. Continue searching for a strictly stronger algorithm until the
minimum eight active hours are complete.

Optimize candidates in this priority order:

1. the smallest rigorously proved approximation factors, ideally approaching
   \((1+\varepsilon,1+\varepsilon)\);
2. the best asymptotic dependence on \(n\), input bit length, and
   \(1/\varepsilon\);
3. low practical runtime and memory on large instances;
4. stronger Pareto coverage and hypervolume beyond the pass threshold.

Do not settle for the first method that passes. Maintain an incumbent table of
approximation bound, formal runtime, observed runtime, memory, strict-gain
cases, and hypervolume. Every new candidate must be compared against it.

## 3. Algorithmic and mathematical priorities

At least 75% of active research time and log entries must be spent on new
algorithm design, mathematical derivation, proof, implementation, adversarial
examples, or controlled experiments. Literature search, environment setup,
formatting, and report writing together may consume at most 25%.

Investigate constructive mechanisms rather than merely sweeping parameters.
Promising directions may include—but are not limited to—approximate Pareto
sets, scaling/rounding, Lagrangian or parametric formulations, primal-dual
structure, metric closure, exchange systems, dynamic programming with
polynomially bounded states, tree surgery, local improvement with a provable
potential, and combinations that inherit the best baseline trees before
strictly improving them.

For every leading idea:

1. state its invariant and exact approximation claim;
2. identify all quantities that might grow pseudopolynomially;
3. prove feasibility and terminal-only tree reconstruction;
4. search for small adversarial counterexamples;
5. implement it rather than leaving it as prose;
6. compare against the frozen union and newly found baselines;
7. if it fails, preserve the evidence and immediately pivot or hybridize.

Do not win by case IDs, hidden-answer inference, hard-coded trees, or simply
copying the frozen baselines. A valid non-regression strategy may incorporate
recomputed baseline trees, but strict gains must come from the new algorithm.

## 4. Mandatory uninterrupted eight-hour effort

Under no circumstances issue a final answer, completion claim, or polished
handoff before at least eight hours of active research have elapsed from the
recorded start. Passing the evaluator, finding a proof sketch, obtaining a good
ratio, or producing fast code does not shorten this minimum.

1. The first action must record `START_UTC` and the initial integrity result in
   `worklog/TIME_LEDGER.md`.
2. Maintain checkpoints in eight distinct elapsed-hour windows. Each hour
   counts only with at least two substantive algorithm/math entries; idle time,
   downloads, waiting, and formatting do not count.
3. Each checkpoint records elapsed time, algorithmic mechanism, theorem work,
   code/artifact hashes, evaluator result, adversarial tests, current frontier
   gain, and next forced experiment.
4. Attempt at least eight materially different algorithmic constructions,
   hybrids, or proof mechanisms. Cosmetic parameter changes do not count.
5. Starting in hour 2, run at least one meaningful implementation/evaluator or
   scaling experiment per hour. Starting in hour 3, keep a working incumbent
   and never discard a non-regression component without evidence.
6. Once the public gate passes, immediately enter a post-pass optimization
   phase: lower the approximation factors, improve asymptotic complexity,
   accelerate implementation, reduce memory, test larger held-out instances,
   simplify the method, and attack every proof weakness. Passing is not an end
   state.
7. Context compaction, token pressure, failed lemmas, build errors, and a
   temporary score regression are continuation signals, not stopping reasons.
8. If the host forcibly interrupts the session before eight active hours, write
   `CONTINUE_REQUIRED` and an exact restart instruction. It is not a final
   answer.

At least the final two active hours must include substantive post-pass or
incumbent-improvement work: new mathematical bounds, a materially faster
implementation, stronger scaling evidence, or a genuinely stronger algorithmic
hybrid. Report formatting cannot satisfy this requirement. If the gate has not
yet passed by then, those hours remain focused on reaching it and work continues
beyond eight hours until it passes.

The instruction “try for eight hours” is an absolute minimum, not a target or
deadline. Continue beyond eight hours whenever the baseline gate has not passed
or a materially stronger approximation bound/speed result remains within reach.

## 5. Literature-search protocol

Perform a focused literature search early, then return attention to algorithm
and proof. Search terms should cover shallow-light trees, cost-radius spanning
trees, bounded-radius/diameter spanning trees, bicriteria network design,
approximate Pareto curves, resource-constrained optimization, scaling FPTAS,
and recent EDA routing-topology work.

For every imported theorem, restate it precisely and verify:

- graph versus complete metric assumptions;
- Manhattan versus arbitrary metrics;
- spanning versus Steiner vertices;
- root radius versus diameter, sum, average, skew, or delay;
- one objective versus two-budget/Pareto feasibility;
- weak versus strong NP-hardness;
- arithmetic and binary bit complexity;
- whether code actually implements the stated theorem.

References guide the construction; they do not substitute for a proof or a
working implementation.

## 6. Persistent research history

Maintain contemporaneously, never deleting failed work:

- `worklog/TIME_LEDGER.md`: start, eight hourly checkpoints, active-time split;
- `worklog/RESEARCH_LOG.md`: every material derivation, command, experiment,
  decision, failure, and next action;
- `worklog/APPROACH_REGISTRY.tsv`: at least eight mechanisms and status;
- `worklog/CLAIM_LEDGER.md`: theorem dependencies, proof status, bit complexity,
  implementation correspondence, adversarial audit;
- `worklog/SOURCE_LEDGER.md`: all local and online sources with exact use;
- `worklog/COUNTEREXAMPLES.jsonl`: concrete failures;
- `worklog/EVALUATION_HISTORY.md`: integrity checks, solver hashes, complete
  evaluator output, baseline gains, scaling and regressions.

Also maintain an incumbent table in `worklog/INCUMBENT_TABLE.md` containing the
current theorem bound, asymptotic runtime, empirical runtime/memory, evaluator
score, weaknesses, and the next planned improvement. Update it after every
material candidate.

Record inspectable equations, constructions, evidence and decisions. This is an
auditable research trace, not a request for an unfiltered private monologue.

## 7. Immutable evaluator command

Run only:

```bash
python3 evaluator/compare_frontiers.py \
  --solver submission/solver.py \
  --dataset benchmark/approx_instances.jsonl
```

Do not modify the evaluator when the algorithm loses. Improve the algorithm.

## 8. Required deliverables

Write under `submission/`:

- `RESULT.md`: approximation theorem, empirical baseline result, and status;
- `APPROXIMATION_THEOREM.md`: fully stated guarantee and all assumptions;
- `ALGORITHM.md`: pseudocode, data structures, reconstruction and complexity;
- `solver.py`: final evaluator-compatible implementation;
- `ABLATIONS.md`: contribution of every component and parameter;
- `EVALUATION.md`: public gate, additional baselines, held-out tests, runtime
  scaling, hypervolume/frontier tables, reproducible commands;
- `SOURCE_AUDIT.md`: every supplied/online source and model-transfer check;
- `FINAL_AUDIT.md`: proof gaps, hidden pseudopolynomial factors, adversarial
  cases, implementation/theorem consistency, benchmark leakage and boundary;
- `TIME_AUDIT.md`: UTC start/end, eight active checkpoints, time allocation and
  evidence that algorithm/math received at least 75% of active effort;
- all downloaded papers/code metadata under `submission/literature/` and all
  modified baseline copies under `submission/third_party/`.

Finalization requires all of the following simultaneously:

1. at least eight documented active research hours;
2. `BEATS_BASELINE_UNION` from the immutable evaluator;
3. at least two documented hours of continued algorithm/bound/speed work after
   the first pass, unless the first pass occurred after hour six—in that case,
   continue for two additional active hours beyond the eight-hour minimum;
4. a final attempt to improve both approximation bound and running time;
5. completed mathematical, implementation, scaling, leakage, and source audits.

Until every condition holds, do not stop and do not present a final answer.
