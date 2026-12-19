#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct TreeParams {
    double p_high;
    double gain_high;
    double loss_low;
    double contract;
    double cost_test;
    double p_pos_high;
    double p_pos_low;
};

struct TreeResult {
    double p_pos;
    double p_neg;
    double p_high_pos;
    double p_high_neg;
    double e_launch_pos;
    double e_launch_neg;
    double e_contract;
    double e_launch;
    double e_pilot;
    double max_test_price;
    std::vector<int> argmax;
};

void validate(const TreeParams& tp) {
    auto ok_prob = [](double p) { return std::isfinite(p) && p >= 0.0 && p <= 1.0; };
    if (!ok_prob(tp.p_high) || !ok_prob(tp.p_pos_high) || !ok_prob(tp.p_pos_low)) {
        throw std::invalid_argument("Probabilities must be in [0, 1]");
    }
    if (!std::isfinite(tp.cost_test) || tp.cost_test < 0.0) {
        throw std::invalid_argument("Test cost must be non-negative");
    }
    if (!std::isfinite(tp.gain_high) || !std::isfinite(tp.loss_low) || !std::isfinite(tp.contract)) {
        throw std::invalid_argument("Payoffs must be finite");
    }
}

TreeResult solve_tree(const TreeParams& tp) {
    validate(tp);
    TreeResult r{};
    double p_low = 1.0 - tp.p_high;

    double j_pos_high = tp.p_high * tp.p_pos_high;
    double j_pos_low = p_low * tp.p_pos_low;
    double j_neg_high = tp.p_high * (1.0 - tp.p_pos_high);
    double j_neg_low = p_low * (1.0 - tp.p_pos_low);

    r.p_pos = j_pos_high + j_pos_low;
    r.p_neg = j_neg_high + j_neg_low;

    r.p_high_pos = (r.p_pos > 0.0) ? (j_pos_high / r.p_pos) : 0.0;
    r.p_high_neg = (r.p_neg > 0.0) ? (j_neg_high / r.p_neg) : 0.0;

    r.e_launch_pos = r.p_high_pos * tp.gain_high + (1.0 - r.p_high_pos) * tp.loss_low;
    r.e_launch_neg = r.p_high_neg * tp.gain_high + (1.0 - r.p_high_neg) * tp.loss_low;

    double best_pos = std::max(r.e_launch_pos, tp.contract);
    double best_neg = std::max(r.e_launch_neg, tp.contract);

    r.e_contract = tp.contract;
    r.e_launch = tp.p_high * tp.gain_high + p_low * tp.loss_low;
    double e_pilot_gross = r.p_pos * best_pos + r.p_neg * best_neg;
    r.e_pilot = e_pilot_gross - tp.cost_test;

    double best_no_test = std::max(r.e_contract, r.e_launch);
    r.max_test_price = e_pilot_gross - best_no_test;

    std::vector<double> vals = {r.e_contract, r.e_launch, r.e_pilot};
    double best_val = std::max({vals[0], vals[1], vals[2]});
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(vals[i] - best_val) < 1e-9) {
            r.argmax.push_back(i);
        }
    }
    return r;
}

void print_idx(const std::vector<int>& v) {
    std::wcout << L"[";
    for (size_t i = 0; i < v.size(); ++i) {
        std::wcout << v[i] << (i + 1 < v.size() ? L", " : L"");
    }
    std::wcout << L"]";
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    try {
        TreeParams base{0.62, 34.0, -16.0, 10.0, 3.0, 0.85, 0.35};
        TreeResult r = solve_tree(base);

        std::wcout << std::fixed << std::setprecision(4);
        std::wcout << L"=== Practice 12 | Variant 7 (Decision Tree) ===\n";
        std::wcout << L"P(pos)=" << r.p_pos << L", P(neg)=" << r.p_neg << L"\n";
        std::wcout << L"P(high|pos)=" << r.p_high_pos << L", E(launch|pos)=" << r.e_launch_pos
                   << L" -> " << (r.e_launch_pos >= base.contract ? L"Launch" : L"Contract") << L"\n";
        std::wcout << L"P(high|neg)=" << r.p_high_neg << L", E(launch|neg)=" << r.e_launch_neg
                   << L" -> " << (r.e_launch_neg >= base.contract ? L"Launch" : L"Contract") << L"\n";
        std::wcout << L"E=[Contract, Launch, Pilot]=[" << r.e_contract << L", " << r.e_launch << L", " << r.e_pilot << L"]\n";
        std::wcout << L"Argmax indices: "; print_idx(r.argmax); std::wcout << L"\n";
        std::wcout << L"Max test price (c_max)=" << r.max_test_price << L"\n\n";

        // Boundary test: free test (cost = 0)
        TreeParams free_test = base;
        free_test.cost_test = 0.0;
        TreeResult rf = solve_tree(free_test);
        std::wcout << L"Boundary (cost=0): E_pilot=" << rf.e_pilot << L", Argmax=";
        print_idx(rf.argmax); std::wcout << L"\n";

        // Test above max price (cost = 5)
        TreeParams exp_cost = base;
        exp_cost.cost_test = 5.0;
        TreeResult re = solve_tree(exp_cost);
        std::wcout << L"Experiment (cost=5): E_pilot=" << re.e_pilot << L", Argmax=";
        print_idx(re.argmax); std::wcout << L"\n\n";

        // Invalid input test
        try {
            TreeParams bad = base;
            bad.p_high = 1.2;
            solve_tree(bad);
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
