import unittest
from pathlib import Path

from decision_formalization import (
    Alternative,
    budget_sensitivity,
    evaluate_alternatives,
    load_alternatives,
)


class DecisionFormalizationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.data_path = Path(__file__).resolve().parent.parent / "data" / "alternatives.csv"
        self.alts = load_alternatives(self.data_path)

    def test_base_case_conjunction(self) -> None:
        res = evaluate_alternatives(self.alts, max_cost=25.0, min_quality=80.0)
        self.assertEqual(res["feasible_indices"], [2])

    def test_non_strict_boundary_included(self) -> None:
        alts = [Alternative(index=0, name="exact_boundary", cost=25.0, quality=80.0)]
        res = evaluate_alternatives(alts, max_cost=25.0, min_quality=80.0)
        self.assertEqual(res["feasible_indices"], [0])

    def test_empty_feasible_set_when_budget_too_low(self) -> None:
        res = evaluate_alternatives(self.alts, max_cost=23.0, min_quality=80.0)
        self.assertEqual(res["feasible_indices"], [])

    def test_unknown_quality_not_treated_as_zero_pass(self) -> None:
        alts = [Alternative(index=0, name="unmeasured", cost=10.0, quality=None)]
        res = evaluate_alternatives(alts, max_cost=25.0, min_quality=80.0)
        self.assertEqual(res["feasible_indices"], [])
        self.assertIn("quality is unknown (missing proof)", res["rejected"][0]["reasons"])

    def test_budget_increase_monotone_invariant(self) -> None:
        sens = budget_sensitivity(self.alts, budgets=[23.0, 24.0, 25.0, 28.0], min_quality=80.0)
        self.assertEqual(sens[23.0], [])
        self.assertEqual(sens[24.0], [2])
        self.assertEqual(sens[25.0], [2])
        self.assertEqual(sens[28.0], [1, 2])
        self.assertTrue(set(sens[25.0]).issubset(set(sens[28.0])))


if __name__ == "__main__":
    unittest.main()
