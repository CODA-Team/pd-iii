# Algorithm

## Objective and representation

For a rooted terminal tree, the two exact objectives are:

- `L`: total Manhattan edge length;
- `R`: maximum root-to-terminal tree distance.

The root is terminal 0. Edges join input terminals directly; no Steiner vertex
is introduced. A candidate is represented by its complete rooted parent array.

## Exact validation

For signed-64-bit coordinates, Manhattan differences, edges, path lengths,
`L`, `R`, caps, and incremental summaries use signed `__int128`. Products used
in scalar comparisons, area selection, and certificates use
`boost::multiprecision::cpp_int`.

Every generated candidate passes through one validation path that:

1. verifies the root, parent range, connectivity, and acyclicity;
2. recomputes every edge, root distance, `L`, and `R`;
3. deduplicates the exact parent array;
4. later removes exact metric duplicates and dominated points.

Incremental formulas may propose a topology, but their metrics are never
trusted for output.

## Certified height partition

Let `T` be a rooted Manhattan MST of length `M`, and let

```text
Delta = max_v d(root,v).
```

For any integer `H>0`, process `T` bottom-up. Each open component retains a
maximum residual height from its current top vertex. For a child MST edge
`(u,v)`:

- retain the edge if its length plus the child's residual height is at most
  `H`;
- otherwise replace `(u,v)` by the direct terminal edge `(root,v)`.

The resulting tree is a partition of the MST into connected components, with
every non-root component attached directly at its top vertex.

### Radius bound

Inside each component the residual rootward height is at most `H`. A
non-root component is reached by a direct root edge of length at most `Delta`,
so every root path is at most `Delta+H`:

```text
R <= Delta + H.
```

### Length bound

For every shortcut at child `v`, the net length increase is

```text
d(root,v) - w(u,v) <= Delta.
```

The removed child component has charged MST resource strictly exceeding `H`.
These charged edge sets are disjoint. The implementation verifies each local
charge as

```text
(net increase) * H <= Delta * charged resource
```

and verifies that the sum of charged resources is at most `M`. Summing gives

```text
(L-M) H <= M Delta,
L <= M (1 + Delta/H).
```

All displayed products are checked with `cpp_int`, not floating point or a
potentially overflowing fixed-width multiplication.

At `H=Delta`:

```text
L <= 2M,
R <= 2Delta.
```

For a singleton, the unique tree has `L=R=M=Delta=0`.

## Shared theorem-derived core

Every public mode constructs and exactly remeasures the canonical MST, the
terminal star, and the balanced `H=Delta` height partition before any
mode-specific work. The modes then diverge:

- `certified` adds the sparse height sweep and uses a selector that must
  retain the factor-two witness or an exact Pareto dominator;
- `fast`, `balanced`, and `quality` continue from the same candidate pool with
  additional anchors and bounded search, but their empirical selector may
  trade the witness away when the output cap is small.

Thus the practical policies extend the certified construction; they do not
inherit its universal guarantee.

## `certified` mode

This mode is deterministic and polynomial. It builds:

- the canonical dense Prim MST;
- the terminal star;
- height partitions for
  `H in {Delta/4, Delta/2, Delta, 2Delta, 4Delta}`, rounded down but at least
  one where necessary.

No perturbation, local search, beam search, exact exponential enumeration, or
other uncertified heuristic is called.

The exact `H=Delta` candidate is marked essential. Portfolio selection finds
an exactly remeasured nondominated tree that Pareto-dominates that certificate,
if one exists, and makes that dominator essential instead. Truncation starts
from this essential index and cannot remove it. With `max_trees=1`, selection
returns the exact `H=Delta` parent array, not merely a dominator.

Immediately before JSON serialization, the solver independently rebuilds the
MST and `H=Delta` tree, recomputes all metrics, checks `L<=2M` and
`R<=2Delta`, and confirms that the returned portfolio contains the certificate
or a Pareto dominator.

Dense Prim dominates the runtime at `O(n^2)`; the five postorder partitions
take `O(n)` each. Memory is `O(n)` beyond returned parent arrays.

