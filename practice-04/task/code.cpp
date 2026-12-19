#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Row {
    int id;
    std::string name;
    double cost;    // min-better (down)
    double quality; // max-better (up)
    double days;    // min-better (down)
};

struct Bounds {
    double min_c, max_c;
    double min_q, max_q;
    double min_t, max_t;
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

double norm_down(double x, double lo, double hi) {
    if (hi == lo) return 0.0;
    return std::clamp((hi - x) / (hi - lo), 0.0, 1.0);
}

double norm_up(double x, double lo, double hi) {
    if (hi == lo) return 0.0;
    return std::clamp((x - lo) / (hi - lo), 0.0, 1.0);
}

void print_normalized(const std::string& title, const std::vector<Row>& rows, const Bounds& b) {
    std::cout << "=== " << title << " ===\n";
    std::cout << "Constant cols: "
              << "cost=" << (b.min_c == b.max_c ? "YES" : "NO") << ", "
              << "quality=" << (b.min_q == b.max_q ? "YES" : "NO") << ", "
              << "days=" << (b.min_t == b.max_t ? "YES" : "NO") << "\n";
    std::cout << std::fixed << std::setprecision(4);
    for (const auto& r : rows) {
        double zc = norm_down(r.cost, b.min_c, b.max_c);
        double zq = norm_up(r.quality, b.min_q, b.max_q);
        double zt = norm_down(r.days, b.min_t, b.max_t);
        std::cout << r.id << ". " << r.name
                  << " | z=[" << zc << ", " << zq << ", " << zt << "]\n";
    }
    std::cout << "\n";
}

int main() {
    try {
        std::vector<Row> base = {
            {0, "Талони", 10.0, 68.0, 3.0},
            {1, "Мобільний", 27.0, 91.0, 13.0},
            {2, "Термінал", 31.0, 95.0, 10.0},
            {3, "Kiosk", 22.0, 87.0, 8.0}
        };

        Bounds base_bounds = compute_bounds(base);
        print_normalized("Base relative bounds", base, base_bounds);

        // R3: новий кандидат при фіксованих та відносних межах
        std::vector<Row> with_cand = base;
        with_cand.push_back({4, "Автомат", 20.0, 85.0, 7.0});
        print_normalized("Candidate with FIXED base bounds", with_cand, base_bounds);
        print_normalized("Candidate with RELATIVE bounds", with_cand, compute_bounds(with_cand));

        // R5: експеримент (немає смартфона -> Мобільний q=68 + екстремальний рядок)
        std::vector<Row> exp_rows = {
            {0, "Талони", 10.0, 68.0, 3.0},
            {1, "Мобільний", 27.0, 68.0, 13.0},
            {2, "Термінал", 31.0, 95.0, 10.0},
            {3, "Kiosk", 22.0, 87.0, 8.0},
            {4, "Екстремум", 45.0, 50.0, 20.0}
        };
        print_normalized("Experiment (no smartphone + extreme row)", exp_rows, compute_bounds(exp_rows));

        // R4: помилковий випадок
        try {
            std::vector<Row> bad = {{0, "Bad", -1.0, 80.0, 5.0}};
            compute_bounds(bad);
        } catch (const std::invalid_argument& ex) {
            std::cout << "Validation passed: " << ex.what() << "\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
