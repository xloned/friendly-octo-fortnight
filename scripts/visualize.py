#!/usr/bin/env python3
"""Визуализация результатов экспериментов задачи о рюкзаке."""

import os
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib
import numpy as np

matplotlib.rcParams.update({
    "figure.figsize": (10, 6),
    "figure.dpi": 150,
    "font.size": 12,
    "axes.grid": True,
    "grid.alpha": 0.3,
})

RESULTS = "results"
PLOTS   = "plots"
os.makedirs(PLOTS, exist_ok=True)

COLORS = {
    "uniform": "#2196F3",
    "normal":  "#FF9800",
    "bnb":     "#4CAF50",
    "greedy":  "#F44336",
}
DIST_LABELS = {"uniform": "Равномерное", "normal": "Нормальное (σ=1.8)"}
ALG_LABELS  = {"bnb": "Ветви и границы", "greedy": "Жадный"}


def plot_bnb_time():
    """График 1: время B&B от N (по X)."""
    df = pd.read_csv(f"{RESULTS}/bnb_time_vs_n.csv")
    fig, axes = plt.subplots(1, 2, figsize=(14, 6))

    # Время
    ax = axes[0]
    for x_val in sorted(df["x"].unique()):
        for dist in ["uniform", "normal"]:
            sub = df[(df["distribution"] == dist) & (df["x"] == x_val)]
            grouped = sub.groupby("n")["time_ms"].mean().reset_index()
            style = "-" if dist == "uniform" else "--"
            ax.plot(grouped["n"], grouped["time_ms"], marker="o", linestyle=style,
                    label=f"X={int(x_val)}, {DIST_LABELS[dist]}", linewidth=2)

    ax.set_xlabel("Количество предметов N")
    ax.set_ylabel("Время, мс")
    ax.set_title("Время работы B&B")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.legend(fontsize=9)

    # Узлы
    ax = axes[1]
    for x_val in sorted(df["x"].unique()):
        for dist in ["uniform", "normal"]:
            sub = df[(df["distribution"] == dist) & (df["x"] == x_val)]
            grouped = sub.groupby("n")["nodes_explored"].mean().reset_index()
            style = "-" if dist == "uniform" else "--"
            ax.plot(grouped["n"], grouped["nodes_explored"], marker="s",
                    linestyle=style,
                    label=f"X={int(x_val)}, {DIST_LABELS[dist]}", linewidth=2)

    ax.set_xlabel("Количество предметов N")
    ax.set_ylabel("Число исследованных узлов")
    ax.set_title("Узлы дерева B&B")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.legend(fontsize=9)

    fig.tight_layout()
    fig.savefig(f"{PLOTS}/bnb_time_vs_n.png")
    plt.close(fig)
    print("  [+] bnb_time_vs_n.png")


def plot_greedy_error():
    """График 2: погрешность жадного от X."""
    df = pd.read_csv(f"{RESULTS}/greedy_error_vs_x.csv")
    fig, axes = plt.subplots(1, 2, figsize=(14, 6))

    for i, dist in enumerate(["uniform", "normal"]):
        ax = axes[i]
        sub = df[df["distribution"] == dist]
        grouped = sub.groupby("x")["error_pct"].agg(["mean", "std"]).reset_index()

        bars = ax.bar(range(len(grouped)), grouped["mean"],
                      yerr=grouped["std"], capsize=4,
                      color=COLORS[dist], alpha=0.8, edgecolor="black")
        ax.set_xticks(range(len(grouped)))
        ax.set_xticklabels([f"X={int(x)}" for x in grouped["x"]])
        ax.set_ylabel("Относительная погрешность, %")
        ax.set_title(f"Погрешность жадного — {DIST_LABELS[dist]}")

        for bar, val in zip(bars, grouped["mean"]):
            ax.text(bar.get_x() + bar.get_width() / 2, bar.get_height() + 0.1,
                    f"{val:.2f}%", ha="center", va="bottom", fontsize=9)

    fig.tight_layout()
    fig.savefig(f"{PLOTS}/greedy_error_vs_x.png")
    plt.close(fig)
    print("  [+] greedy_error_vs_x.png")


def plot_greedy_scalability():
    """График 3: масштабируемость жадного."""
    df = pd.read_csv(f"{RESULTS}/greedy_scalability.csv")
    fig, ax = plt.subplots()

    for dist in ["uniform", "normal"]:
        sub = df[df["distribution"] == dist]
        grouped = sub.groupby("n")["time_ms"].mean().reset_index()
        ax.plot(grouped["n"], grouped["time_ms"], marker="s",
                color=COLORS[dist], label=DIST_LABELS[dist], linewidth=2)

    ax.set_xlabel("Количество предметов N")
    ax.set_ylabel("Время, мс")
    ax.set_title("Масштабируемость жадного алгоритма")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.legend()
    fig.tight_layout()
    fig.savefig(f"{PLOTS}/greedy_scalability.png")
    plt.close(fig)
    print("  [+] greedy_scalability.png")


