#include "knapsack.h"

static const double CAPACITY = 1.0;
static const double SIGMA    = 1.8;   // номер в группе 18 / 10

// ─── Утилита для записи CSV ─────────────────────────────────────────

class CsvWriter {
    std::ofstream file_;
public:
    CsvWriter(const std::string& path, const std::string& header) {
        file_.open(path);
        file_ << header << "\n";
    }
    template<typename... Args>
    void write(Args&&... args) {
        std::ostringstream ss;
        int dummy[] = {0, ((ss << args << ","), 0)...};
        (void)dummy;
        std::string line = ss.str();
        line.pop_back();
        file_ << line << "\n";
    }
    ~CsvWriter() { file_.close(); }
};

// ─── Демонстрация на малом примере ──────────────────────────────────

void demo(int n, double x) {
    std::mt19937 rng(42);

    std::cout << "\n╔═══════════════════════════════════════════════════╗\n";
    std::cout << "║  ДЕМО: N=" << n << ", X=" << x
              << ", W=" << CAPACITY << "                       ║\n";
    std::cout << "╚═══════════════════════════════════════════════════╝\n";

    auto items = generate_uniform_weights(n, x, rng);

    std::cout << "\nСгенерированные предметы (равномерные веса):\n";
    std::cout << "  ┌────────┬──────────┬──────────┬──────────┐\n";
    std::cout << "  │ Индекс │   Вес    │ Стоим.   │  p/w     │\n";
    std::cout << "  ├────────┼──────────┼──────────┼──────────┤\n";
    for (const auto& item : items) {
        std::cout << std::fixed << std::setprecision(4);
        std::cout << "  │ " << std::setw(6) << item.original_index
                  << " │ " << std::setw(8) << item.weight
                  << " │ " << std::setw(8) << item.value
                  << " │ " << std::setw(8) << item.ratio << " │\n";
    }
    std::cout << "  └────────┴──────────┴──────────┴──────────┘\n";

    auto greedy_res = greedy_knapsack(items, CAPACITY);
    auto bnb_res    = branch_and_bound(items, CAPACITY);

    print_result("Жадный алгоритм", greedy_res, items);
    print_result("Метод ветвей и границ", bnb_res, items);

    if (bnb_res.total_value > 0) {
        double error = (bnb_res.total_value - greedy_res.total_value)
                       / bnb_res.total_value * 100.0;
        std::cout << "\n  Относительная погрешность жадного: "
                  << std::fixed << std::setprecision(2) << error << "%\n";
    }
}

// ─── Эксперимент 1: время B&B от N ─────────────────────────────────

void experiment_bnb_time(const std::string& out_dir) {
    std::cout << "\n>>> Эксперимент 1: Время B&B от N\n";

    CsvWriter csv(out_dir + "/bnb_time_vs_n.csv",
                  "n,x,distribution,time_ms,nodes_explored,timed_out");

    std::vector<int> ns = {100, 500, 1000, 5000, 10000, 50000, 100000};
    std::vector<double> xs = {2.0, 10.0};
    int repeats = 3;

    for (double x : xs) {
        for (int n : ns) {
            for (const auto& dist : {"uniform", "normal"}) {
                double total_time = 0;
                long long total_nodes = 0;
                int timeouts = 0;
                for (int r = 0; r < repeats; ++r) {
                    std::mt19937 rng(r * 1000 + n);
                    auto items = (std::string(dist) == "uniform")
                        ? generate_uniform_weights(n, x, rng)
                        : generate_normal_weights(n, x, SIGMA, rng);

                    auto res = branch_and_bound(items, CAPACITY, 30.0);
                    total_time += res.time_ms;
                    total_nodes += res.nodes_explored;
                    if (res.timed_out) ++timeouts;

                    csv.write(n, x, dist, res.time_ms,
                              res.nodes_explored, res.timed_out ? 1 : 0);
                }
                double avg = total_time / repeats;
                double avg_nodes = static_cast<double>(total_nodes) / repeats;
                std::cout << "  N=" << std::setw(7) << n
                          << " X=" << std::setw(3) << x
                          << " dist=" << std::setw(7) << dist
                          << " avg=" << std::fixed << std::setprecision(2)
                          << avg << " мс"
                          << " nodes=" << std::setprecision(0) << avg_nodes
                          << " timeouts=" << timeouts << "/" << repeats << "\n";
            }
        }
    }
}

