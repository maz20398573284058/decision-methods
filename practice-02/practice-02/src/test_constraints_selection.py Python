import unittest
from constraints_selection import select_feasible


class ConstraintsSelectionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.rows = [
            [10, 52, 2],
            [19, 73, 5],
            [25, 84, 8],
            [36, 95, 14],
        ]
        self.context = [26, 70, 9]
        self.labels = ["Ручна", "Поштова", "Файли", "Офлайн"]

    def test_feasible_set_matches_expected(self) -> None:
        results = select_feasible(self.rows, self.context, self.labels)
        feasible = [r.index for r in results if r.feasible]
        self.assertEqual(feasible, [1, 2])

    def test_slack_and_relaxation_vectors(self) -> None:
        results = select_feasible(self.rows, self.context, self.labels)
        self.assertEqual(results[0].slack, (16.0, -18.0, 7.0))
        self.assertEqual(results[0].required_relaxation, (0.0, 18.0, 0.0))

        self.assertEqual(results[3].slack, (-10.0, 25.0, -5.0))
        self.assertEqual(results[3].required_relaxation, (10.0, 0.0, 5.0))

    def test_boundary_equality_is_feasible(self) -> None:
        rows = [[26, 70, 9]]
        context = [26, 70, 9]
        labels = ["Межа"]
        results = select_feasible(rows, context, labels)
        self.assertTrue(results[0].feasible)
        self.assertEqual(results[0].slack, (0.0, 0.0, 0.0))
        self.assertEqual(results[0].required_relaxation, (0.0, 0.0, 0.0))


if __name__ == "__main__":
    unittest.main()
