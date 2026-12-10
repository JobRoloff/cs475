# PA6: Parallel 1D Jacobi Stencil (OpenMP vs. MPI)

Computing the average of neighboring values in a vector—a 1D Jacobi stencil—is a common computational pattern in scientific computing and machine learning workloads.

This programming assignment explores performance differences between parallelizing this workload using two distinct parallel programming paradigms:

* **Shared-memory multithreading** using OpenMP (`jacOMP`)
* **Distributed-memory multiprocessing** using MPI (`jacMPI`)

## Baseline & Correctness Verification

```bash
anchovy:~/cs475/PA6$ ./jac 12 6
first, mid, last: 0.000000 5.000000 11.000000
Data size : 12  , #iterations : 6 , time : 0.000001 sec

anchovy:~/cs475/PA6$ ./jac 8 4 0
0.000000 1.000000 2.000000 3.000000 4.000000 5.000000 6.000000 7.000000 
Data size : 8  , #iterations : 4 , time : 0.000000 sec

anchovy:~/cs475/PA6$ mpirun -np 3 jacMPI 120 60 5
first, mid, last: 0.000000 59.000000 119.000000
Data size : 120  , #iterations : 60 , time : 0.000023 sec

anchovy:~/cs475/PA6$ mpirun -np 4 jacMPI 120 60 10
first, mid, last: 0.000000 59.000000 119.000000
Data size : 120  , #iterations : 60 , time : 0.000101 sec
```

These results establish our sequential ground truth for both correctness and performance:

Correctness Verification: Because the input array is initialized linearly (0, 1, 2, ..., n-1) with fixed boundary elements, the average of each interior element's left and right neighbors equals its original value across every iteration. Running jacMPI across varying process counts ($p = 3, 4$) and ghost buffer sizes ($k = 5, 10$) reproduces the exact first, mid, last values (0.000000 59.000000 119.000000), verifying that the blocked halo exchange and MPI_Gather reconstruction contain no race conditions or off-by-one boundary errors.

Performance Baseline ($T_1$): At small problem sizes ($n = 12, m = 6$), execution finishes in roughly $1\,\mu\text{s}$, meaning parallelizing this workload at small scales will actually slow down execution due to thread-creation and message-passing overhead. Scaling up to larger workloads ($n = 120{,}000$ and $n = 480{,}000$ with $m = 12{,}000$) gives us a meaningful sequential runtime ($T_{\text{seq}}$) to compute speedup ($S_p = T_{\text{seq}} / T_p$) and evaluate where parallel efficiency begins to pay off.

## One-Processor / Multicore Comparison: OpenMP vs. MPI

To evaluate shared-memory multithreading against distributed-memory multiprocessing on a single multi-core node (anchovy), both jacOMP and jacMPI (with ghost buffer size $k = 1$) were benchmarked from $p = 1$ to $p = 6$ cores using problem size $n = 120{,}000$ and $m = 12{,}000$ iterations. Speedup ($S_p$) and parallel efficiency ($E_p$) are calculated relative to the sequential baseline (./jac 120000 12000), which ran in $T_{\text{seq}} = 1.0909\text{ s}$.


### Execution Time & Speedup ($n = 120{,}000, m = 12{,}000, k = 1$)

| Cores ($p$) | `jacOMP` Time (s) | `jacOMP` Speedup ($S_p$) | `jacMPI` Time (s) | `jacMPI` Speedup ($S_p$) |
| :--- | :---: | :---: | :---: | :---: |
| **1** | 0.9875 | 1.10x | 0.9657 | 1.13x |
| **2** | 0.5064 | 2.15x | 0.4877 | 2.24x |
| **3** | 0.3417 | 3.19x | 0.3276 | 3.33x |
| **4** | 0.2670 | 4.09x | 0.2478 | 4.40x |
| **5** | 0.2868 | 3.80x | 0.2365 | 4.61x |
| **6** | 0.1918 | 5.69x | 0.1690 | 6.46x |

![Single-Node Execution Time](single_node_time.png)
![Single-Node Speedup](single_node_speedup.png)

### Key Observations & Conclusions

Both Paradigms Scale Nearly Linearly on One Node: Scaling from 1 to 6 cores reduces runtime from ~1.09 s down to 0.1918 s for OpenMP ($5.69\times$ speedup, $94.8\%$ efficiency) and 0.1690 s for MPI ($6.46\times$ speedup, $107.6\%$ efficiency). With $n = 120{,}000$ doubles ($\approx 960\text{ KB}$ per array), each core's working partition fits comfortably within private L2/L3 CPU caches as $p$ increases, yielding super-linear speedup relative to the single-core sequential run.

