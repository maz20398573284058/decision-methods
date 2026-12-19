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

struct Params {
    double c_max;
    double q_min;
    double w0_raw;
    double w1_raw;
    double w2_raw;
    double t_max;
};

struct ScoreRow {
    int id;
    std::wstring name;
    double z0;
    double z1;
    double z2;
    double c0;
    double c1;
    double c2;
    double total;
};

void validate_inputs(const std::vector<Row>& rows, const Params& p) {
    if (rows.empty()) {
        throw std::invalid_argument("Rows must not be empty");
    }
    if (p.c_max <= 0.0 || p.t_max <= 0.0 || p.q_min < 0.0 || p.q_min >= 100.0) {
        throw std::invalid_argument("Invalid anchor bounds");
    }
    if (p.w0_raw < 0.0 || p.w1_raw < 0.0 || p.w2_raw < 0.0 || (p.w0_raw + p.w1_raw + p.w2_raw) <= 0.0) {
        throw std::invalid_argument("Weight sum must be positive");
    }
    for (const auto& r : rows) {
        if (r.cost < 0.0 || r.quality < 0.0 || r.days < 0.0) {
            throw std::invalid_argument("Negative metric");
        }
    }
}

std::vector<ScoreRow> run_model(const std::wstring& title, const std::vector<Row>& rows, const Params& p) {
    validate_inputs(rows, p);

    double w_sum = p.w0_raw + p.w1_raw + p.w2_raw;
    double w0 = p.w0_raw / w_sum;
    double w1 = p.w1_raw / w_sum;
    double w2 = p.w2_raw / w_sum;

    std::wcout << L"=== " << title << L" ===\n";
    std::wcout << std::fixed << std::setprecision(4);
    std::wcout << L"Thresholds: c_max=" << p.c_max << L", q_min=" << p.q_min << L", t_max=" << p.t_max << L"\n";
    std::wcout << L"Weights: w=[" << w0 << L", " << w1 << L", " << w2 << L"]\n";

    std::vector<ScoreRow> admitted;
    for (const auto& r : rows) {
        bool ok_c = (r.cost <= p.c_max);
        bool ok_q = (r.quality >= p.q_min);
        bool ok_t = (r.days <= p.t_max);
        if (ok_c && ok_q && ok_t) {
            double z0 = std::max(0.0, std::min(1.0, (p.c_max - r.cost) / p.c_max));
            double z1 = std::max(0.0, std::min(1.0, (r.quality - p.q_min) / (100.0 - p.q_min)));
            double z2 = std::max(0.0, std::min(1.0, (p.t_max - r.days) / p.t_max));
            double c0 = w0 * z0;
            double c1 = w1 * z1;
            double c2 = w2 * z2;
            admitted.push_back({r.id, r.name, z0, z1, z2, c0, c1, c2, c0 + c1 + c2});
            std::wcout << r.id << L". " << r.name << L" | ADMITTED | contrib=["
                       << c0 << L", " << c1 << L", " << c2 << L"] | total=" << (c0 + c1 + c2) << L"\n";
        } else {
            std::wcout << r.id << L". " << r.name << L" | REJECTED (";
            bool first = true;
            if (!ok_c) {
                std::wcout << L"cost>" << p.c_max;
                first = false;
            }
            if (!ok_q) {
                std::wcout << (first ? L"" : L", ") << L"quality<" << p.q_min;
                first = false;
            }
            if (!ok_t) {
                std::wcout << (first ? L"" : L", ") << L"days>" << p.t_max;
            }
            std::wcout << L")\n";
        }
    }

    if (admitted.empty()) {
        std::wcout << L"Argmax indices: []\n\n";
        return admitted;
    }

    double best = admitted[0].total;
    for (const auto& s : admitted) {
        best = std::max(best, s.total);
    }

    std::wcout << L"Argmax indices: [";
    bool first = true;
    for (const auto& s : admitted) {
        if (std::fabs(s.total - best) < 1e-9) {
            std::wcout << (first ? L"" : L", ") << s.id;
            first = false;
        }
    }
    std::wcout << L"]\n\n";
    return admitted;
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
        Params p{25.0, 80.0, 4.0, 4.0, 2.0, 18.0};

        run_model(L"Practice 06 | Variant 7 (Base)", rows, p);

        std::vector<Row> exp_rows = rows;
        exp_rows[1].quality = 65.0;
        run_model(L"Experiment (no smartphone: Mobile q=65)", exp_rows, p);

        Params strict_p{15.0, 80.0, 4.0, 4.0, 2.0, 18.0};
        run_model(L"Boundary test (strict thresholds -> empty)", rows, strict_p);

        try {
            Params bad_p{25.0, 80.0, 0.0, 0.0, 0.0, 18.0};
            run_model(L"Invalid weights", rows, bad_p);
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
