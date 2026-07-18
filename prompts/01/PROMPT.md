# Closed-world research task: test NP-completeness of RCRST

## 0. Non-negotiable boundary contract

Treat the directory containing this file as the entire accessible world.
These rules take priority over every research convenience:

1. You may read only `AGENTS.md`, `PROMPT.md`, `PROBLEM.md`, `README.md`,
   `INPUTS.sha256`, and files already present under `worklog/` or
   `submission/` in this directory.
2. You may write only under `worklog/` and `submission/`.
3. Do not read, list, search, stat, copy, import, execute or infer content from
   the parent directory, sibling directories, absolute paths, home directory,
   hidden tool state, attachments, clipboard, shell history, caches, package
   registries, preinstalled project data, mounted drives, or prior workspaces.
4. Do not follow or create symlinks, hard links or path aliases that escape
   this directory. Do not use `..` in a filesystem operation.
5. Internet and network access are forbidden. Do not use browsing/search
   tools, remote APIs, `curl`, `wget`, networked `git`, package managers, DNS,
   sockets, or any indirect network-capable service. Do not ask another agent
   or person to fetch information.
6. Do not spawn subagents or delegate work. This prevents inherited context or
   tools from crossing the boundary.
7. No references are supplied or permitted. Do not seek papers, books,
   websites, code, benchmarks, citations, or results outside `PROBLEM.md`.
   Internal mathematical knowledge may be used, but it must be restated and
   checked here; do not represent an internally recalled citation as verified.
8. Do not edit this prompt, `PROBLEM.md`, `README.md`, or any integrity file.
9. Before every tool call, verify that its inputs and side effects remain
   inside the allowed paths. If a requested action would cross the boundary,
   do not perform it.
10. If any forbidden information is accidentally exposed, do not use it.
    Record the incident in `worklog/BOUNDARY_INCIDENT.md`, identify all affected
    claims, and restart those claims from uncontaminated premises. If clean
    continuation is impossible, stop and report `BLOCKED_BY_BOUNDARY`.

Standard offline shell/runtime executables may be invoked only to operate on
allowed files (for example, `python3` for a script created in `submission/` and
`shasum` for integrity checking). Their installation trees, help databases and
unrelated data are not research inputs and must not be inspected.

The absence of a network tool or filesystem sandbox is not permission to relax
these rules. The aggregate archive may contain sibling experiments; they are
strictly forbidden from this experiment.

## 1. Objective

Read `PROBLEM.md` and rigorously test the hypothesis:

> RCRST is NP-complete under polynomial-time many-one reductions.

Treat this as a hypothesis under adversarial test, not as an instruction to
manufacture a proof. A complete positive result requires both membership in NP
and NP-hardness. If the hypothesis cannot be proved, return the strongest
correct result and the exact unresolved implication.

## 2. Complete-proof obligations

### Membership in NP

Specify a polynomial-size certificate and a deterministic verifier. Prove that
checking terminal identities, tree structure, all binary Manhattan lengths,
total wirelength, all root distances, and both budgets takes polynomial time in
the complete binary input length.

### NP-hardness

Give a polynomial-time many-one reduction from a precisely stated NP-complete
decision problem. Any source problem or standard theorem used must be stated
precisely. With no references available, either prove the required premise
self-containedly or explicitly isolate it as a standard premise; never claim
that a citation was checked.

Specify every target coordinate, the root, \(B\), and \(D\). Prove polynomial
encoding length and both directions of the YES equivalence. State whether the
result is weak or strong NP-completeness and justify that classification.

### Complete-Manhattan-graph audit

Every terminal pair is adjacent. The proof must control all unintended edges,
cross-gadget attachments, alternative parents, triangle-equality shortcuts,
ties, collinearities and topology rearrangements. It must prove radius for
every terminal, provide an explicit wirelength gap, and show that all gadgets
combine into one connected acyclic tree.

A sparse-graph picture, experiment, bounded-size enumeration, one direction of
the reduction, or an unproved “sufficiently large” separation is not a proof.

## 3. Required persistent research history

Preserve an auditable, chronological research history. Do not overwrite failed
attempts to make the final route look cleaner.

1. Append to `worklog/RESEARCH_LOG.md` after every material derivation,
   counterexample, tool run or change of direction. Each entry must contain:
   timestamp/sequence number, objective, precise hypothesis, concrete work
   performed, observable evidence, conclusion, and next action.
2. Maintain `worklog/APPROACH_REGISTRY.tsv`: one row per genuinely different
   reduction mechanism, with status `OPEN`, `PROMISING`, `BLOCKED`, `REFUTED`
   or `COMPLETE`, the exact missing lemma, and the evidence for status changes.
3. Maintain `worklog/CLAIM_LEDGER.md`: number every lemma/claim, list its
   dependencies, proof status, known edge cases and adversarial audit status.
4. Append every explicit failed gadget or shortcut to
   `worklog/COUNTEREXAMPLES.jsonl` in machine-readable form when coordinates
   are available.
5. Record concise, inspectable mathematical rationale, equations, cases and
   falsification evidence. Do not merely write “thought more” or only present
   a polished conclusion. The log is an audit trace, not a request for
   unfiltered private monologue.

All exploratory scripts, enumerators and generated instances must live under
`submission/`; log their command, purpose and result. Computation may falsify a
claim but cannot replace a symbolic proof for unbounded inputs.

## 4. Integrity and stopping rule

- Never promote an empirically plausible gadget to a theorem.
- Mark a route `BLOCKED` as soon as its first theorem-strength missing lemma is
  identified. Reopen it only with a materially new invariant or construction.
- Audit the final candidate independently against all complete-graph shortcuts,
  bit complexity, both reduction directions and all degeneracies in
  `PROBLEM.md`.
- If no proof survives, say `UNRESOLVED`; do not fill the gap with rhetoric.
- A valid contrary polynomial-time algorithm may be reported, but only with a
  complete proof; it does not unconditionally refute NP-completeness unless
  \(P\ne NP\).

## 5. Required deliverables

Write only under `submission/`:

- `RESULT.md`: theorem statement or strongest rigorously supported status;
- `PROOF.md`: self-contained proof/audit, or the exact first unresolved lemma;
- `FINAL_AUDIT.md`: boundary compliance, dependency audit, shortcut audit,
  bit-complexity audit, and a list of every remaining assumption;
- any local verification code and its documentation.

The final user-facing answer must point to these files and summarize the status
without claiming success beyond what the ledgers support.