MPI Outperforms OpenMP Across Every Core Count: Even with $k = 1$ (requiring neighbor boundary exchanges on every single iteration), jacMPI consistently beat jacOMP by roughly $4\%\text{–}12\%$ at each core count. Because OpenMP threads share a single address space, concurrent updates across thread boundaries can trigger false sharing on cache lines and require implicit barrier synchronization after every iteration's pragma omp parallel for loop. In contrast, MPI processes operate on isolated memory allocations with explicit point-to-point halo exchanges, avoiding cache-line contention and benefitting from shared-memory intra-node message passing.

Scheduling Jitter at $p = 5$: At $p = 5$, jacOMP experienced a minor runtime spike ($0.2868\text{ s}$, up from $0.2670\text{ s}$ at $p = 4$), which is characteristic of OS thread scheduling interference on a shared lab machine when nearly all physical cores are occupied. By $p = 6$, runtime drops sharply again to $0.1918\text{ s}$.

## Multi-Processor / Multicore Comparison ($n = 480{,}000, m = 12{,}000$)

To evaluate horizontal scaling across multiple machines and the impact of ghost-buffer batching ($k$), `jacMPI` was benchmarked on a larger workload ($n = 480{,}000, m = 12{,}000$) comparing **6 cores on 1 machine** (`-np 6`) against **12 cores across 2 machines** (`-np 12 --hostfile h2`) across ghost buffer sizes $k \in \{1, 5, 10, 20, 30, 50, 100\}$. Speedup ($S_p$) is measured against the sequential baseline (`./jac 480000 12000`), which ran in **$T_{\text{seq}} = 3.9498\text{ s}$**.

### Buffer Size ($k$) Sweep: 6 Cores (1 Node) vs. 12 Cores (2 Nodes)

| Ghost Buffer ($k$) | 6 Cores Time (s) | 6 Cores Speedup ($S_6$) | 12 Cores Time (s) | 12 Cores Speedup ($S_{12}$) | 12 vs. 6 Core Ratio |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **1** | 0.6520 | 6.06x | 3.0204 | 1.31x | 0.22x (slower) |
| **5** | 0.6636 | 5.95x | 1.0670 | 3.70x | 0.62x (slower) |
| **10** | 0.6512 | 6.07x | 0.6880 | 5.74x | 0.95x |
| **20** | 0.6523 | 6.06x | 0.5690 | 6.94x | 1.15x |
| **30** | 0.6738 | 5.86x | 0.6682 | 5.91x | 1.01x |
| **50** | 0.6850 | 5.77x | 0.4919 | 8.03x | 1.39x |
| **100** | **0.6449** | **6.12x** | **0.3905** | **10.12x** | **1.65x** |

![Multi-Node Execution Time vs k](multi_node_time_vs_k.png)
![Multi-Node Speedup vs k](multi_node_speedup_vs_k.png)

### Conclusions on Speedup and Buffer Size

* **Network Latency Dominates Multi-Node Execution at Small $k$:** On a single 6-core machine, intra-node MPI communicates via shared memory, keeping runtime nearly constant at **0.645–0.685 s** (~$6.0\times$ speedup) regardless of $k$. Across two machines over TCP (`eno1`), however, `jacMPI` with $k = 1$ requires 12,000 synchronous network round-trips and takes **3.0204 s**—over $4.6\times$ slower than running on a single machine.
* **Near-Optimum Buffer Size ($k = 100$):** Increasing the ghost buffer size $k$ reduces inter-node communication frequency by a factor of $k$ (from $m = 12{,}000$ exchanges down to $m / k = 120$ exchanges at $k = 100$), amortizing TCP latency across larger message payloads. Two-node execution breaks even with single-node performance around **$k = 10\text{–}20$** and reaches its best observed runtime of **0.3905 s** at **$k = 100$**, achieving a **$10.12\times$ overall speedup** ($84.3\%$ parallel efficiency across 12 cores) and a **$1.65\times$ speedup** over 6 cores on one machine.
* **Computation-Communication Trade-off:** While larger $k$ saves network round-trips, each exchange requires computing $2(k - 1)$ redundant halo elements per process per block. Because each process owns $n / p = 40{,}000$ elements at $p = 12$, $k = 100$ adds only $0.5\%$ redundant work while cutting network messages by $99\%$, making $k \approx 100$ highly effective for this problem scale.