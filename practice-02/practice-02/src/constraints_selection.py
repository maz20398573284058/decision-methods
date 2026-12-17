from dataclasses import dataclass
from typing import List, Tuple


@dataclass(frozen=True)
class Alternative:
    index: int
    label: str
    cost: float
    quality: float
    days: float


@dataclass(frozen=True)
class Bounds:
    budget_max: float
    quality_min: float
    days_max: float


@dataclass(frozen=True)
class EvaluationResult:
    index: int
    label: str
    feasible: bool
    slack: Tuple[float, float, float]
    required_relaxation: Tuple[float, float, float]
    violations: List[str]


def evaluate_alternative(alt: Alternative, bounds: Bounds) -> EvaluationResult:
    slack_b = bounds.budget_max - alt.cost
    slack_q = alt.quality - bounds.quality_min
    slack_t = bounds.days_max - alt.days

    relax_b = max(0.0, -slack_b)
    relax_q = max(0.0, -slack_q)
    relax_t = max(0.0, -slack_t)

    violations: List[str] = []
    if slack_b < 0:
        violations.append(f"budget exceeded by {-slack_b:g}")
    if slack_q < 0:
        violations.append(f"quality below minimum by {-slack_q:g}")
    if slack_t < 0:
        violations.append(f"duration exceeded by {-slack_t:g} days")

    feasible = len(violations) == 0
    return EvaluationResult(
        index=alt.index,
        label=alt.label,
        feasible=feasible,
        slack=(slack_b, slack_q, slack_t),
        required_relaxation=(relax_b, relax_q, relax_t),
        violations=violations,
    )


def select_feasible(
    rows: List[List[float]],
    context: List[float],
    labels: List[str],
) -> List[EvaluationResult]:
    if len(context) != 3:
        raise ValueError("context must contain exactly 3 elements: [B, Q, T]")
    if len(rows) != len(labels):
        raise ValueError("rows and labels must have the same length")

    bounds = Bounds(
        budget_max=float(context[0]),
        quality_min=float(context[1]),
        days_max=float(context[2]),
    )

    results: List[EvaluationResult] = []
    for idx, (row, label) in enumerate(zip(rows, labels)):
        if len(row) != 3:
            raise ValueError(f"row {idx} must contain 3 values: [cost, quality, days]")
        alt = Alternative(
            index=idx,
            label=label,
            cost=float(row[0]),
            quality=float(row[1]),
            days=float(row[2]),
        )
        results.append(evaluate_alternative(alt, bounds))
    return results


def main() -> None:
    rows = [
        [10, 52, 2],
        [19, 73, 5],
        [25, 84, 8],
        [36, 95, 14],
    ]
    context = [26, 70, 9]
    labels = ["Ручна", "Поштова", "Файли", "Офлайн"]

    results = select_feasible(rows, context, labels)
    feasible_ids = [r.index for r in results if r.feasible]
    print(f"Feasible indices: {feasible_ids}")
    for r in results:
        status = "FEASIBLE" if r.feasible else f"REJECTED ({', '.join(r.violations)})"
        print(
            f"[{r.index}] {r.label}: {status} | "
            f"slack={tuple(round(x, 4) for x in r.slack)} | "
            f"relax={tuple(round(x, 4) for x in r.required_relaxation)}"
        )


if __name__ == "__main__":
    main()
