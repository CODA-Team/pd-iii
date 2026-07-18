import Rcrst.Basic

/-!
# Rcrst.Gcd — gcd 格引理（对应 03 的 C019）

若 `g` 整除所有点对距离，则任何树的总长都是 `g` 的倍数；因此长度预算
`B` 可以精确地向下取整到 `g` 的倍数：`L ≤ B ⇒ L ≤ ⌊B/g⌋·g`。
-/

namespace Rcrst

theorem List.dvd_foldl_add {α : Type} (f : α → Nat) (g : Nat) :
    ∀ (l : List α), (∀ x ∈ l, g ∣ f x) → ∀ (a : Nat), g ∣ a →
      g ∣ l.foldl (fun s x => s + f x) a := by
  intro l
  induction l with
  | nil => intro _ a ha; exact ha
  | cons x xs ih =>
    intro h a ha
    simp only [List.foldl_cons]
    apply ih
    · intro y hy; exact h y (List.mem_cons_of_mem _ hy)
    · exact Nat.dvd_add ha (h x List.mem_cons_self)

/-- gcd 格引理：`g` 整除所有点对距离 ⇒ `g` 整除任何树的总长。 -/
theorem dvd_treeLen {n : Nat} (M : FiniteMetric n) (g : Nat)
    (h : ∀ i j, g ∣ M.dist i j) (T : RootedTree n) :
    g ∣ FiniteMetric.treeLen M T := by
  show g ∣ (List.finRange (n+1)).foldl (fun s i => s + M.dist i (T.parent i)) 0
  apply List.dvd_foldl_add _ g _ _ 0 (Nat.dvd_zero g)
  intro x _
  exact h x (T.parent x)

/-- 预算精确下取整：`g ∣ L` 且 `L ≤ B` ⇒ `L ≤ ⌊B/g⌋·g`。 -/
theorem le_floor_mul {L B g : Nat} (hg : 0 < g) (hdvd : g ∣ L) (h : L ≤ B) :
    L ≤ B / g * g := by
  rcases hdvd with ⟨k, rfl⟩
  rw [Nat.mul_comm (B / g) g]
  apply Nat.mul_le_mul_left
  rw [Nat.le_div_iff_mul_le hg]
  rwa [Nat.mul_comm]

end Rcrst
