#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Row {
    int id;
    std::wstring name;
    double cost;
    double quality;
    double days;
};

struct Bounds {
    double min_c;
    double max_c;
    double min_q;
    double max_q;
    double min_t;
    double max_t;
};

struct Scores {
    double c0;
    double c1;
    double c2;
    double total;
};

Bounds compute_bounds(const std::vector<Row>& rows) {
    if (rows.empty()) {
        throw std::invalid_argument("Rows must not be empty");
    }
    Bounds b{rows[0].cost, rows[0].cost, rows[0].quality, rows[0].quality, rows[0].days, rows[0].days};
    for (const auto& r : rows) {
        if (r.cost < 0.0 || r.quality < 0.0 || r.days < 0.0) {
            throw std::invalid_argument("Negative metric");
        }
        b.min_c = std::min(b.min_c, r.cost);
        b.max_c = std::max(b.max_c, r.cost);
        b.min_q = std::min(b.min_q, r.quality);
        b.max_q = std::max(b.max_q, r.quality);
        b.min_t = std::min(b.min_t, r.days);
        b.max_t = std::max(b.max_t, r.days);
    }
    return b;
}

std::vector<double> normalize_weights(const std::vector<double>& raw) {
    if (raw.size() != 3) {
        throw std::invalid_argument("Expected 3 weights");
    }
    double sum = 0.0;
    for (double w : raw) {
        if (w < 0.0) {
            throw std::invalid_argument("Negative weight");
        }
        sum += w;
    }
    if (sum <= 0.0) {
        throw std::invalid_argument("Weight sum must be positive");
    }
    return {raw[0] / sum, raw[1] / sum, raw[2] / sum};
}

double norm_down(double x, double lo, double hi) {
    if (hi == lo) {
        return 0.0;
    }
    return std::max(0.0, std::min(1.0, (hi - x) / (hi - lo)));
}

double norm_up(double x, double lo, double hi) {
    if (hi == lo) {
        return 0.0;
    }
    return std::max(0.0, std::min(1.0, (x - lo) / (hi - lo)));
}

std::vector<Scores> compute_scores(const std::vector<Row>& rows, const Bounds& b, const std::vector<double>& w) {
    std::vector<Scores> out;
    out.reserve(rows.size());
    for (const auto& r : rows) {
        double z0 = norm_down(r.cost, b.min_c, b.max_c);
        double z1 = norm_up(r.quality, b.min_q, b.max_q);
        double z2 = norm_down(r.days, b.min_t, b.max_t);
        double c0 = w[0] * z0;
        double c1 = w[1] * z1;
        double c2 = w[2] * z2;
        out.push_back({c0, c1, c2, c0 + c1 + c2});
    }
    return out;
}

std::vector<int> argmax_indices(const std::vector<Row>& rows, const std::vector<Scores>& s) {
    double best = s[0].total;
    for (const auto& sc : s) {
        best = std::max(best, sc.total);
    }
    std::vector<int> idx;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (std::fabs(s[i].total - best) < 1e-9) {
            idx.push_back(rows[i].id);
        }
    }
    return idx;
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        const std::wstring kTalony = L"\u0422\u0430\u043b\u043e\u043d\u0438";
        const std::wstring kMobilnyi = L"\u041c\u043e\u0431\u0456\u043b\u044c\u043d\u0438\u0439";
        const std::wstring kTerminal = L"\u0422\u0435\u0440\u043c\u0456\u043d\u0430\u043b";
        const std::wstring kKiosk = L"\u041a\u0456\u043e\u0441\u043a";

        std::vector<Row> rows = {
            {0, kTalony, 10.0, 68.0, 3.0},
            {1, kMobilnyi, 27.0, 91.0, 13.0},
            {2, kTerminal, 31.0, 95.0, 10.0},
            {3, kKiosk, 22.0, 87.0, 8.0}
        };

        Bounds b = compute_bounds(rows);
        std::vector<double> w = normalize_weights({2.0, 6.0, 2.0});
        std::vector<Scores> scores = compute_scores(rows, b, w);
        std::vector<int> winners = argmax_indices(rows, scores);

        std::wcout << std::fixed << std::setprecision(4);
        std::wcout << L"=== Practice 05 | Variant 7 ===\n";
        std::wcout << L"Weights: w=[" << w[0] << L", " << w[1] << L", " << w[2] << L"]\n";
        for (size_t i = 0; i < rows.size(); ++i) {
            std::wcout << rows[i].id << L". " << rows[i].name
                       << L" | contrib=[" << scores[i].c0 << L", " << scores[i].c1 << L", " << scores[i].c2 << L"]"
                       << L" | total=" << scores[i].total << L"\n";
        }

        std::wcout << L"Argmax indices: [";
        for (size_t i = 0; i < winners.size(); ++i) {
            std::wcout << winners[i] << (i + 1 < winners.size() ? L", " : L"");
        }
        std::wcout << L"]\n\n";

        std::wcout << L"=== Sensitivity (w1 sweep, w0 = w2 = (1 - w1) / 2) ===\n";
        double min_w1_for_2 = -1.0;
        for (int step = 0; step <= 100; ++step) {
            double w1 = step / 100.0;
            double rest = (1.0 - w1) / 2.0;
            auto sc = compute_scores(rows, b, {rest, w1, rest});
            auto win = argmax_indices(rows, sc);
            if (win.size() == 1 && win[0] == 2 && min_w1_for_2 < 0.0) {
                min_w1_for_2 = w1;
            }
        }
        std::wcout << L"Leader [2] holds for w1 in [" << min_w1_for_2 << L", 1.0000]\n\n";

        try {
            normalize_weights({0.0, 0.0, 0.0});
        } catch (const std::invalid_argument& ex) {
            std::wstring msg(ex.what(), ex.what() + std::char_traits<char>::length(ex.what()));
            std::wcout << L"Validation passed (zero weights): " << msg << L"\n";
        }
    } catch (const std::exception& ex) {
        std::wstring msg(ex.what(), ex.what() + std::char_traits<char>::length(ex.what()));
        std::wcerr << L"Error: " << msg << L"\n";
        return 1;
    }
    return 0;
}
