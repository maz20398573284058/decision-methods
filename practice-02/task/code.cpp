#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Alternative {
    int id;
    std::string name;
    double cost;
    double quality;
    double days;
};

struct Bounds {
    double b;
    double q;
    double t;
};

struct Result {
    int id;
    std::string name;
    bool ok;
    double sb;
    double sq;
    double st;
    double db;
    double dq;
    double dt;
};

std::vector<Result> solve(const std::vector<Alternative>& alts, const Bounds& bounds) {
    if (alts.empty()) {
        throw std::invalid_argument("Empty alternatives");
    }
    if (bounds.b < 0.0 || bounds.q < 0.0 || bounds.t < 0.0) {
        throw std::invalid_argument("Negative bounds");
    }

    std::vector<Result> res;
    res.reserve(alts.size());
    for (const auto& a : alts) {
        if (a.cost < 0.0 || a.quality < 0.0 || a.days < 0.0) {
            throw std::invalid_argument("Negative metric");
        }
        double sb = bounds.b - a.cost;
        double sq = a.quality - bounds.q;
        double st = bounds.t - a.days;

        double db = std::max(0.0, -sb);
        double dq = std::max(0.0, -sq);
        double dt = std::max(0.0, -st);

        bool ok = (sb >= 0.0) && (sq >= 0.0) && (st >= 0.0);
        res.push_back({a.id, a.name, ok, sb, sq, st, db, dq, dt});
    }
    return res;
}

void run_case(const std::string& label, const std::vector<Alternative>& alts, const Bounds& bounds) {
    auto res = solve(alts, bounds);
    std::cout << label << " [B=" << bounds.b << ", Q=" << bounds.q << ", T=" << bounds.t << "]\n";
    std::vector<int> feasible;
    for (const auto& r : res) {
        if (r.ok) feasible.push_back(r.id);
        std::cout << "  " << r.id << ". " << r.name
                  << " | slack=(" << r.sb << ", " << r.sq << ", " << r.st << ")"
                  << " | " << (r.ok ? "FEASIBLE" : "REJECTED")
                  << " | delta=(" << r.db << ", " << r.dq << ", " << r.dt << ")\n";
    }
    std::cout << "  Feasible: [";
    for (size_t i = 0; i < feasible.size(); ++i) {
        if (i) std::cout << ", ";
        std::cout << feasible[i];
    }
    std::cout << "]\n\n";
}

int main() {
    try {
        std::vector<Alternative> alts = {
            {0, "Ручна", 10.0, 52.0, 2.0},
            {1, "Поштова", 19.0, 73.0, 5.0},
            {2, "Файли", 25.0, 84.0, 8.0},
            {3, "Офлайн", 36.0, 95.0, 14.0}
        };

        run_case("Base", alts, {26.0, 70.0, 9.0});
        run_case("T - 1", alts, {26.0, 70.0, 8.0});
        run_case("T + 1", alts, {26.0, 70.0, 10.0});
        run_case("New condition (+1d review, Q>=72)", alts, {26.0, 72.0, 8.0});
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