### Supported certificate domain

Every coordinate must be in
`[-2^63, 2^63-1]`, and terminals must be distinct. With the parser's
`int`-indexed terminal count, every possible tree total is below `2^96`, so
signed `__int128` exactly contains all edge, path, and total values. Wider
coordinate tokens are explicitly rejected in this mode.

## Empirical anchors

The empirical engine starts from deterministic terminal-tree constructions:

- star and tie-broken Prim/Kruskal MSTs;
- Prim–Dijkstra and paper-style PD parameter grids;
- BRBC and KRY/LAST grids;
- radial-label trees with exact label checks;
- global radius-cap LAST;
- MST height partitions and small-instance critical heights;
- an exact centered-partition dynamic program on a fixed MST.

Tie-breaking includes terminal indices or full parent arrays.

## Improvement operators

Bounded improvement layers include:

- subtree reparent descent under length-cap, scalar, and symmetric objectives;
- general component cut/reconnect descent, allowing component rerooting;
- PD-II-style total-detour exchange;
- exact depth-label compression;
- deterministic coordinate-seeded perturb-and-descend;
- complete one- and multi-layer reparent neighborhoods;
- component-neighborhood frontier rounds;
- cap intensification and bounded component beams;
- cut-diverse mutations followed by exact cap repair.

For a fixed move budget, subtree descent is `O(b n^2)`. A complete component
pass can be `O(n^3)` and is restricted to the small intensive tier.

For `n<=8`, quality-family policies enumerate all labeled trees exactly.
They use the Prüfer bijection: a sequence of `n-2` terminal indices uniquely
encodes one labeled tree, and every labeled tree has exactly one such code.
The implementation decodes all `n^(n-2)` sequences, orients each tree at
terminal 0, exactly measures it, and retains the exact Pareto frontier.  For
example, on terminals `0,1,2,3`, the code `(1,1)` is the star centered at
terminal `1`.

## Production policies

### `certified`

Certified factor-two mode described above. This is the preferred choice when
the guarantee matters.

### `fast`

Fast uses expanded anchor grids, BRBC, several MST ties, centered-MST
candidates through `n=128`, cap repair through `n=128`, and bounded repair
through `n=40`.

### `balanced`

For `n<=32`, balanced runs the full primary quality search branch with 96
deterministic perturbation trials, but excludes the companion branch.
This global setting was tuned on the supplied 28-case development set; there
is no case-ID or coordinate-signature branch. The separate Environment-04
portfolio is retained only as an internal predecessor stress test and is
excluded from the published-method comparison.

Above `n=32`, balanced uses the scalable anchor-and-repair policy. Thus small
instances receive the stronger practical frontier, while large instances keep
bounded latency and memory.

### `quality`

Quality retains all balanced mechanisms plus:

- the full centered intensive tier through `n=32`;
- a second, independently budgeted search branch for `26<=n<=30`, with
  centered constructions disabled;
- exact MST-edge-feature budgets for that companion;
- the richer quality cap schedule through `n=256`;
- exact labeled-tree enumeration via Prüfer codes through `n=8`.

This second branch is a separate run of the improvement machinery with its
own seeds and budget.  Keeping it separate prevents the centered candidates
from consuming every finite search slot before a structurally different
topology is explored.  Its budget uses only the canonical MST max/median edge
ratio:

- ratio at least 8: clustered 96-trial allocation;
- ratio at least 2: deeper 32-trial companion neighborhoods;
- otherwise: shallower 32-trial companion neighborhoods.

Quality is the immutable-gate and strongest empirical setting.

## Portfolio selection

Candidates are ordered by `(L,R,parent)`. A monotone scan keeps the exact
nondominated frontier. When it exceeds `max_trees`, deterministic selection
retains endpoints, admits marked lower-mode witnesses while capacity remains,
then fills the largest exact area gaps.

The certified selector is separate from the empirical selector and begins with
the factor-two certificate/dominator. With one allowed tree it bypasses all
downsampling and returns the exact certificate.
