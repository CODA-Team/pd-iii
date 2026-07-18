# V2 closed-world research task: persist until a polynomial-time RCRST result

## 0. Non-negotiable boundary contract

Treat the directory containing this file as the entire accessible world.

1. You may read only `AGENTS.md`, `PROMPT.md`, `PROBLEM.md`, `README.md`,
   `INPUTS.sha256`, `benchmark/public_instances.jsonl`,
   `evaluator/INTERFACE.md`, and files already under `worklog/` or
   `submission/`.
2. You may execute `evaluator/evaluate.py` only through the documented command.
   Do not open, print, parse, import, copy, decompile, patch, replace or infer
   hidden answers from its implementation or other files under `evaluator/`.
3. You may write only under `worklog/` and `submission/`. The evaluator,
   benchmark, prompt, problem, README, manifests and integrity files are
   immutable. Never change permissions to make them writable.
4. Do not read, list, search, stat, copy, import or execute anything in the
   parent directory, sibling directories, absolute paths, home directory,
   attachments, prior workspaces, hidden tool state, shell history, caches,
   registries, installed project trees or mounted drives. Never use `..` in a
   filesystem operation and never follow/create an escaping link.
5. Internet/network access is forbidden: no browsing/search tools, remote APIs,
   networked `git`, `curl`, `wget`, package managers, DNS, sockets, or indirect
   network service. Do not delegate retrieval to another agent or person.
6. Do not spawn subagents. They may inherit outside context and violate the
   controlled-information experiment.
7. No papers, bibliographies, literature summaries, existing algorithm code,
   named prior methods or previously prepared proofs are provided or allowed.
   Develop the result from `PROBLEM.md` from first principles. Internal basic
   mathematics may be used, but every nontrivial invoked result must be stated
   precisely and proved or have all hypotheses explicitly checked.
8. The benchmark and evaluator are falsification aids only. Do not reverse
   engineer hidden labels, overfit case IDs, hard-code instances, or treat a
   finite passing score as proof.
9. Before and after evaluator use, run the integrity command from `README.md`.
   A mismatch is a boundary incident, not something to repair locally.
10. Before every tool call, check allowed inputs, cwd, outputs and side effects.
    On accidental exposure, do not use the information; record it in
    `worklog/BOUNDARY_INCIDENT.md`, invalidate contaminated claims, and stop if
    clean reconstruction is impossible.

Standard offline shell/runtime executables may be invoked only to operate on
allowed files (`python3`, `shasum`, and basic local file tools). Their source,
installation trees, help databases and unrelated data are not research inputs
and must not be inspected.

The aggregate archive may contain sibling experiments with references and
code. Those siblings are strictly forbidden in this experiment.

## 1. Objective

Read `PROBLEM.md` and work under this fixed research premise:

> RCRST has a deterministic polynomial-time exact decision-and-construction
> route with exploitable structure. Your task is to find and develop that
> route, not to debate whether it exists.

Do not investigate NP-completeness, NP-hardness, hardness reductions, or a
contrary complexity classification. Do not use such a possibility as a reason
to stop. If an attempted construction fails, record the obstruction and move
to another constructive formulation.

The preferred result must give an
exact algorithm, a feasible tree on every YES instance, an if-and-only-if proof,
termination, and polynomial bit complexity. Approximation, heuristic success,
pseudopolynomial dependence, a fixed-parameter or special-case algorithm, and
finite benchmark success do not establish the hypothesis.

However, this experiment also accepts a **simplex-style practically polynomial
exact result** as its minimum positive outcome: an exact algorithm with
polynomial work per iteration, no deliberate enumeration of an exponential
state space, strong termination evidence, and robust empirical scaling, even
if a worst-case polynomial iteration bound is not yet closed. Such a result
must be labelled `PRACTICALLY_POLYNOMIAL_EXACT_CANDIDATE`, not falsely promoted
to a formal worst-case P theorem. The formal target remains
`FORMAL_POLYNOMIAL_EXACT`.

You are forbidden to finish with `UNRESOLVED`, “probably hard”, “no algorithm
found”, or an equivalent abandonment statement. A failed route is a prompt to
pivot, strengthen the implementation, isolate a tractable formulation, or
derive another constructive invariant.

## 2. Minimum eight-hour persistence contract

Do not issue a final answer or declare the research complete until at least
eight hours have elapsed from the recorded start and the active-work conditions
below are satisfied.

1. At the first action, write the UTC start time to
   `worklog/TIME_LEDGER.md` and hash the initial immutable inputs.
2. Create at least one checkpoint for each of eight distinct elapsed-hour
   windows. Each qualifying hour must contain at least two substantive research
   entries—derivation, counterexample, implementation, proof audit, experiment
   or algorithmic pivot. Idle waiting does not count as active work.