// ─── Эксперимент 2: погрешность жадного от X ────────────────────────

void experiment_greedy_error(const std::string& out_dir) {
    std::cout << "\n>>> Эксперимент 2: Погрешность жадного от X\n";

    CsvWriter csv(out_dir + "/greedy_error_vs_x.csv",
                  "n,x,distribution,bnb_value,greedy_value,error_pct,greedy_time_ms,bnb_time_ms");

    int n = 20;
    std::vector<double> xs = {2, 5, 10, 20, 50, 100};
    int repeats = 10;

    for (double x : xs) {
        for (const auto& dist : {"uniform", "normal"}) {
            double total_error = 0;
            int optimal_count = 0;
            for (int r = 0; r < repeats; ++r) {
                std::mt19937 rng(r * 1000 + static_cast<int>(x));
                auto items = (std::string(dist) == "uniform")
                    ? generate_uniform_weights(n, x, rng)
                    : generate_normal_weights(n, x, SIGMA, rng);

                auto greedy = greedy_knapsack(items, CAPACITY);
                auto bnb    = branch_and_bound(items, CAPACITY, 30.0);

                double error = 0;
                if (bnb.total_value > 1e-9) {
                    error = (bnb.total_value - greedy.total_value)
                            / bnb.total_value * 100.0;
                }
                total_error += error;
                if (error < 0.01) ++optimal_count;

                csv.write(n, x, dist, bnb.total_value, greedy.total_value,
                          error, greedy.time_ms, bnb.time_ms);
            }
            double avg_error = total_error / repeats;
            std::cout << "  X=" << std::setw(4) << x
                      << " dist=" << std::setw(7) << dist
                      << " avg_error=" << std::fixed << std::setprecision(2)
                      << avg_error << "%"
                      << " optimal=" << optimal_count << "/" << repeats << "\n";
        }
    }
}

// ─── Эксперимент 3: масштабируемость жадного ────────────────────────

void experiment_greedy_scalability(const std::string& out_dir) {
    std::cout << "\n>>> Эксперимент 3: Масштабируемость жадного\n";

    CsvWriter csv(out_dir + "/greedy_scalability.csv",
                  "n,x,distribution,time_ms,total_value,items_selected");

    std::vector<int> ns = {100, 1000, 10000, 100000, 1000000};
    double x = 10.0;
    int repeats = 3;

    for (int n : ns) {
        for (const auto& dist : {"uniform", "normal"}) {
            double total_time = 0;
            for (int r = 0; r < repeats; ++r) {
                std::mt19937 rng(r * 1000 + n);
                auto items = (std::string(dist) == "uniform")
                    ? generate_uniform_weights(n, x, rng)
                    : generate_normal_weights(n, x, SIGMA, rng);

                auto res = greedy_knapsack(items, CAPACITY);
                total_time += res.time_ms;

                csv.write(n, x, dist, res.time_ms, res.total_value,
                          static_cast<int>(res.selected_indices.size()));
            }
            double avg = total_time / repeats;
            std::cout << "  N=" << std::setw(8) << n
                      << " dist=" << std::setw(7) << dist
                      << " avg_time=" << std::fixed << std::setprecision(2)
                      << avg << " мс\n";
        }
    }
}

// ─── Эксперимент 4: оценка погрешности для больших N ────────────────