def plot_large_n_error():
    """График 4: оценка погрешности для больших N."""
    df = pd.read_csv(f"{RESULTS}/greedy_error_large_n.csv")
    fig, ax = plt.subplots()

    markers = {2: "o", 10: "s", 100: "D"}
    for x_val in [2, 10, 100]:
        for dist in ["uniform", "normal"]:
            sub = df[(df["x"] == x_val) & (df["distribution"] == dist)]
            grouped = sub.groupby("n")["error_bound_pct"].mean().reset_index()
            style = "-" if dist == "uniform" else "--"
            ax.plot(grouped["n"], grouped["error_bound_pct"],
                    marker=markers[x_val], linestyle=style,
                    label=f"X={x_val}, {DIST_LABELS[dist]}", linewidth=1.5)

    ax.set_xlabel("Количество предметов N")
    ax.set_ylabel("Верхняя граница погрешности, %")
    ax.set_title("Оценка погрешности жадного алгоритма (большие N)")
    ax.set_xscale("log")
    ax.legend(fontsize=9)
    fig.tight_layout()
    fig.savefig(f"{PLOTS}/greedy_error_large_n.png")
    plt.close(fig)
    print("  [+] greedy_error_large_n.png")


def plot_comparison():
    """График 5: сравнение алгоритмов — время и качество."""
    df = pd.read_csv(f"{RESULTS}/comparison.csv")

    fig, axes = plt.subplots(1, 2, figsize=(14, 6))

    # Время
    ax = axes[0]
    for alg in ["bnb", "greedy"]:
        sub = df[(df["algorithm"] == alg) & (df["x"] == 10) &
                 (df["distribution"] == "uniform")]
        grouped = sub.groupby("n")["time_ms"].mean().reset_index()
        ax.plot(grouped["n"], grouped["time_ms"], marker="o",
                color=COLORS[alg], label=ALG_LABELS[alg], linewidth=2)
    ax.set_xlabel("N")
    ax.set_ylabel("Время, мс")
    ax.set_title("Сравнение времени (X=10, равномерное)")
    ax.set_yscale("log")
    ax.legend()

    # Качество
    ax = axes[1]
    greedy_df = df[(df["algorithm"] == "greedy") & (df["distribution"] == "uniform")]
    grouped = greedy_df.groupby(["n", "x"])["error_pct"].mean().reset_index()
    pivot = grouped.pivot(index="n", columns="x", values="error_pct")
    pivot.plot(kind="bar", ax=ax, colormap="Set2", edgecolor="black")
    ax.set_xlabel("N")
    ax.set_ylabel("Погрешность, %")
    ax.set_title("Погрешность жадного при разных X (равном.)")
    ax.legend(title="X", fontsize=9)
    ax.tick_params(axis='x', rotation=0)

    fig.tight_layout()
    fig.savefig(f"{PLOTS}/comparison.png")
    plt.close(fig)
    print("  [+] comparison.png")


def plot_optimal_fraction():
    """График 6: доля оптимальных решений жадного."""
    df = pd.read_csv(f"{RESULTS}/greedy_error_vs_x.csv")

    fig, ax = plt.subplots(figsize=(10, 6))

    for dist in ["uniform", "normal"]:
        sub = df[df["distribution"] == dist]
        fractions = []
        x_vals = sorted(sub["x"].unique())
        for x_val in x_vals:
            s = sub[sub["x"] == x_val]
            frac = (s["error_pct"] < 0.01).mean() * 100
            fractions.append(frac)
        ax.plot(x_vals, fractions, marker="o", color=COLORS[dist],
                label=DIST_LABELS[dist], linewidth=2)

    ax.set_xlabel("Параметр X")
    ax.set_ylabel("Доля оптимальных решений, %")
    ax.set_title("Доля оптимальных решений жадного алгоритма")
    ax.set_ylim(-5, 105)
    ax.legend()
    fig.tight_layout()
    fig.savefig(f"{PLOTS}/optimal_fraction.png")
    plt.close(fig)
    print("  [+] optimal_fraction.png")


if __name__ == "__main__":
    print("Генерация графиков...")
    plot_bnb_time()
    plot_greedy_error()
    plot_greedy_scalability()
    plot_large_n_error()
    plot_comparison()
    plot_optimal_fraction()
    print("Все графики сохранены в папке plots/")
