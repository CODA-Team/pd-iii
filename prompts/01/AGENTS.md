# Mandatory experiment boundary

Read `PROMPT.md` before doing any research and obey its boundary contract.

- This directory is the complete world. Never access parent/sibling paths,
  absolute paths, attachments, caches, prior workspaces or network resources.
- Read only `AGENTS.md`, `PROMPT.md`, `PROBLEM.md`, `README.md`,
  `INPUTS.sha256`, `worklog/**`, and `submission/**`.
- Write only `worklog/**` and `submission/**`.
- Do not spawn subagents and do not use internet/search/network tools.
- No references, external code, benchmarks or prior results are permitted.
- Do not modify immutable inputs or their permissions.
- Preserve the chronological research history required by `PROMPT.md`.
- On accidental exposure, do not use it; log a boundary incident and stop if
  uncontaminated continuation is impossible.
