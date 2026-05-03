#pragma once

#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <functional>
#include <atomic>

struct Item {
    int original_index;
    double weight;
    double value;
    double ratio;

    Item(int idx, double w, double v)
        : original_index(idx), weight(w), value(v), ratio(v / w) {}
};

struct KnapsackResult {
    std::vector<int> selected_indices;
    double total_value  = 0.0;
    double total_weight = 0.0;
    double time_ms      = 0.0;
    bool   timed_out    = false;
    long long nodes_explored = 0;
};

// ─── Генерация данных ───────────────────────────────────────────────

std::vector<Item> generate_uniform_weights(int n, double x, std::mt19937& rng);
std::vector<Item> generate_normal_weights(int n, double x, double sigma, std::mt19937& rng);

// ─── Алгоритмы ─────────────────────────────────────────────────────

KnapsackResult greedy_knapsack(std::vector<Item> items, double capacity = 1.0);

KnapsackResult branch_and_bound(std::vector<Item> items, double capacity = 1.0,
                                double timeout_sec = 60.0);

double fractional_upper_bound(const std::vector<Item>& sorted_items,
                              int start, double cur_weight,
                              double cur_value, double capacity);

// ─── Утилиты ────────────────────────────────────────────────────────

void print_result(const std::string& name, const KnapsackResult& res,
                  const std::vector<Item>& items);
