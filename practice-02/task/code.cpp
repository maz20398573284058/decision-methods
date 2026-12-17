#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Alternative {
    int index;
    std::string name;
    double cost;
    double quality;
    double days;
};

struct Bounds {
    double budget_max;
    double quality_min;
    double days_max;
};

struct EvalResult {
    int index;
    std::string name;
    bool feasible;
    double slack_b;
    double slack_q;
    double slack_t;
    double relax_b;
    double relax_q;
    double relax_t;
};

std::vector<EvalResult> evaluate_all(
    const std::vector<Alternative>& items,
    const Bounds& bounds
) {
    if (items.empty()) {
        throw std::invalid_argument("Alternatives list must not be empty");
    }
    if (bounds.budget_max < 0.0 || bounds.quality_min < 0.0 || bounds.days_max < 0.0) {
        throw std::invalid_argument("Bounds must be non-negative");
    }

    std::vector<EvalResult> out;
    out.reserve(items.size());

    for (const auto& it : items) {
        if (it.cost < 0.0 || it.quality < 0.0 || it.days < 0.0) {
            throw std::invalid_argument("Alternative metrics must be non-negative");
        }

        double sb = bounds.budget_max - it.cost;
        double sq = it.quality - bounds.quality_min;
        double st = bounds.days_max - it.days;

        double rb = std::max(0.0, -sb);
        double rq = std::max(0.0, -sq);
        double rt = std::max(0.0, -st);

        bool ok = (sb >= 0.0) && (sq >= 0.0) && (st >= 0.0);
        out.push_back({it.index, it.name, ok, sb, sq, st, rb, rq, rt});
    }
    return out;
}

void print_report(const std::string& title, const std::vector<Alternative>& items, const Bounds& bounds) {
    auto res = evaluate_all(items, bounds);
    std::cout << "=== " << title << " | Bounds: B<=" << bounds.budget_max
              << ", Q>=" << bounds.quality_min << ", T<=" << bounds.days_max << " ===\n";

    std::vector<int> feasible_ids;
    for (const auto& r : res) {
        if (r.feasible) {
            feasible_ids.push_back(r.index);
        }
        std::cout << r.index << ". " << r.name
                  << " | slack=[" << r.slack_b << ", " << r.slack_q << ", " << r.slack_t << "]"
                  << " | status=" << (r.feasible ? "FEASIBLE" : "REJECTED")
                  << " | relax=[" << r.relax_b << ", " << r.relax_q << ", " << r.relax_t << "]\n";
    }

    std::cout << "Feasible set: [";
    for (size_t i = 0; i < feasible_ids.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << feasible_ids[i];
    }
    std::cout << "]\n\n";
}

int main() {
    try {
        std::vector<Alternative> items = {
            {0, "Ручна", 10.0, 52.0, 2.0},
            {1, "Поштова", 19.0, 73.0, 5.0},
            {2, "Файли", 25.0, 84.0, 8.0},
            {3, "Офлайн", 36.0, 95.0, 14.0}
        };

        // Базовий варіант 7
        print_report("Base (B=26, Q=70, T=9)", items, {26.0, 70.0, 9.0});

        // Експеримент: T - 1 (T = 8)
        print_report("Experiment T - 1 (B=26, Q=70, T=8)", items, {26.0, 70.0, 8.0});

        // Експеримент: T + 1 (T = 10)
        print_report("Experiment T + 1 (B=26, Q=70, T=10)", items, {26.0, 70.0, 10.0});

        // Експеримент: нова обставина (додатковий 1 день на узгодження -> ефективний ліміт T = 8 і Q >= 72)
        print_report("New condition: +1d review & Q>=72 (B=26, Q=72, T=8)", items, {26.0, 72.0, 8.0});

        // Перевірка помилкового входу
        try {
            std::vector<Alternative> bad = {{0, "Bad", -5.0, 80.0, 4.0}};
            evaluate_all(bad, {26.0, 70.0, 9.0});
        } catch (const std::invalid_argument& ex) {
            std::cout << "Validation test passed: " << ex.what() << "\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