void experiment_large_n_error(const std::string& out_dir) {
    std::cout << "\n>>> Эксперимент 4: Оценка погрешности жадного (большие N)\n";

    CsvWriter csv(out_dir + "/greedy_error_large_n.csv",
                  "n,x,distribution,greedy_value,upper_bound,error_bound_pct");

    std::vector<int> ns = {100, 1000, 10000, 100000};
    std::vector<double> xs = {2, 10, 100};
    int repeats = 5;

    for (double x : xs) {
        for (int n : ns) {
            for (const auto& dist : {"uniform", "normal"}) {
                double total_error = 0;
                for (int r = 0; r < repeats; ++r) {
                    std::mt19937 rng(r * 1000 + n);
                    auto items = (std::string(dist) == "uniform")
                        ? generate_uniform_weights(n, x, rng)
                        : generate_normal_weights(n, x, SIGMA, rng);

                    auto greedy = greedy_knapsack(items, CAPACITY);

                    std::sort(items.begin(), items.end(),
                              [](const Item& a, const Item& b) {
                                  return a.ratio > b.ratio;
                              });
                    double ub = fractional_upper_bound(items, 0, 0, 0, CAPACITY);

                    double error = (ub - greedy.total_value) / ub * 100.0;
                    total_error += error;

                    csv.write(n, x, dist, greedy.total_value, ub, error);
                }
                double avg = total_error / repeats;
                std::cout << "  N=" << std::setw(7) << n
                          << " X=" << std::setw(4) << x
                          << " dist=" << std::setw(7) << dist
                          << " avg_error_bound=" << std::fixed
                          << std::setprecision(2) << avg << "%\n";
            }
        }
    }
}

// ─── Эксперимент 5: сравнение алгоритмов ────────────────────────────

void experiment_comparison(const std::string& out_dir) {
    std::cout << "\n>>> Эксперимент 5: Полное сравнение\n";

    CsvWriter csv(out_dir + "/comparison.csv",
                  "n,x,distribution,algorithm,time_ms,total_value,total_weight,error_pct");

    std::vector<int> ns = {10, 15, 20, 25};
    std::vector<double> xs = {2, 10, 100};
    int repeats = 5;

    for (double x : xs) {
        for (int n : ns) {
            for (const auto& dist : {"uniform", "normal"}) {
                for (int r = 0; r < repeats; ++r) {
                    std::mt19937 rng(r * 1000 + n + static_cast<int>(x));
                    auto items = (std::string(dist) == "uniform")
                        ? generate_uniform_weights(n, x, rng)
                        : generate_normal_weights(n, x, SIGMA, rng);

                    auto bnb    = branch_and_bound(items, CAPACITY, 30.0);
                    auto greedy = greedy_knapsack(items, CAPACITY);

                    double greedy_err = 0;
                    if (bnb.total_value > 1e-9) {
                        greedy_err = (bnb.total_value - greedy.total_value)
                                     / bnb.total_value * 100.0;
                    }

                    csv.write(n, x, dist, "bnb", bnb.time_ms,
                              bnb.total_value, bnb.total_weight, 0.0);
                    csv.write(n, x, dist, "greedy", greedy.time_ms,
                              greedy.total_value, greedy.total_weight, greedy_err);
                }
            }
        }
    }
    std::cout << "  Результаты записаны в comparison.csv\n";
}

// ═══════════════════════════════════════════════════════════════════════
//  main
// ═══════════════════════════════════════════════════════════════════════

int main(int argc, char* argv[]) {
    std::string out_dir = "results";

    std::cout << "╔═══════════════════════════════════════════════════════════╗\n";
    std::cout << "║  Курсовая работа: Задача о рюкзаке                      ║\n";
    std::cout << "║  Метод ветвей и границ + Жадный алгоритм                 ║\n";
    std::cout << "║  W=1, σ=1.8 (номер 18), веса ∈ (0,1)                    ║\n";
    std::cout << "╚═══════════════════════════════════════════════════════════╝\n";

    if (argc > 1 && std::string(argv[1]) == "--demo") {
        demo(10, 10.0);
        demo(15, 50.0);
        return 0;
    }

    demo(10, 10.0);

    experiment_bnb_time(out_dir);
    experiment_greedy_error(out_dir);
    experiment_greedy_scalability(out_dir);
    experiment_large_n_error(out_dir);
    experiment_comparison(out_dir);

    std::cout << "\n═══════════════════════════════════════════════════════════\n";
    std::cout << "Все эксперименты завершены. Результаты в папке " << out_dir << "/\n";
    std::cout << "═══════════════════════════════════════════════════════════\n";

    return 0;
}
