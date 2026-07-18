# Rectilinear Cost–Radius Spanning Tree (RCRST)

An instance consists of:

- a finite set of pairwise distinct terminals
  \(V=\{v_0,v_1,\ldots,v_{n-1}\}\subseteq\mathbb Z^2\), where \(n\ge 1\)
  and \(v_0\) is the distinguished root;
- two nonnegative integer budgets \(B\) and \(D\).

All coordinates and budgets are encoded in binary. The underlying graph is the
complete undirected graph on \(V\), with Manhattan edge length

\[
\ell(v_i,v_j)=|x_i-x_j|+|y_i-y_j|.
\]

A candidate is a spanning tree \(T=(V,E_T)\). Steiner vertices are forbidden.
Edges are abstract metric edges: crossings and geometrically overlapping
realisations of different edges are not merged or shared. Define

\[
L(T)=\sum_{e\in E_T}\ell(e)
\]

and

\[
R(T)=\max_{v\in V} d_T(v_0,v),
\]

where \(d_T(v_0,v)\) is the sum of edge lengths on the unique tree path from
\(v_0\) to \(v\).

RCRST asks whether there exists a spanning tree \(T\) satisfying

\[
L(T)\le B\qquad\text{and}\qquad R(T)\le D.
\]

For \(n=1\), the empty tree has \(L(T)=R(T)=0\). Equal edge lengths,
collinear terminals, negative coordinates and zero budgets are permitted.

The task concerns exact feasibility under both budgets. It does not ask for
the output or tie-breaking behaviour of any named heuristic.
