#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct UncertaintyResult {
    std::vector<double> mins;
    std::vector<double> maxs;
    std::vector<double> max_regret;
    std::vector<double> hurwicz;
    std::vector<double> laplace;
    std::vector<int> wald_leaders;
    std::vector<int> savage_leaders;
    std::vector<int> hurwicz_leaders;
    std::vector<int> laplace_leaders;
};

void validate(const std::vector<std::vector<double>>& m, double alpha) {
    if (m.empty() || m[0].empty()) {
        throw std::invalid_argument("Matrix must not be empty");
    }
    if (!(alpha >= 0.0 && alpha <= 1.0) || !std::isfinite(alpha)) {
        throw std::invalid_argument("Alpha must be in [0, 1]");
    }
    const size_t cols = m[0].size();
    for (const auto& row : m) {
        if (row.size() != cols) {
            throw std::invalid_argument("Ragged matrix");
        }
        for (double x : row) {
            if (!std::isfinite(x)) {
                throw std::invalid_argument("Non-finite payoff");
            }
        }
    }
}

std::vector<int> argmax_vec(const std::vector<double>& v) {
    double best = v[0];
    for (double x : v) {
        best = std::max(best, x);
    }
    std::vector<int> out;
    for (size_t i = 0; i < v.size(); ++i) {
        if (std::fabs(v[i] - best) < 1e-9) {
            out.push_back(static_cast<int>(i));
        }
    }
    return out;
}

std::vector<int> argmin_vec(const std::vector<double>& v) {
    double best = v[0];
    for (double x : v) {
        best = std::min(best, x);
    }
    std::vector<int> out;
    for (size_t i = 0; i < v.size(); ++i) {
        if (std::fabs(v[i] - best) < 1e-9) {
            out.push_back(static_cast<int>(i));
        }
    }
    return out;
}

UncertaintyResult solve_uncertainty(const std::vector<std::vector<double>>& m, double alpha) {
    validate(m, alpha);
    const size_t rows = m.size();
    const size_t cols = m[0].size();

    std::vector<double> col_max(cols, m[0][0]);
    for (size_t j = 0; j < cols; ++j) {
        for (size_t i = 0; i < rows; ++i) {
            col_max[j] = std::max(col_max[j], m[i][j]);
        }
    }

    UncertaintyResult r;
    r.mins.assign(rows, 0.0);
    r.maxs.assign(rows, 0.0);
    r.max_regret.assign(rows, 0.0);
    r.hurwicz.assign(rows, 0.0);
    r.laplace.assign(rows, 0.0);

    for (size_t i = 0; i < rows; ++i) {
        double lo = m[i][0];
        double hi = m[i][0];
        double sum = 0.0;
        double mr = 0.0;
        for (size_t j = 0; j < cols; ++j) {
            lo = std::min(lo, m[i][j]);
            hi = std::max(hi, m[i][j]);
            sum += m[i][j];
            mr = std::max(mr, col_max[j] - m[i][j]);
        }
        r.mins[i] = lo;
        r.maxs[i] = hi;
        r.max_regret[i] = mr;
        r.hurwicz[i] = alpha * hi + (1.0 - alpha) * lo;
        r.laplace[i] = sum / static_cast<double>(cols);
    }

    r.wald_leaders = argmax_vec(r.mins);
    r.savage_leaders = argmin_vec(r.max_regret);
    r.hurwicz_leaders = argmax_vec(r.hurwicz);
    r.laplace_leaders = argmax_vec(r.laplace);
    return r;
}

void print_vec_idx(const std::vector<int>& v) {
    std::wcout << L"[";
    for (size_t i = 0; i < v.size(); ++i) {
        std::wcout << v[i] << (i + 1 < v.size() ? L", " : L"");
    }
    std::wcout << L"]";
}

void print_report(
    const std::wstring& title,
    const std::vector<std::wstring>& names,
    const UncertaintyResult& r,
    double alpha
) {
    std::wcout << L"=== " << title << L" (alpha=" << alpha << L") ===\n";
    std::wcout << std::fixed << std::setprecision(4);
    for (size_t i = 0; i < names.size(); ++i) {
        std::wcout << i << L". " << names[i]
                   << L" | min=" << r.mins[i]
                   << L" | max=" << r.maxs[i]
                   << L" | regret=" << r.max_regret[i]
                   << L" | H=" << r.hurwicz[i]
                   << L" | L=" << r.laplace[i] << L"\n";
    }
    std::wcout << L"Leaders [Wald, Savage, Hurwicz, Laplace]: [";
    print_vec_idx(r.wald_leaders); std::wcout << L", ";
    print_vec_idx(r.savage_leaders); std::wcout << L", ";
    print_vec_idx(r.hurwicz_leaders); std::wcout << L", ";
    print_vec_idx(r.laplace_leaders); std::wcout << L"]\n\n";
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        const std::vector<std::wstring> names = {
            L"\u0429\u043e\u0433\u043e\u0434\u0438\u043d\u0438",
            L"\u041f\u0435\u0440\u0435\u0434\u043f\u043b\u0430\u0442\u0430",
            L"\u041f\u0440\u0438\u0432\u0430\u0442\u043d\u0438\u0439"
        };

        const std::vector<std::vector<double>> base = {
            {16.0, 20.0, 19.0},
            {13.0, 22.0, 27.0},
            {6.0,  23.0, 34.0}
        };

        double alpha = 0.42;
        print_report(L"Practice 11 | Variant 7 (Base)", names, solve_uncertainty(base, alpha), alpha);

        // Alpha switch thresholds
        std::wcout << L"=== Hurwicz switch thresholds ===\n";
        std::vector<int> prev = solve_uncertainty(base, 0.0).hurwicz_leaders;
        std::wcout << L"alpha=0.00 -> "; print_vec_idx(prev); std::wcout << L"\n";
        for (int step = 1; step <= 100; ++step) {
            double a = step / 100.0;
            auto cur = solve_uncertainty(base, a).hurwicz_leaders;
            if (cur != prev) {
                std::wcout << L"alpha=" << std::fixed << std::setprecision(2) << a << L" -> ";
                print_vec_idx(cur);
                std::wcout << L"\n";
                prev = cur;
            }
        }
        std::wcout << L"\n";

        // Experiment: add 4th scenario S3
        const std::vector<std::vector<double>> exp_m = {
            {16.0, 20.0, 19.0, 18.0},
            {13.0, 22.0, 27.0, 17.0},
            {6.0,  23.0, 34.0, 14.0}
        };
        print_report(L"Experiment (+ scenario S3)", names, solve_uncertainty(exp_m, alpha), alpha);

        // Invalid input test
        try {
            solve_uncertainty(base, 1.5);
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
