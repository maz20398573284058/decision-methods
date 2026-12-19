#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct RiskRow {
    int id;
    std::wstring name;
    double before;
    double after;
    double cost;
    double prob_pct;
};

struct RiskMetrics {
    double delta;
    double acceptance_price;
    double net;
};

void validate_rows(const std::vector<RiskRow>& rows) {
    if (rows.empty()) {
        throw std::invalid_argument("Risk register must not be empty");
    }
    for (const auto& r : rows) {
        if (!std::isfinite(r.before) || !std::isfinite(r.after) ||
            !std::isfinite(r.cost) || !std::isfinite(r.prob_pct)) {
            throw std::invalid_argument("Risk metrics must be finite");
        }
        if (r.before < 0.0 || r.after < 0.0 || r.cost < 0.0 || r.prob_pct < 0.0) {
            throw std::invalid_argument("Risk metrics must be non-negative");
        }
    }
}

std::vector<RiskMetrics> compute_metrics(const std::vector<RiskRow>& rows) {
    validate_rows(rows);
    std::vector<RiskMetrics> out;
    out.reserve(rows.size());
    for (const auto& r : rows) {
        double delta = r.before - r.after;
        double acc_price = r.after + r.cost;
        double net = delta - r.cost;
        out.push_back({delta, acc_price, net});
    }
    return out;
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        std::vector<RiskRow> rows = {
            {0, L"\u041f\u0440\u043e\u043f\u0443\u0441\u043a", 38.0, 16.0, 18.0, 1.0},
            {1, L"\u041f\u0456\u043a\u043e\u0432\u0430 \u0447\u0435\u0440\u0433\u0430", 22.0, 49.0, 11.0, 3.0},
            {2, L"\u041f\u043e\u0432\u0435\u0440\u043d\u0435\u043d\u043d\u044f", 14.0, 42.0, 7.0, 3.0}
        };

        auto m = compute_metrics(rows);
        std::wcout << std::fixed << std::setprecision(4);
        std::wcout << L"=== Risk Register | Variant 7 ===\n";
        std::vector<int> positive_net;
        for (size_t i = 0; i < rows.size(); ++i) {
            std::wcout << rows[i].id << L". " << rows[i].name
                       << L" | delta=" << m[i].delta
                       << L" | acc_price=" << m[i].acceptance_price
                       << L" | net=" << m[i].net << L"\n";
            if (m[i].net > 0.0) {
                positive_net.push_back(rows[i].id);
            }
        }
        std::wcout << L"Positive net indices: [";
        for (size_t i = 0; i < positive_net.size(); ++i) {
            std::wcout << positive_net[i] << (i + 1 < positive_net.size() ? L", " : L"");
        }
        std::wcout << L"]\n\n";

        // Experiment: seasonality threshold q for row 1 after-score so net >= 0
        double q_threshold = rows[1].before - rows[1].cost;
        std::wcout << L"=== Experiment (seasonality threshold q for row 1) ===\n";
        std::wcout << L"Threshold q=" << q_threshold << L"\n";
        RiskRow exp_row = rows[1];
        exp_row.after = q_threshold - 1.0;
        auto exp_m = compute_metrics({rows[0], exp_row, rows[2]});
        std::wcout << L"At after=" << exp_row.after << L" -> net[1]=" << exp_m[1].net << L"\n\n";

        // Boundary test: zero cost
        RiskRow zero_cost = rows[0];
        zero_cost.cost = 0.0;
        auto zm = compute_metrics({zero_cost});
        std::wcout << L"Boundary (cost=0): net=" << zm[0].net << L"\n";

        // Invalid input test
        try {
            RiskRow bad = rows[0];
            bad.cost = -5.0;
            compute_metrics({bad});
        } catch (const std::invalid_argument& ex) {
            std::wstring msg(ex.what(), ex.what() + std::char_traits<char>::length(ex.what()));
            std::wcout << L"Validation passed: " << msg << L"\n";
        }
    } catch (const std::exception& ex) {
        std::wstring msg(ex.what(), ex.what() + std::char_traits<char>::length(ex.what()));
        std::wcerr << L"Error: " << msg << L"\n";
        return 1;
    }
    return 0;
}
