#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

struct Alt2D {
    int id;
    std::wstring name;
    double x0;
    double x1;
};

void validate(const std::vector<Alt2D>& alts, double q) {
    if (alts.empty()) {
        throw std::invalid_argument("Alternatives must not be empty");
    }
    if (!(q >= 0.0 && q <= 1.0) || !std::isfinite(q)) {
        throw std::invalid_argument("q must be in [0, 1]");
    }
    for (const auto& a : alts) {
        if (!std::isfinite(a.x0) || !std::isfinite(a.x1) ||
            a.x0 < 0.0 || a.x0 > 1.0 || a.x1 < 0.0 || a.x1 > 1.0) {
            throw std::invalid_argument("Matrix values must be in [0, 1]");
        }
    }
}

double score_at(const Alt2D& a, double q) {
    return q * a.x0 + (1.0 - q) * a.x1;
}

std::vector<int> argmax_at(const std::vector<Alt2D>& alts, double q) {
    double best = score_at(alts[0], q);
    for (const auto& a : alts) {
        best = std::max(best, score_at(a, q));
    }
    std::vector<int> out;
    for (const auto& a : alts) {
        if (std::fabs(score_at(a, q) - best) < 1e-9) {
            out.push_back(a.id);
        }
    }
    return out;
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        const std::vector<Alt2D> alts = {
            {0, L"\u0422\u0430\u043b\u043e\u043d\u0438",    0.20, 0.95},
            {1, L"\u041c\u043e\u0431\u0456\u043b\u044c\u043d\u0438\u0439", 0.90, 0.10},
            {2, L"\u0422\u0435\u0440\u043c\u0456\u043d\u0430\u043b", 0.65, 0.55}
        };
        const double q = 0.57;
        validate(alts, q);

        std::wcout << std::fixed << std::setprecision(6);
        std::wcout << L"=== Lab 14 | Variant 7 (q=" << q << L") ===\n";
        for (const auto& a : alts) {
            std::wcout << a.id << L". " << a.name << L" | S(q)=" << score_at(a, q) << L"\n";
        }
        auto leaders = argmax_at(alts, q);
        std::wcout << L"Argmax at q: [";
        for (size_t i = 0; i < leaders.size(); ++i) {
            std::wcout << leaders[i] << (i + 1 < leaders.size() ? L", " : L"");
        }
        std::wcout << L"]\n\n";

        std::vector<std::tuple<int, int, double>> intersections;
        for (size_t i = 0; i < alts.size(); ++i) {
            for (size_t j = i + 1; j < alts.size(); ++j) {
                double da = alts[i].x0 - alts[i].x1;
                double db = alts[j].x0 - alts[j].x1;
                double denom = da - db;
                if (std::fabs(denom) > 1e-12) {
                    double q_star = (alts[j].x1 - alts[i].x1) / denom;
                    if (q_star >= 0.0 && q_star <= 1.0) {
                        intersections.emplace_back(alts[i].id, alts[j].id, q_star);
                    }
                }
            }
        }
        std::sort(intersections.begin(), intersections.end(),
                  [](const auto& lhs, const auto& rhs) { return std::get<2>(lhs) < std::get<2>(rhs); });

        std::wcout << L"Intersections [i, j, q*]: [";
        for (size_t k = 0; k < intersections.size(); ++k) {
            std::wcout << L"[" << std::get<0>(intersections[k]) << L", "
                       << std::get<1>(intersections[k]) << L", "
                       << std::get<2>(intersections[k]) << L"]"
                       << (k + 1 < intersections.size() ? L", " : L"");
        }
        std::wcout << L"]\n\n";

        double min_gap = 1e9;
        double min_gap_q = 0.0;
        for (int step = 0; step <= 1000; ++step) {
            double qt = step / 1000.0;
            std::vector<double> vals;
            vals.reserve(alts.size());
            for (const auto& a : alts) {
                vals.push_back(score_at(a, qt));
            }
            std::sort(vals.begin(), vals.end(), std::greater<double>());
            double gap = vals[0] - vals[1];
            if (gap < min_gap) {
                min_gap = gap;
                min_gap_q = qt;
            }
        }
        std::wcout << L"Envelope min gap on [0, 1]: " << min_gap << L" at q=" << min_gap_q << L"\n\n";

        double lo = std::max(0.0, q - 0.1);
        double hi = std::min(1.0, q + 0.1);
        std::wcout << L"=== Experiment (q in [" << lo << L", " << hi << L"]) ===\n";
        std::vector<int> prev;
        for (int step = 0; step <= 20; ++step) {
            double qt = lo + (hi - lo) * (step / 20.0);
            auto cur = argmax_at(alts, qt);
            if (cur != prev) {
                std::wcout << L"q=" << std::setprecision(4) << qt << L" -> leader=[";
                for (size_t i = 0; i < cur.size(); ++i) {
                    std::wcout << cur[i] << (i + 1 < cur.size() ? L", " : L"");
                }
                std::wcout << L"]\n";
                prev = cur;
            }
        }
        std::wcout << std::setprecision(6) << L"\n";

        std::wcout << L"Boundary q=0.0 leader=[" << argmax_at(alts, 0.0)[0] << L"]"
                   << L", q=1.0 leader=[" << argmax_at(alts, 1.0)[0] << L"]\n";
        try {
            validate(alts, -0.1);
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
