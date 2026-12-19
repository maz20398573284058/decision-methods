#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct AltRisk {
    int id;
    std::wstring name;
    std::vector<double> payoffs;
    double ev;
    double var;
    double tail_prob;
};

void validate_pmf(const std::vector<double>& p, size_t n_scenarios) {
    if (p.size() != n_scenarios) {
        throw std::invalid_argument("PMF size must match scenario count");
    }
    double sum = 0.0;
    for (double x : p) {
        if (!(x >= 0.0) || !std::isfinite(x)) {
            throw std::invalid_argument("Probability must be non-negative finite");
        }
        sum += x;
    }
    if (std::fabs(sum - 1.0) > 1e-6) {
        throw std::invalid_argument("PMF must sum to 1");
    }
}

std::vector<AltRisk> evaluate_risk(
    const std::vector<int>& ids,
    const std::vector<std::wstring>& names,
    const std::vector<std::vector<double>>& matrix,
    const std::vector<double>& p,
    double loss_threshold
) {
    if (matrix.empty() || ids.size() != matrix.size() || names.size() != matrix.size()) {
        throw std::invalid_argument("Invalid matrix dimensions");
    }
    const size_t s_cnt = matrix[0].size();
    validate_pmf(p, s_cnt);

    std::vector<AltRisk> res;
    res.reserve(matrix.size());
    for (size_t i = 0; i < matrix.size(); ++i) {
        if (matrix[i].size() != s_cnt) {
            throw std::invalid_argument("Ragged payoff matrix");
        }
        double ev = 0.0;
        double tail = 0.0;
        for (size_t s = 0; s < s_cnt; ++s) {
            if (!std::isfinite(matrix[i][s])) {
                throw std::invalid_argument("Payoff must be finite");
            }
            ev += p[s] * matrix[i][s];
            if (matrix[i][s] < loss_threshold) {
                tail += p[s];
            }
        }
        double var = 0.0;
        for (size_t s = 0; s < s_cnt; ++s) {
            double d = matrix[i][s] - ev;
            var += p[s] * d * d;
        }
        res.push_back({ids[i], names[i], matrix[i], ev, var, tail});
    }
    return res;
}

double compute_evpi(const std::vector<std::vector<double>>& matrix, const std::vector<double>& p, const std::vector<AltRisk>& eval) {
    const size_t n = matrix.size();
    const size_t s_cnt = p.size();
    double ev_pi = 0.0;
    for (size_t s = 0; s < s_cnt; ++s) {
        double best_s = matrix[0][s];
        for (size_t i = 1; i < n; ++i) {
            best_s = std::max(best_s, matrix[i][s]);
        }
        ev_pi += p[s] * best_s;
    }
    double max_ev = eval[0].ev;
    for (const auto& r : eval) {
        max_ev = std::max(max_ev, r.ev);
    }
    return ev_pi - max_ev;
}

std::vector<int> argmax_ev(const std::vector<AltRisk>& eval) {
    double best = eval[0].ev;
    for (const auto& r : eval) {
        best = std::max(best, r.ev);
    }
    std::vector<int> idx;
    for (const auto& r : eval) {
        if (std::fabs(r.ev - best) < 1e-9) {
            idx.push_back(r.id);
        }
    }
    return idx;
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        const std::vector<int> ids = {0, 1, 2};
        const std::vector<std::wstring> names = {
            L"\u0429\u043e\u0433\u043e\u0434\u0438\u043d\u0438",
            L"\u041f\u0435\u0440\u0435\u0434\u043f\u043b\u0430\u0442\u0430",
            L"\u041f\u0440\u0438\u0432\u0430\u0442\u043d\u0438\u0439"
        };
        const std::vector<std::vector<double>> matrix = {
            {16.0, 20.0, 19.0},
            {13.0, 22.0, 27.0},
            {6.0,  23.0, 34.0}
        };
        const std::vector<double> p = {0.5, 0.3, 0.2};
        const double loss_threshold = 15.0;

        auto base_eval = evaluate_risk(ids, names, matrix, p, loss_threshold);
        double evpi = compute_evpi(matrix, p, base_eval);
        auto winners = argmax_ev(base_eval);

        std::wcout << std::fixed << std::setprecision(4);
        std::wcout << L"=== Practice 10 | Variant 7 (Risk Base) ===\n";
        for (const auto& r : base_eval) {
            std::wcout << r.id << L". " << r.name
                       << L" | EV=" << r.ev
                       << L" | Var=" << r.var
                       << L" | P(x<15)=" << r.tail_prob << L"\n";
        }
        std::wcout << L"EVPI=" << evpi << L" | Argmax indices: [";
        for (size_t i = 0; i < winners.size(); ++i) {
            std::wcout << winners[i] << (i + 1 < winners.size() ? L", " : L"");
        }
        std::wcout << L"]\n\n";

        // Experiment: vary p1 with fixed ratio p0 : p2 = 5 : 2
        std::wcout << L"=== Experiment (p1 sweep, p0:p2 = 5:2) ===\n";
        int prev_leader = -1;
        for (int step = 0; step <= 100; step += 5) {
            double p1 = step / 100.0;
            double rem = 1.0 - p1;
            std::vector<double> p_exp = {rem * (5.0 / 7.0), p1, rem * (2.0 / 7.0)};
            auto ev_exp = evaluate_risk(ids, names, matrix, p_exp, loss_threshold);
            auto win_exp = argmax_ev(ev_exp);
            int leader = win_exp.empty() ? -1 : win_exp[0];
            if (leader != prev_leader) {
                std::wcout << L"p1=" << p1 << L" -> p=[" << p_exp[0] << L", " << p_exp[1] << L", " << p_exp[2]
                           << L"] | EV=[" << ev_exp[0].ev << L", " << ev_exp[1].ev << L", " << ev_exp[2].ev
                           << L"] | leader=[" << leader << L"]\n";
                prev_leader = leader;
            }
        }
        std::wcout << L"\n";

        // Boundary test: degenerate PMF
        auto deg = evaluate_risk(ids, names, matrix, {1.0, 0.0, 0.0}, loss_threshold);
        std::wcout << L"Boundary (p=[1,0,0]): Var[0]=" << deg[0].var << L", Var[1]=" << deg[1].var << L"\n";

        // Invalid input test
        try {
            evaluate_risk(ids, names, matrix, {0.5, 0.3, 0.3}, loss_threshold);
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
