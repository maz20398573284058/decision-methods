#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Interval {
    double lo;
    double hi;
};

struct AltInterval {
    int id;
    std::wstring name;
    Interval cost;    // min
    Interval quality; // max
    Interval days;    // min
};

void validate_alt(const AltInterval& a) {
    auto check = [](const Interval& iv) {
        if (!std::isfinite(iv.lo) || !std::isfinite(iv.hi) || iv.lo < 0.0 || iv.lo > iv.hi) {
            throw std::invalid_argument("Invalid metric interval");
        }
    };
    check(a.cost);
    check(a.quality);
    check(a.days);
}

// Strict point dominance (using midpoints or point values where lo == hi)
bool dominates_point(const AltInterval& a, const AltInterval& b) {
    double ac = 0.5 * (a.cost.lo + a.cost.hi);
    double aq = 0.5 * (a.quality.lo + a.quality.hi);
    double ad = 0.5 * (a.days.lo + a.days.hi);

    double bc = 0.5 * (b.cost.lo + b.cost.hi);
    double bq = 0.5 * (b.quality.lo + b.quality.hi);
    double bd = 0.5 * (b.days.lo + b.days.hi);

    bool not_worse = (ac <= bc) && (aq >= bq) && (ad <= bd);
    bool strictly_better = (ac < bc) || (aq > bq) || (ad < bd);
    return not_worse && strictly_better;
}

// Possible interval dominance: best(A) vs worst(B)
bool possibly_dominates(const AltInterval& a, const AltInterval& b) {
    double a_best_c = a.cost.lo,    b_worst_c = b.cost.hi;
    double a_best_q = a.quality.hi, b_worst_q = b.quality.lo;
    double a_best_d = a.days.lo,    b_worst_d = b.days.hi;

    bool not_worse = (a_best_c <= b_worst_c) && (a_best_q >= b_worst_q) && (a_best_d <= b_worst_d);
    bool strictly_better = (a_best_c < b_worst_c) || (a_best_q > b_worst_q) || (a_best_d < b_worst_d);
    return not_worse && strictly_better;
}

std::vector<int> pareto_front_point(const std::vector<AltInterval>& alts) {
    std::vector<int> front;
    for (size_t i = 0; i < alts.size(); ++i) {
        bool dominated = false;
        for (size_t j = 0; j < alts.size(); ++j) {
            if (i != j && dominates_point(alts[j], alts[i])) {
                dominated = true;
                break;
            }
        }
        if (!dominated) {
            front.push_back(alts[i].id);
        }
    }
    return front;
}

std::vector<int> pareto_front_interval_possible(const std::vector<AltInterval>& alts) {
    std::vector<int> front;
    for (size_t i = 0; i < alts.size(); ++i) {
        bool dominated = false;
        for (size_t j = 0; j < alts.size(); ++j) {
            if (i != j && possibly_dominates(alts[j], alts[i])) {
                dominated = true;
                break;
            }
        }
        if (!dominated) {
            front.push_back(alts[i].id);
        }
    }
    return front;
}

void print_front(const std::wstring& label, const std::vector<int>& front) {
    std::wcout << label << L": [";
    for (size_t i = 0; i < front.size(); ++i) {
        std::wcout << front[i] << (i + 1 < front.size() ? L", " : L"");
    }
    std::wcout << L"]\n";
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        const std::wstring kTalony = L"\u0422\u0430\u043b\u043e\u043d\u0438";
        const std::wstring kMobilnyi = L"\u041c\u043e\u0431\u0456\u043b\u044c\u043d\u0438\u0439";
        const std::wstring kTerminal = L"\u0422\u0435\u0440\u043c\u0456\u043d\u0430\u043b";
        const std::wstring kKiosk = L"\u041a\u0456\u043e\u0441\u043a";

        std::vector<AltInterval> base = {
            {0, kTalony,   {10.0, 10.0}, {68.0, 68.0}, {3.0, 3.0}},
            {1, kMobilnyi, {27.0, 27.0}, {91.0, 91.0}, {13.0, 13.0}},
            {2, kTerminal, {31.0, 31.0}, {95.0, 95.0}, {10.0, 10.0}},
            {3, kKiosk,    {22.0, 22.0}, {87.0, 87.0}, {8.0, 8.0}}
        };
        for (const auto& a : base) {
            validate_alt(a);
        }

        std::wcout << L"=== Practice 09 | Variant 7 (Pareto Base) ===\n";
        print_front(L"Point Pareto front", pareto_front_point(base));

        std::wcout << L"Dominance matrix (row dominates col):\n";
        for (size_t i = 0; i < base.size(); ++i) {
            std::wcout << base[i].id << L": ";
            for (size_t j = 0; j < base.size(); ++j) {
                int dom = (i != j && dominates_point(base[i], base[j])) ? 1 : 0;
                std::wcout << dom << (j + 1 < base.size() ? L" " : L"");
            }
            std::wcout << L"\n";
        }
        std::wcout << L"\n";

        std::vector<AltInterval> exp_alts = base;
        exp_alts[1].quality = {65.0, 91.0};
        std::wcout << L"=== Experiment (no smartphone: Mobile q=[65, 91]) ===\n";
        print_front(L"Midpoint/point front", pareto_front_point(exp_alts));
        print_front(L"Interval possible front", pareto_front_interval_possible(exp_alts));
        std::wcout << L"\n";

        try {
            AltInterval bad{0, L"Bad", {-1.0, 10.0}, {68.0, 68.0}, {3.0, 3.0}};
            validate_alt(bad);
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
