/-!
# Rcrst.Basic — 有限度量与 rooted tree（父函数模型）

与 02/03/04 求解器一致：一棵 rooted spanning tree 就是 `parent : Fin (n+1) → Fin (n+1)`
（root 为顶点 0，其父为自身），`depth` 证明沿父指针严格下降、有限步到 root。
顶点数为 `n+1`（root + n 个非 root），以便直接使用 `Fin (n+1)` 的 `0`。
-/

namespace Rcrst

/-- 有限度量空间（正定性不需要）。 -/
structure FiniteMetric (n : Nat) where
  dist : Fin (n+1) → Fin (n+1) → Nat
  dist_self : ∀ i, dist i i = 0
  dist_sym : ∀ i j, dist i j = dist j i
  dist_triangle : ∀ i j k, dist i k ≤ dist i j + dist j k

/-- rooted spanning tree：`depth` 证书保证无环且全部连通到 root。 -/
structure RootedTree (n : Nat) where
  parent : Fin (n+1) → Fin (n+1)
  depth : Fin (n+1) → Nat
  parent_root : parent 0 = 0
  depth_root : depth 0 = 0
  depth_eq_zero : ∀ i, depth i = 0 → i = 0
  depth_parent : ∀ i, i ≠ 0 → depth i = depth (parent i) + 1

namespace FiniteMetric

/-- 带油递归的 root 路径长：从 `i` 沿父指针走，累加边权。 -/
def pathLenAux {n : Nat} (M : FiniteMetric n) (T : RootedTree n) (i : Fin (n+1)) :
    Nat → Nat
  | 0 => 0
  | fuel + 1 => if i = 0 then 0 else M.dist i (T.parent i) + pathLenAux M T (T.parent i) fuel

/-- root 到 `i` 的树路径长度。 -/
def pathLen {n : Nat} (M : FiniteMetric n) (T : RootedTree n) (i : Fin (n+1)) : Nat :=
  pathLenAux M T i (T.depth i)

/-- 树路径不短于直距（三角不等式沿路径传递）。 -/
theorem dist_le_pathLenAux {n : Nat} (M : FiniteMetric n) (T : RootedTree n)
    (k : Nat) (i : Fin (n+1)) (h : T.depth i ≤ k) :
    M.dist 0 i ≤ pathLenAux M T i k := by
  induction k generalizing i with
  | zero =>
    have hi : i = 0 := T.depth_eq_zero i (Nat.eq_zero_of_le_zero h)
    subst hi
    simp [pathLenAux, M.dist_self]
  | succ k ih =>
    unfold pathLenAux
    by_cases hi : i = 0
    · subst hi; simp [M.dist_self]
    · rw [if_neg hi]
      have hp : T.depth (T.parent i) ≤ k := by
        have hd := T.depth_parent i hi
        omega
      have h2 := ih (T.parent i) hp
      calc M.dist 0 i ≤ M.dist 0 (T.parent i) + M.dist (T.parent i) i :=
            M.dist_triangle 0 (T.parent i) i
        _ = M.dist 0 (T.parent i) + M.dist i (T.parent i) := by
            rw [M.dist_sym (T.parent i) i]
        _ ≤ pathLenAux M T (T.parent i) k + M.dist i (T.parent i) :=
            Nat.add_le_add_right h2 _
        _ = M.dist i (T.parent i) + pathLenAux M T (T.parent i) k :=
            Nat.add_comm _ _

/-- 任意 terminal 的树路径不短于其直距：`R ≥ Δ` 的逐点形式。 -/
theorem dist_le_pathLen {n : Nat} (M : FiniteMetric n) (T : RootedTree n) (i : Fin (n+1)) :
    M.dist 0 i ≤ pathLen M T i :=
  dist_le_pathLenAux M T (T.depth i) i (Nat.le_refl _)

/-- 树的总长：`L(T)`。 -/
def treeLen {n : Nat} (M : FiniteMetric n) (T : RootedTree n) : Nat :=
  (List.finRange (n+1)).foldl (fun s i => s + M.dist i (T.parent i)) 0

/-- root 半径：`R(T)`。 -/
def radius {n : Nat} (M : FiniteMetric n) (T : RootedTree n) : Nat :=
  (List.finRange (n+1)).foldl (fun r i => max r (pathLen M T i)) 0

/-- 最远直距：`Δ`。 -/
def delta {n : Nat} (M : FiniteMetric n) : Nat :=
  (List.finRange (n+1)).foldl (fun r i => max r (M.dist 0 i)) 0

