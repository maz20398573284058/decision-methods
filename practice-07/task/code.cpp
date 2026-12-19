#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using Matrix = std::vector<std::vector<double>>;

void validate_matrix(const Matrix& m) {
    const size_t n = m.size();
    if (n == 0) {
        throw std::invalid_argument("Matrix must not be empty");
    }
    for (size_t i = 0; i < n; ++i) {
        if (m[i].size() != n) {
            throw std::invalid_argument("Matrix must be square");
        }
        for (size_t j = 0; j < n; ++j) {
            if (!(m[i][j] > 0.0) || !std::isfinite(m[i][j])) {
                throw std::invalid_argument("Matrix entries must be positive finite numbers");
            }
        }
    }
}

struct AhpResult {
    std::vector<double> w;
    double lambda_max;
    double ci;
    double cr;
    double max_residual;
};

AhpResult compute_ahp(const Matrix& m, double ri = 0.58) {
    validate_matrix(m);
    const size_t n = m.size();

    std::vector<double> w(n, 0.0);
    double sum_w = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double prod = 1.0;
        for (size_t j = 0; j < n; ++j) {
            prod *= m[i][j];
        }
        w[i] = std::pow(prod, 1.0 / static_cast<double>(n));
        sum_w += w[i];
    }
    for (double& x : w) {
        x /= sum_w;
    }

    std::vector<double> aw(n, 0.0);
    double lambda_max = 0.0;
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            aw[i] += m[i][j] * w[j];
        }
        lambda_max += aw[i] / w[i];
    }
    lambda_max /= static_cast<double>(n);

    double max_res = 0.0;
    for (size_t i = 0; i < n; ++i) {
        max_res = std::max(max_res, std::fabs(aw[i] - lambda_max * w[i]));
    }

    double ci = (n > 1) ? (lambda_max - static_cast<double>(n)) / static_cast<double>(n - 1) : 0.0;
    double cr = (ri > 0.0) ? (ci / ri) : 0.0;

    return {w, lambda_max, ci, cr, max_res};
}

void run_scenario(
    const std::wstring& title,
    const std::vector<std::wstring>& names,
    const Matrix& local_scores,
    const Matrix& pairwise
) {
    AhpResult res = compute_ahp(pairwise, 0.58);

    std::wcout << L"=== " << title << L" ===\n";
    std::wcout << std::fixed << std::setprecision(6);
    std::wcout << L"Weights: w=[" << res.w[0] << L", " << res.w[1] << L", " << res.w[2] << L"]\n";
    std::wcout << L"lambda_max=" << res.lambda_max << L" | CI=" << res.ci
               << L" | CR=" << res.cr << L" | residual=" << res.max_residual << L"\n";
    std::wcout << L"Consistent (CR < 0.10): " << (res.cr < 0.10 ? L"YES" : L"NO (revise)") << L"\n";

    std::vector<double> global(names.size(), 0.0);
    double best = -1.0;
    for (size_t i = 0; i < names.size(); ++i) {
        for (size_t j = 0; j < res.w.size(); ++j) {
            global[i] += local_scores[i][j] * res.w[j];
        }
        best = std::max(best, global[i]);
        std::wcout << i << L". " << names[i] << L" | global=" << global[i] << L"\n";
    }

    std::wcout << L"Argmax indices: [";
    bool first = true;
    for (size_t i = 0; i < names.size(); ++i) {
        if (std::fabs(global[i] - best) < 1e-9) {
            std::wcout << (first ? L"" : L", ") << i;
            first = false;
        }
    }
    std::wcout << L"]\n\n";
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        const std::vector<std::wstring> names = {
            L"\u0422\u0430\u043b\u043e\u043d\u0438",
            L"\u041c\u043e\u0431\u0456\u043b\u044c\u043d\u0438\u0439",
            L"\u0422\u0435\u0440\u043c\u0456\u043d\u0430\u043b"
        };

        Matrix local_scores = {
            {0.2, 0.2, 0.2},
            {0.6, 0.4, 0.5},
            {0.2, 0.4, 0.3}
        };

        // Parameters [2, 5, 3]
        Matrix base_a = {
            {1.0,       2.0,       5.0},
            {0.5,       1.0,       3.0},
            {1.0 / 5.0, 1.0 / 3.0, 1.0}
        };
        run_scenario(L"Practice 07 | Variant 7 (Base [2, 5, 3])", names, local_scores, base_a);

        // Experiment: change pair (0, 1) -> [0.5, 5, 3]
        Matrix exp_a = {
            {1.0,       0.5,       5.0},
            {2.0,       1.0,       3.0},
            {1.0 / 5.0, 1.0 / 3.0, 1.0}
        };
        run_scenario(L"Experiment (no smartphone: a01=0.5)", names, local_scores, exp_a);

        // Boundary test: perfectly consistent [2, 6, 3]
        Matrix consistent_a = {
            {1.0,       2.0,       6.0},
            {0.5,       1.0,       3.0},
            {1.0 / 6.0, 1.0 / 3.0, 1.0}
        };
        run_scenario(L"Boundary test (perfect consistency [2, 6, 3])", names, local_scores, consistent_a);

        // Invalid input test
        try {
            Matrix bad = {{1.0, 0.0}, {2.0, 1.0}};
            compute_ahp(bad);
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
