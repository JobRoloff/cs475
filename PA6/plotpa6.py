import matplotlib.pyplot as plt
import numpy as np

# Use a clean, readable style suitable for PDF reports
plt.rcParams.update({
    "font.size": 11,
    "axes.titlesize": 13,
    "axes.titleweight": "bold",
    "axes.labelsize": 11,
    "legend.fontsize": 10,
    "figure.dpi": 300,
})

# ==============================================================================
# PART 1: Single-Machine Comparison (n = 120,000, m = 12,000, k = 1)
# ==============================================================================
cores = np.array([1, 2, 3, 4, 5, 6])
t_seq_single = 1.090909
t_omp = np.array([0.987546, 0.506366, 0.341672, 0.266990, 0.286760, 0.191832])
t_mpi = np.array([0.965743, 0.487672, 0.327605, 0.247800, 0.236527, 0.168996])

s_omp = t_seq_single / t_omp
s_mpi = t_seq_single / t_mpi

# --- Graph 1: Single-Machine Execution Time ---
fig, ax = plt.subplots(figsize=(7, 4.2))
ax.axhline(t_seq_single, color="#6b7280", linestyle="--", linewidth=1.4, label=f"Sequential Baseline ({t_seq_single:.2f}s)")
ax.plot(cores, t_omp, marker="o", linewidth=2, color="#2563eb", label="OpenMP (jacOMP)")
ax.plot(cores, t_mpi, marker="s", linewidth=2, color="#059669", label="MPI (jacMPI, k=1)")

ax.set_title("Single-Machine Execution Time vs. Cores (n = 120,000, m = 12,000)")
ax.set_xlabel("Number of Cores / Threads (p)")
ax.set_ylabel("Execution Time (seconds)")
ax.set_xticks(cores)
ax.set_ylim(0, 1.25)
ax.grid(True, linestyle=":", alpha=0.6)
ax.legend()
fig.tight_layout()
fig.savefig("single_node_time.png")
plt.close(fig)

# --- Graph 2: Single-Machine Speedup ---
fig, ax = plt.subplots(figsize=(7, 4.2))
ax.plot(cores, cores, color="#6b7280", linestyle="--", linewidth=1.4, label="Ideal Linear Speedup (S = p)")
ax.plot(cores, s_omp, marker="o", linewidth=2, color="#2563eb", label="OpenMP (jacOMP)")
ax.plot(cores, s_mpi, marker="s", linewidth=2, color="#059669", label="MPI (jacMPI, k=1)")

ax.set_title("Single-Machine Speedup vs. Cores (n = 120,000, m = 12,000)")
ax.set_xlabel("Number of Cores / Threads (p)")
ax.set_ylabel("Speedup (T_seq / T_p)")
ax.set_xticks(cores)
ax.set_ylim(0, 7.2)
ax.grid(True, linestyle=":", alpha=0.6)
ax.legend()
fig.tight_layout()
fig.savefig("single_node_speedup.png")
plt.close(fig)

# ==============================================================================
# PART 2: Multi-Processor / Buffer Size k Sweep (n = 480,000, m = 12,000)
# ==============================================================================
k_vals = np.array([1, 5, 10, 20, 30, 50, 100])
t_seq_multi = 3.949846
t_6cores = np.array([0.652023, 0.663599, 0.651232, 0.652292, 0.673823, 0.685035, 0.644918])
t_12cores = np.array([3.020382, 1.067048, 0.688013, 0.568950, 0.668243, 0.491854, 0.390466])

s_6cores = t_seq_multi / t_6cores
s_12cores = t_seq_multi / t_12cores

# --- Graph 3: Multi-Node Execution Time vs. Buffer Size k ---
fig, ax = plt.subplots(figsize=(7.2, 4.3))
ax.plot(k_vals, t_6cores, marker="o", linewidth=2, color="#2563eb", label="6 Cores (1 Machine)")
ax.plot(k_vals, t_12cores, marker="s", linewidth=2, color="#dc2626", label="12 Cores (2 Machines, h2)")

ax.set_title("MPI Execution Time vs. Ghost Buffer Size k (n = 480,000, m = 12,000)")
ax.set_xlabel("Ghost Buffer Size (k)")
ax.set_ylabel("Execution Time (seconds)")
ax.set_xscale("log")
ax.set_xticks(k_vals)
ax.get_xaxis().set_major_formatter(plt.ScalarFormatter())
ax.grid(True, which="both", linestyle=":", alpha=0.6)
ax.legend()
fig.tight_layout()
fig.savefig("multi_node_time_vs_k.png")
plt.close(fig)

# --- Graph 4: Multi-Node Overall Speedup vs. Buffer Size k ---
fig, ax = plt.subplots(figsize=(7.2, 4.3))
ax.axhline(6.0, color="#93c5fd", linestyle="--", linewidth=1.2, label="Ideal 6-Core Speedup (6x)")
ax.axhline(12.0, color="#fca5a5", linestyle="--", linewidth=1.2, label="Ideal 12-Core Speedup (12x)")
ax.plot(k_vals, s_6cores, marker="o", linewidth=2, color="#2563eb", label="6 Cores (1 Machine)")
ax.plot(k_vals, s_12cores, marker="s", linewidth=2, color="#dc2626", label="12 Cores (2 Machines, h2)")

ax.set_title("MPI Speedup vs. Ghost Buffer Size k (n = 480,000, m = 12,000)")
ax.set_xlabel("Ghost Buffer Size (k)")
ax.set_ylabel("Speedup over Sequential (T_seq / T_p)")
ax.set_xscale("log")
ax.set_xticks(k_vals)
ax.get_xaxis().set_major_formatter(plt.ScalarFormatter())
ax.set_ylim(0, 13.5)
ax.grid(True, which="both", linestyle=":", alpha=0.6)
ax.legend(loc="upper left")
fig.tight_layout()
fig.savefig("multi_node_speedup_vs_k.png")
plt.close(fig)

print("Generated: single_node_time.png, single_node_speedup.png, multi_node_time_vs_k.png, multi_node_speedup_vs_k.png")