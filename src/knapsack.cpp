#include "knapsack.h"

// ═══════════════════════════════════════════════════════════════════════
//  Генерация данных
// ═══════════════════════════════════════════════════════════════════════

std::vector<Item> generate_uniform_weights(int n, double x, std::mt19937& rng) {
    std::uniform_real_distribution<double> weight_dist(0.0001, 0.9999);
    std::uniform_real_distribution<double> value_dist(1.0, x);

    std::vector<Item> items;
    items.reserve(n);
    for (int i = 0; i < n; ++i) {
        items.emplace_back(i, weight_dist(rng), value_dist(rng));
    }
    return items;
}

std::vector<Item> generate_normal_weights(int n, double x, double sigma,
                                          std::mt19937& rng) {
    std::normal_distribution<double> weight_dist(0.5, sigma);
    std::uniform_real_distribution<double> value_dist(1.0, x);

    std::vector<Item> items;
    items.reserve(n);
    while (static_cast<int>(items.size()) < n) {
        double w = weight_dist(rng);
        if (w > 0.0001 && w < 0.9999) {
            items.emplace_back(static_cast<int>(items.size()), w, value_dist(rng));
        }
    }
    return items;
}

// ═══════════════════════════════════════════════════════════════════════
//  Верхняя граница (дробный рюкзак)
// ═══════════════════════════════════════════════════════════════════════

double fractional_upper_bound(const std::vector<Item>& sorted_items,
                              int start, double cur_weight,
                              double cur_value, double capacity) {
    double bound = cur_value;
    double w = cur_weight;

    for (int i = start; i < static_cast<int>(sorted_items.size()); ++i) {
        if (w + sorted_items[i].weight <= capacity) {
            w += sorted_items[i].weight;
            bound += sorted_items[i].value;
        } else {
            double remaining = capacity - w;
            bound += remaining * sorted_items[i].ratio;
            break;
        }
    }
    return bound;
}

// ═══════════════════════════════════════════════════════════════════════
//  Жадный алгоритм
// ═══════════════════════════════════════════════════════════════════════

KnapsackResult greedy_knapsack(std::vector<Item> items, double capacity) {
    auto t0 = std::chrono::high_resolution_clock::now();

    std::sort(items.begin(), items.end(),
              [](const Item& a, const Item& b) { return a.ratio > b.ratio; });

    KnapsackResult res;
    for (const auto& item : items) {
        if (res.total_weight + item.weight <= capacity) {
            res.selected_indices.push_back(item.original_index);
            res.total_weight += item.weight;
            res.total_value  += item.value;
        }
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    res.time_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return res;
}

// ═══════════════════════════════════════════════════════════════════════
//  Метод ветвей и границ (DFS)
// ═══════════════════════════════════════════════════════════════════════

namespace {

struct BnBState {
    const std::vector<Item>& items;
    double capacity;
    double best_value;
    std::vector<bool> best_solution;
    std::vector<bool> current_solution;
    std::chrono::high_resolution_clock::time_point deadline;
    bool timed_out;
    long long nodes_explored;

    BnBState(const std::vector<Item>& items_, double cap,
             std::chrono::high_resolution_clock::time_point dl)
        : items(items_), capacity(cap), best_value(0.0),
          best_solution(items_.size(), false),
          current_solution(items_.size(), false),
          deadline(dl), timed_out(false), nodes_explored(0) {}
};

void bnb_recursive(BnBState& state, int level,
                   double cur_weight, double cur_value) {
    if (state.timed_out) return;

    if (++state.nodes_explored % 100000 == 0) {
        if (std::chrono::high_resolution_clock::now() >= state.deadline) {
            state.timed_out = true;
            return;
        }
    }

    if (level == static_cast<int>(state.items.size())) {
        if (cur_value > state.best_value) {
            state.best_value    = cur_value;
            state.best_solution = state.current_solution;
        }
        return;
    }

    double bound = fractional_upper_bound(state.items, level,
                                          cur_weight, cur_value, state.capacity);
    if (bound <= state.best_value) return;

    if (cur_weight + state.items[level].weight <= state.capacity) {
        state.current_solution[level] = true;
        bnb_recursive(state, level + 1,
                      cur_weight + state.items[level].weight,
                      cur_value  + state.items[level].value);
        state.current_solution[level] = false;
    }

    bnb_recursive(state, level + 1, cur_weight, cur_value);
}

}  // namespace

KnapsackResult branch_and_bound(std::vector<Item> items, double capacity,
                                double timeout_sec) {
    auto t0 = std::chrono::high_resolution_clock::now();
    auto deadline = t0 + std::chrono::milliseconds(
                        static_cast<long long>(timeout_sec * 1000));

    std::sort(items.begin(), items.end(),
              [](const Item& a, const Item& b) { return a.ratio > b.ratio; });

    BnBState state(items, capacity, deadline);

    auto greedy = greedy_knapsack(items, capacity);
    state.best_value = greedy.total_value;
    for (int idx : greedy.selected_indices) {
        for (int i = 0; i < static_cast<int>(items.size()); ++i) {
            if (items[i].original_index == idx) {
                state.best_solution[i] = true;
                break;
            }
        }
    }

    bnb_recursive(state, 0, 0.0, 0.0);

    auto t1 = std::chrono::high_resolution_clock::now();

    KnapsackResult res;
    res.time_ms        = std::chrono::duration<double, std::milli>(t1 - t0).count();
    res.timed_out      = state.timed_out;
    res.nodes_explored = state.nodes_explored;

    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        if (state.best_solution[i]) {
            res.selected_indices.push_back(items[i].original_index);
            res.total_weight += items[i].weight;
            res.total_value  += items[i].value;
        }
    }
    return res;
}

// ═══════════════════════════════════════════════════════════════════════
//  Печать результата
// ═══════════════════════════════════════════════════════════════════════

void print_result(const std::string& name, const KnapsackResult& res,
                  const std::vector<Item>& items) {
    std::cout << "\n══════ " << name << " ══════\n";
    if (res.timed_out) {
        std::cout << "  [!] Превышен лимит времени, результат приближённый\n";
    }
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "  Суммарная стоимость: " << res.total_value << "\n";
    std::cout << "  Суммарный вес:       " << res.total_weight << "\n";
    std::cout << "  Время:               " << res.time_ms << " мс\n";
    std::cout << "  Выбрано предметов:   " << res.selected_indices.size() << "\n";

    if (res.selected_indices.size() <= 30) {
        std::cout << "  ┌────────┬──────────┬──────────┐\n";
        std::cout << "  │ Индекс │   Вес    │ Стоим.   │\n";
        std::cout << "  ├────────┼──────────┼──────────┤\n";
        for (int idx : res.selected_indices) {
            for (const auto& item : items) {
                if (item.original_index == idx) {
                    std::cout << "  │ " << std::setw(6) << idx
                              << " │ " << std::setw(8) << item.weight
                              << " │ " << std::setw(8) << item.value << " │\n";
                    break;
                }
            }
        }
        std::cout << "  └────────┴──────────┴──────────┘\n";
    }
}
