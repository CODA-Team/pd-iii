import Rcrst.Basic

/-!
# Rcrst.Parity — Manhattan 奇偶引理（对应 03 的 C018）

平面整数点上，Manhattan 边权满足 `d(u,v) ≡ s(u)+s(v) (mod 2)`，其中
`s(p) = (x_p + y_p) mod 2`。沿任何 root 路径伸缩求和即得：树路径长度与
直距同奇偶。推论：`D` 可以收紧到不超过 `D` 且与 `d(root,j)` 同奇偶的最大值。
-/

namespace Rcrst

/-- 平面整数点。 -/
abbrev Point := Int × Int

/-- Manhattan 距离（Nat 值）。 -/
def manhattan (u v : Point) : Nat := (u.1 - v.1).natAbs + (u.2 - v.2).natAbs

/-- 由点集诱导的 Manhattan 度量。 -/
def manhattanMetric {n : Nat} (pts : Fin (n+1) → Point) : FiniteMetric n where
  dist := fun i j => manhattan (pts i) (pts j)
  dist_self := by
    intro i
    show (((pts i).1 - (pts i).1).natAbs + ((pts i).2 - (pts i).2).natAbs) = 0
    have e1 : (pts i).1 - (pts i).1 = 0 := by omega
    have e2 : (pts i).2 - (pts i).2 = 0 := by omega
    rw [e1, e2]
    rfl
  dist_sym := by
    intro i j
    simp only [manhattan]
    congr 1
    · rw [show (pts i).1 - (pts j).1 = -((pts j).1 - (pts i).1) from by omega,
        Int.natAbs_neg]
    · rw [show (pts i).2 - (pts j).2 = -((pts j).2 - (pts i).2) from by omega,
        Int.natAbs_neg]
  dist_triangle := by
    intro i j k
    simp only [manhattan]
    have hx : ((pts i).1 - (pts k).1).natAbs ≤
        ((pts i).1 - (pts j).1).natAbs + ((pts j).1 - (pts k).1).natAbs := by
      rw [show (pts i).1 - (pts k).1 = ((pts i).1 - (pts j).1) + ((pts j).1 - (pts k).1)
        from by omega]
      exact Int.natAbs_add_le _ _
    have hy : ((pts i).2 - (pts k).2).natAbs ≤
        ((pts i).2 - (pts j).2).natAbs + ((pts j).2 - (pts k).2).natAbs := by
      rw [show (pts i).2 - (pts k).2 = ((pts i).2 - (pts j).2) + ((pts j).2 - (pts k).2)
        from by omega]
      exact Int.natAbs_add_le _ _
    omega

theorem manhattanMetric_dist {n : Nat} (pts : Fin (n+1) → Point) (i j : Fin (n+1)) :
    (manhattanMetric pts).dist i j = manhattan (pts i) (pts j) := rfl

/-- 奇偶符号：`s(p) = (x_p + y_p) mod 2`。 -/
def sgn (p : Point) : Nat := ((p.1 + p.2) % 2).toNat

/-- 边权奇偶：`d(u,v) ≡ s(u)+s(v) (mod 2)`。 -/
theorem manhattan_mod_two (u v : Point) : manhattan u v % 2 = (sgn u + sgn v) % 2 := by
  have h1 : (u.1 - v.1).natAbs % 2 = ((u.1 + v.1) % 2).toNat := by
    have e1 : (u.1 - v.1).natAbs % 2 = ((u.1 - v.1) % 2).toNat := by omega
    have e2 : (u.1 - v.1) % 2 = (u.1 + v.1) % 2 := by omega
    rw [e1, e2]
  have h2 : (u.2 - v.2).natAbs % 2 = ((u.2 + v.2) % 2).toNat := by
    have e1 : (u.2 - v.2).natAbs % 2 = ((u.2 - v.2) % 2).toNat := by omega
    have e2 : (u.2 - v.2) % 2 = (u.2 + v.2) % 2 := by omega
    rw [e1, e2]
  show ((u.1 - v.1).natAbs + (u.2 - v.2).natAbs) % 2 = (sgn u + sgn v) % 2
  rw [Nat.add_mod, h1, h2]
  simp only [sgn]
  omega

/-- 奇偶引理主定理：任何 root 树路径长度与直距同奇偶。 -/
theorem pathLen_manhattan_mod_two {n : Nat} (pts : Fin (n+1) → Point) (T : RootedTree n)
    (i : Fin (n+1)) :
    FiniteMetric.pathLen (manhattanMetric pts) T i % 2 = manhattan (pts 0) (pts i) % 2 := by
  suffices h : ∀ k : Nat, ∀ i : Fin (n+1), T.depth i ≤ k →
      FiniteMetric.pathLenAux (manhattanMetric pts) T i k % 2 =
        manhattan (pts 0) (pts i) % 2 by
    exact h (T.depth i) i (Nat.le_refl _)
  intro k
  induction k with
  | zero =>
    intro i h
    have hi : i = 0 := T.depth_eq_zero i (Nat.eq_zero_of_le_zero h)
    subst hi
    simp [FiniteMetric.pathLenAux, manhattan]
  | succ k ih =>
    intro i h
    unfold FiniteMetric.pathLenAux
    by_cases hi : i = 0
    · subst hi
      simp [manhattan]
    · rw [if_neg hi]
      have hp : T.depth (T.parent i) ≤ k := by
        have hd := T.depth_parent i hi
        omega
      have h2 := ih (T.parent i) hp
      rw [manhattanMetric_dist, Nat.add_mod, manhattan_mod_two, h2,
        manhattan_mod_two (pts 0) (pts (T.parent i)), manhattan_mod_two (pts 0) (pts i)]
      omega

end Rcrst