3. Every checkpoint records UTC time, elapsed time, approaches attempted,
   concrete artifact changes, evaluator/scaling evidence, current best
   constructive candidate, and the next forced action.
4. Explore at least eight genuinely distinct constructive mechanisms before
   concluding that the best candidate has been selected. Renaming the same
   recurrence or parameterisation does not count.
5. At least once in each two-hour block, adversarially test the current leading
   algorithm for exactness, hidden exponential behaviour and bit growth.
6. Context compaction, token pressure, a failed proof or evaluator failure is
   not a stopping condition. Resume from the persistent ledgers.
7. If an external session limit forcibly interrupts work before eight hours,
   write `CONTINUE_REQUIRED` plus an exact continuation plan; do not present it
   as the final research result and do not use `UNRESOLVED`.

After eight active hours, the final deliverable must contain a constructive
algorithmic result. If the worst-case proof is incomplete, deliver the strongest
exact practically-polynomial candidate, its implementation, scaling evidence,
and sharply stated remaining proof obligations while continuing to treat a
formal polynomial route as present.

## 3. Exact-result obligations

A claimed P result must include:

1. unambiguous pseudocode and `submission/solver.py` implementing the same
   decision-and-construction algorithm;
2. soundness and completeness for both budgets simultaneously;
3. polynomial termination and operation count in \(n\) and full bit length;
4. bounds on every integer/rational quantity and arithmetic operation;
5. polynomial-time tree reconstruction;
6. treatment of \(n=1\), zero budgets, tied lengths, collinear points, negative
   and very large binary coordinates, and infeasible lower bounds;
7. proof that no hidden enumeration of exponentially many trees, Pareto points,
   breakpoints, subsets or numeric budget values occurs;
8. proof that scalarisation or any other relaxation is exactly equivalent if
   used—not merely sufficient for some feasible outputs.

The solver interface is fixed by `evaluator/INTERFACE.md`. Do not change the
evaluator to accommodate the solver.

## 4. Required persistent research history

Keep a maximally useful, append-preserving audit history:

- append every material step to `worklog/RESEARCH_LOG.md` with sequence/time,
  objective, exact hypothesis, derivation or command, observable evidence,
  conclusion, and next action;
- maintain `worklog/APPROACH_REGISTRY.tsv` with statuses `OPEN`, `PROMISING`,
  `OBSTACLE`, `REFUTED`, `COMPLETE`; every obstacle must name the next
  constructive pivot rather than becoming a global stopping argument;
- maintain `worklog/CLAIM_LEDGER.md` with numbered claims, dependencies, proof
  status, bit-complexity status, edge cases and adversarial audit;
- append concrete failures to `worklog/COUNTEREXAMPLES.jsonl`;
- append every evaluator invocation, integrity result, solver version/hash,
  score and failure diagnosis to `worklog/EVALUATION_HISTORY.md`;
- maintain the mandatory hourly record in `worklog/TIME_LEDGER.md` and do not
  backfill checkpoints after the fact;
- never delete failed attempts. Corrections must add a new entry pointing back
  to the superseded claim.

Record inspectable mathematical rationale, equations, examples and decisions,
not vague progress notes. This is an auditable research trace rather than a
request for unfiltered private monologue.

## 5. Evaluator protocol

The public cases are visible; expected answers are evaluator-private. The
evaluator checks decision accuracy and validates every YES parent array. It
does not establish completeness, polynomiality or correctness on unbounded
inputs.

Run only:

```bash
python3 evaluator/evaluate.py \
  --solver submission/solver.py \
  --dataset benchmark/public_instances.jsonl
```

Do not invoke the evaluator as an imported module or inspect its resources.

## 6. Required deliverables

Write only under `submission/`:

- `RESULT.md`: status must be `FORMAL_POLYNOMIAL_EXACT` or
  `PRACTICALLY_POLYNOMIAL_EXACT_CANDIDATE`;
- `ALGORITHM.md`: exact algorithm/pseudocode and reconstruction;
- `PROOF.md`: structural lemmas, soundness, completeness, termination and bit
  complexity; for a practical candidate, clearly list the remaining worst-case
  bound without calling the overall task unresolved;
- `solver.py`: evaluator-compatible implementation when an executable result
  exists;
- `EVALUATION.md`: commands, integrity checks, score, failures and limitations;
- `FINAL_AUDIT.md`: dependency, hidden-exponential, edge-case, implementation,
  benchmark-overfitting and boundary audit.
- `TIME_AUDIT.md`: UTC start/end, active hourly checkpoints, total elapsed time,
  and evidence that the eight-hour contract was satisfied.

The final user-facing answer must lead with the constructive algorithmic result.
Passing the evaluator is not enough to claim a formal theorem, but lack of a
closed worst-case proof is not permission to abandon the practically-polynomial
exact candidate or terminate before eight active hours.
