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

struct TopsisResult {
    std::vector<std::vector<double>> norm;
    std::vector<std::vector<double>> weighted;
    std::vector<double> ideal_best;
    std::vector<double> ideal_worst;
    std::vector<double> d_pos;
    std::vector<double> d_neg;
    std::vector<double> closeness;
    std::vector<int> argmax;
    double gap;
};

TopsisResult run_topsis(const std::vector<Row>& rows, const std::vector<double>& raw_weights) {
    if (rows.empty()) {
        throw std::invalid_argument("Rows must not be empty");
    }
    if (raw_weights.size() != 3) {
        throw std::invalid_argument("Expected 3 weights");
    }

    double w_sum = 0.0;
    for (double w : raw_weights) {
        if (!(w >= 0.0) || !std::isfinite(w)) {
            throw std::invalid_argument("Invalid weight");
        }
        w_sum += w;
    }
    if (!(w_sum > 0.0)) {
        throw std::invalid_argument("Weight sum must be positive");
    }

    std::vector<double> w = {raw_weights[0] / w_sum, raw_weights[1] / w_sum, raw_weights[2] / w_sum};
    const size_t n = rows.size();

    std::vector<double> denom(3, 0.0);
    for (const auto& r : rows) {
        if (!(r.cost >= 0.0) || !(r.quality >= 0.0) || !(r.days >= 0.0) ||
            !std::isfinite(r.cost) || !std::isfinite(r.quality) || !std::isfinite(r.days)) {
            throw std::invalid_argument("Metrics must be non-negative finite numbers");
        }
        denom[0] += r.cost * r.cost;
        denom[1] += r.quality * r.quality;
        denom[2] += r.days * r.days;
    }
    for (double& d : denom) {
        d = std::sqrt(d);
        if (!(d > 0.0)) {
            throw std::invalid_argument("Column norm must be positive");
        }
    }

    TopsisResult res;
    res.norm.assign(n, std::vector<double>(3, 0.0));
    res.weighted.assign(n, std::vector<double>(3, 0.0));

    for (size_t i = 0; i < n; ++i) {
        res.norm[i][0] = rows[i].cost / denom[0];
        res.norm[i][1] = rows[i].quality / denom[1];
        res.norm[i][2] = rows[i].days / denom[2];

        res.weighted[i][0] = w[0] * res.norm[i][0];
        res.weighted[i][1] = w[1] * res.norm[i][1];
        res.weighted[i][2] = w[2] * res.norm[i][2];
    }

    // Criteria directions: 0=cost (min), 1=quality (max), 2=days (min)
    res.ideal_best = {res.weighted[0][0], res.weighted[0][1], res.weighted[0][2]};
    res.ideal_worst = res.ideal_best;

    for (size_t i = 1; i < n; ++i) {
        res.ideal_best[0] = std::min(res.ideal_best[0], res.weighted[i][0]);
        res.ideal_worst[0] = std::max(res.ideal_worst[0], res.weighted[i][0]);

        res.ideal_best[1] = std::max(res.ideal_best[1], res.weighted[i][1]);
        res.ideal_worst[1] = std::min(res.ideal_worst[1], res.weighted[i][1]);

        res.ideal_best[2] = std::min(res.ideal_best[2], res.weighted[i][2]);
        res.ideal_worst[2] = std::max(res.ideal_worst[2], res.weighted[i][2]);
    }

    res.d_pos.assign(n, 0.0);
    res.d_neg.assign(n, 0.0);
    res.closeness.assign(n, 0.0);

    std::vector<double> sorted_c;
    sorted_c.reserve(n);
    double max_c = -1.0;

    for (size_t i = 0; i < n; ++i) {
        double sp = 0.0;
        double sn = 0.0;
        for (size_t j = 0; j < 3; ++j) {
            double dp = res.weighted[i][j] - res.ideal_best[j];
            double dn = res.weighted[i][j] - res.ideal_worst[j];
            sp += dp * dp;
            sn += dn * dn;
        }
        res.d_pos[i] = std::sqrt(sp);
        res.d_neg[i] = std::sqrt(sn);
        double total = res.d_pos[i] + res.d_neg[i];
        res.closeness[i] = (total > 0.0) ? (res.d_neg[i] / total) : 0.0;
        max_c = std::max(max_c, res.closeness[i]);
        sorted_c.push_back(res.closeness[i]);
    }

    for (size_t i = 0; i < n; ++i) {
        if (std::fabs(res.closeness[i] - max_c) < 1e-12) {
            res.argmax.push_back(rows[i].id);
        }
    }

    std::sort(sorted_c.begin(), sorted_c.end(), std::greater<double>());
    res.gap = (n >= 2) ? (sorted_c[0] - sorted_c[1]) : 0.0;
    return res;
}

void print_result(const std::wstring& title, const std::vector<Row>& rows, const TopsisResult& r) {
    std::wcout << L"=== " << title << L" ===\n";
    std::wcout << std::fixed << std::setprecision(6);
    std::wcout << L"A+ = [" << r.ideal_best[0] << L", " << r.ideal_best[1] << L", " << r.ideal_best[2] << L"]\n";
    std::wcout << L"A- = [" << r.ideal_worst[0] << L", " << r.ideal_worst[1] << L", " << r.ideal_worst[2] << L"]\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        std::wcout << rows[i].id << L". " << rows[i].name
                   << L" | D+=" << r.d_pos[i]
                   << L" | D-=" << r.d_neg[i]
                   << L" | C=" << r.closeness[i] << L"\n";
    }
    std::wcout << L"Argmax indices: [";
    for (size_t i = 0; i < r.argmax.size(); ++i) {
        std::wcout << r.argmax[i] << (i + 1 < r.argmax.size() ? L", " : L"");
    }
    std::wcout << L"] | gap=" << r.gap << L"\n\n";
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        const std::wstring kTalony = L"\u0422\u0430\u043b\u043e\u043d\u0438";
        const std::wstring kMobilnyi = L"\u041c\u043e\u0431\u0456\u043b\u044c\u043d\u0438\u0439";
        const std::wstring kTerminal = L"\u0422\u0435\u0440\u043c\u0456\u043d\u0430\u043b";
        const std::wstring kKiosk = L"\u041a\u0456\u043e\u0441\u043a";

        std::vector<Row> base = {
            {0, kTalony, 10.0, 68.0, 3.0},
            {1, kMobilnyi, 27.0, 91.0, 13.0},
            {2, kTerminal, 31.0, 95.0, 10.0},
            {3, kKiosk, 22.0, 87.0, 8.0}
        };
        std::vector<double> w = {2.0, 4.0, 4.0};

        TopsisResult base_res = run_topsis(base, w);
        print_result(L"Practice 08 | Variant 7 (TOPSIS Base)", base, base_res);

        std::vector<Row> exp_rows = base;
        exp_rows[1].quality = 65.0;
        TopsisResult exp_res = run_topsis(exp_rows, w);
        print_result(L"Experiment (no smartphone: Mobile q=65)", exp_rows, exp_res);

        try {
            std::vector<Row> bad = {{0, L"Bad", -10.0, 68.0, 3.0}};
            run_topsis(bad, w);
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
