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

double value_piecewise(double q, double q_min, double q_max) {
    if (q_max <= q_min) {
        throw std::invalid_argument("q_max must be greater than q_min");
    }
    double raw = (q - q_min) / (q_max - q_min);
    return std::clamp(raw, 0.0, 1.0);
}

int main() {
    try {
        const double q_min = 75.0;
        const double q_max = 90.0;

        std::vector<Alternative> items = {
            {0, "Талони", 10.0, 68.0, 3.0},
            {1, "Мобільний", 27.0, 91.0, 13.0},
            {2, "Термінал", 31.0, 95.0, 10.0},
            {3, "Kiosk", 22.0, 87.0, 8.0}
        };

        std::vector<int> reached_target;
        std::cout << "=== Practice 03 | Variant 7 (q_min=" << q_min << ", q_max=" << q_max << ") ===\n";
        for (const auto& it : items) {
            if (it.cost < 0.0 || it.quality < 0.0 || it.days < 0.0) {
                throw std::invalid_argument("Negative metric");
            }
            double v = value_piecewise(it.quality, q_min, q_max);
            bool target_ok = (v >= 1.0);
            if (target_ok) {
                reached_target.push_back(it.id);
            }
            std::cout << it.id << ". " << it.name
                      << " | q=" << it.quality
                      << " | v(q)=" << v
                      << " | target=" << (target_ok ? "YES" : "NO") << "\n";
        }

        std::cout << "Reached target indices: [";
        for (size_t i = 0; i < reached_target.size(); ++i) {
            if (i) std::cout << ", ";
            std::cout << reached_target[i];
        }
        std::cout << "]\n\n";

        // Перевірка перехідних точок
        std::cout << "Check points: v(75)=" << value_piecewise(75.0, q_min, q_max)
                  << ", v(82.5)=" << value_piecewise(82.5, q_min, q_max)
                  << ", v(90)=" << value_piecewise(90.0, q_min, q_max) << "\n";

        // Експеримент: відсутність смартфона у відвідувачів (інтервал якості для 1. Мобільний: [68, 91])
        double v_low = value_piecewise(68.0, q_min, q_max);
        double v_high = value_piecewise(91.0, q_min, q_max);
        std::cout << "Experiment (no smartphone -> Mobile q in [68, 91]): v in ["
                  << v_low << ", " << v_high << "]\n";

        // Чутливість: зміна цілі з 90 на 95
        std::cout << "Sensitivity (q_max=95): Mobile v=" << value_piecewise(91.0, q_min, 95.0)
                  << ", Kiosk v=" << value_piecewise(87.0, q_min, 95.0) << "\n";

        // Помилковий випадок
        try {
            value_piecewise(80.0, 90.0, 90.0);
        } catch (const std::invalid_argument& ex) {
            std::cout << "Validation test passed: " << ex.what() << "\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
