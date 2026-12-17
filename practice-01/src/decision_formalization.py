from __future__ import annotations

import csv
import json
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable


@dataclass(frozen=True)
class Alternative:
    index: int
    name: str
    cost: float
    quality: float | None
    lead_time_days: int | None = None


def load_alternatives(csv_path: Path) -> list[Alternative]:
    items: list[Alternative] = []
    with csv_path.open("r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            raw_q = row["quality_score"].strip()
            quality = None if raw_q == "" or raw_q.lower() == "none" else float(raw_q)
            raw_t = row.get("lead_time_days", "").strip()
            lead_time = None if raw_t == "" else int(raw_t)
            items.append(
                Alternative(
                    index=int(row["index"]),
                    name=row["name"].strip(),
                    cost=float(row["cost_k_uah"]),
                    quality=quality,
                    lead_time_days=lead_time,
                )
            )
    return items


def evaluate_alternatives(
    alternatives: Iterable[Alternative],
    max_cost: float,
    min_quality: float,
) -> dict[str, object]:
    feasible: list[Alternative] = []
    rejected: list[dict[str, object]] = []

    for alt in alternatives:
        cost_ok = alt.cost <= max_cost
        quality_known = alt.quality is not None
        quality_ok = quality_known and alt.quality >= min_quality

        if cost_ok and quality_ok:
            feasible.append(alt)
        else:
            reasons: list[str] = []
            if not cost_ok:
                reasons.append(f"cost {alt.cost} > {max_cost}")
            if not quality_known:
                reasons.append("quality is unknown (missing proof)")
            elif not quality_ok:
                reasons.append(f"quality {alt.quality} < {min_quality}")
            rejected.append(
                {
                    "index": alt.index,
                    "name": alt.name,
                    "reasons": reasons,
                }
            )

    return {
        "feasible_indices": [alt.index for alt in feasible],
        "feasible": feasible,
        "rejected": rejected,
    }


def budget_sensitivity(
    alternatives: Iterable[Alternative],
    budgets: Iterable[float],
    min_quality: float,
) -> dict[float, list[int]]:
    items = list(alternatives)
    result: dict[float, list[int]] = {}
    for b in budgets:
        evaluated = evaluate_alternatives(items, max_cost=b, min_quality=min_quality)
        result[b] = list(evaluated["feasible_indices"])  # type: ignore[arg-type]
    return result


def main() -> None:
    data_path = Path(__file__).resolve().parent.parent / "data" / "alternatives.csv"
    alts = load_alternatives(data_path)
    base = evaluate_alternatives(alts, max_cost=25.0, min_quality=80.0)
    sensitivity = budget_sensitivity(alts, budgets=[23.0, 24.0, 25.0, 28.0], min_quality=80.0)

    print(
        json.dumps(
            {
                "variant": 7,
                "max_cost": 25.0,
                "min_quality": 80.0,
                "base_feasible_indices": base["feasible_indices"],
                "rejected": base["rejected"],
                "budget_sensitivity": sensitivity,
            },
            ensure_ascii=False,
            indent=2,
        )
    )


if __name__ == "__main__":
    main()