section FoldMax

variable {α : Type} (f : α → Nat)

theorem List.le_foldl_max (l : List α) (a : Nat) :
    a ≤ l.foldl (fun r x => max r (f x)) a := by
  induction l generalizing a with
  | nil => exact Nat.le_refl _
  | cons x xs ih =>
    simp only [List.foldl_cons]
    exact Nat.le_trans (Nat.le_max_left a (f x)) (ih _)

theorem List.foldl_max_le (l : List α) (a b : Nat)
    (ha : a ≤ b) (h : ∀ x ∈ l, f x ≤ b) :
    l.foldl (fun r x => max r (f x)) a ≤ b := by
  induction l generalizing a with
  | nil => exact ha
  | cons x xs ih =>
    simp only [List.foldl_cons]
    apply ih
    · exact Nat.max_le.mpr ⟨ha, h x List.mem_cons_self⟩
    · intro y hy; exact h y (List.mem_cons_of_mem _ hy)

theorem List.le_foldl_max_of_mem {l : List α} {x : α} (hx : x ∈ l) (a : Nat) :
    f x ≤ l.foldl (fun r y => max r (f y)) a := by
  induction l generalizing a with
  | nil => simp at hx
  | cons y ys ih =>
    simp only [List.foldl_cons]
    rcases List.mem_cons.mp hx with rfl | hy
    · exact Nat.le_trans (Nat.le_max_right a (f x)) (List.le_foldl_max f ys _)
    · exact ih hy _

end FoldMax

theorem pathLen_le_radius {n : Nat} (M : FiniteMetric n) (T : RootedTree n) (i : Fin (n+1)) :
    pathLen M T i ≤ radius M T :=
  List.le_foldl_max_of_mem (pathLen M T) (List.mem_finRange i) 0

theorem dist_le_delta {n : Nat} (M : FiniteMetric n) (i : Fin (n+1)) :
    M.dist 0 i ≤ M.delta :=
  List.le_foldl_max_of_mem (fun i => M.dist 0 i) (List.mem_finRange i) 0

/-- `R(T) ≥ Δ`：任何树的 root 半径不短于最远直距。 -/
theorem delta_le_radius {n : Nat} (M : FiniteMetric n) (T : RootedTree n) :
    M.delta ≤ radius M T := by
  apply List.foldl_max_le _ _ _ _ (Nat.zero_le _)
  intro x _
  exact Nat.le_trans (M.dist_le_pathLen T x) (M.pathLen_le_radius T x)

/-- star 树：所有非 root 顶点直接接 root。 -/
def star {n : Nat} : RootedTree n where
  parent := fun _ => 0
  depth := fun i => if i = 0 then 0 else 1
  parent_root := rfl
  depth_root := by simp
  depth_eq_zero := by
    intro i h
    by_cases hi : i = 0
    · exact hi
    · simp [hi] at h
  depth_parent := by
    intro i hi
    simp [hi]

theorem treeLen_star {n : Nat} (M : FiniteMetric n) :
    treeLen M (star) = (List.finRange (n+1)).foldl (fun s i => s + M.dist i 0) 0 := rfl

theorem pathLen_star {n : Nat} (M : FiniteMetric n) (i : Fin (n+1)) :
    pathLen M (star) i = M.dist i 0 := by
  by_cases hi : i = 0
  · subst hi
    simp [pathLen, pathLenAux, star, M.dist_self]
  · simp [pathLen, pathLenAux, star, hi]

/-- star 精确取得半径下界：`R(star) = Δ`。 -/
theorem radius_star {n : Nat} (M : FiniteMetric n) : radius M (star) = M.delta := by
  apply Nat.le_antisymm
  · apply List.foldl_max_le _ _ _ _ (Nat.zero_le _)
    intro x _
    rw [pathLen_star, M.dist_sym x 0]
    exact dist_le_delta M x
  · apply List.foldl_max_le _ _ _ _ (Nat.zero_le _)
    intro x _
    rw [← M.dist_sym x 0, ← pathLen_star (M := M) (i := x)]
    exact pathLen_le_radius M star x

/-- MST 最优性谓词：总长不超过任何其他树。 -/
def IsMST {n : Nat} (M : FiniteMetric n) (T : RootedTree n) : Prop :=
  ∀ T' : RootedTree n, treeLen M T ≤ treeLen M T'

end FiniteMetric

end Rcrst
