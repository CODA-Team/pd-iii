# Engineering

## Build and dependencies

The solver is one auditable C++20 translation unit:

```bash
make -C submission clean all
```

Default flags are
`-O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic`. There is no
`-march=native`, thread pool, network access, runtime model, or runtime data
file. Boost.Multiprecision is header-only.

The audited host uses Apple clang 17.0.0 on ARM64 macOS. ThinLTO was rejected
after 150 alternating supplied-scale invocations showed identical portfolios
and no consistent runtime benefit.

## Protocol

A schema-specific JSON parser:

- accepts exactly one request;
- ignores unknown nested fields;
- clamps `max_trees` to `[1,64]`;
- checks coordinate tokens with `from_chars`;
- records whether a coordinate exceeds signed 64-bit;
- ignores the request ID for policy decisions.

`--diagnostics` emits parsing, metric, anchor, search, filtering, serialization,
raw-candidate, and returned-tree measurements to stderr only.

`certified` explicitly rejects a wide coordinate token. Other modes return
the documented valid star fallback before fixed-width metric arithmetic.

## Arithmetic

| Quantity | Representation |
|---|---|
| parsed supported coordinate | signed 64-bit |
| Manhattan difference/edge | signed `__int128` |
| path, tree length, radius, cap | signed `__int128` |
| scalar/ratio/area/certificate product | `cpp_int` |
| parent/topology | `int` vector |

No floating-point value affects feasibility, dominance, a returned metric, or
certificate selection.

For signed-64-bit coordinates and an `int`-indexed terminal count, an edge is
below `2^65` and any tree total is below `2^96`; this is strictly inside signed
128-bit range. The certificate's cross-products still use arbitrary precision
to avoid relying on product-width estimates.

## Distance layout

An early implementation stored an `n*n` matrix of 16-byte `__int128`
distances. Exact on-demand evaluation won both time and memory:

| Layout at n=2048 | Fast | Balanced | Quality | Worst RSS |
|---|---:|---:|---:|---:|
| full matrix | 187.991 ms | 391.287 ms | 693.391 ms | 67.688 MiB |
| on demand, earlier profile | 70.522 ms | 135.584 ms | 177.329 ms | 3.828 MiB |

The production default is on demand. `RCRST_MATRIX_THRESHOLD` remains an
ablation hook with default zero.

## Tree summaries and move checks

`tree_info` constructs the child lists, verifies the rooted topology, and
computes all depths, `L`, and `R`. Subtree moves use iterative Euler intervals,
outside-radius prefix/suffix summaries, and subtree extrema. General component
moves use exact tree distances and reconstruct a winning topology through
`orient_edges`.

Every accepted incremental result is immediately compared with a full
`tree_info` measurement. A mismatch throws instead of emitting a tree.

The height-partition certificate additionally tracks:

- residual height;
- residual MST resource;
- total shortcut net addition;
- disjoint charged MST resource.

It checks every local product with `cpp_int`, then checks the global length
identity, length inequality, and radius inequality. A separate pass repeats
the final factor-two checks immediately before serialization.

## Policy constants

Important retained compile-time constants are:

| Constant/policy | Value | Role |
|---|---:|---|
| exact labeled-tree cutoff | 8 | complete small frontier via Prüfer codes |
| intensive empirical cutoff | 32 | bounded quality runtime |
| balanced primary trials | 96 | full primary search branch, no companion |
| quality primary trials | 96 | primary empirical-quality branch |
| companion branch range | 26–30 | centered constructions disabled |
| centered fixed-MST DP cutoff | 128 | useful bounded construction |
| quality cap cutoff | 256 | richer moderate-scale anchors |
| extra MST/BRBC cutoff | 512 | large-scale crossover |

The public `fast` mode uses the scalable anchor-and-repair policy.  A lighter
internal schedule is used only for lower-tier inheritance when a small
`max_trees` limit requires preserving cheap endpoints.

## Determinism

All queues, sets, candidate sorts, and objective ties include terminal indices
or complete parent arrays. Perturbations use a local xorshift generator seeded
only by the ordered coordinates. There is no clock, process ID, OS randomness,
thread race, or locale-sensitive numeric decision.

## Memory behavior

At `n=2048`, maximum observed process RSS across five supplied geometries was:

| Mode | Peak RSS |
|---|---:|
| certified | 2.406 MiB |
| fast / scalable balanced | 3.625 MiB |
| quality | 4.078 MiB |

The intensive small-instance balanced pass stores many explicit candidate
parents and neighborhood pools; its measured quality-set maximum was
`73.828 MiB` at `n=30`. This is reported rather than hidden behind the much
smaller large-scale figure.

## Reproducible controls

The source exposes compile-time controls for matrix use, intensive cutoff,
primary/companion trials, seed counts, neighborhood layers, component rounds,
cap-beam dimensions, and removal of centered, radial, PD/LAST/BRBC,
exact-small, component, deep, or all search. These are inactive in the
production build and summarized in `ABLATIONS.md`.
