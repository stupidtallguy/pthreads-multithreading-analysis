
# Multithreaded Systems and Performance Analysis with Pthreads

This project explores **multithreaded programming**, **synchronization mechanisms**, and **performance analysis** using **POSIX Threads (pthreads)**.  
It includes two main components:

1. **Multithreaded Producer–Consumer System** — debugging and redesigning a concurrent data-sharing model for correctness and graceful shutdown.  
2. **Monte Carlo π Estimation** — implementing and optimizing sequential and parallel versions, analyzing scalability, accuracy, and profiling results.

---


```text
.⚙️ Build and Run
Requirements

OS: Linux or any Unix-like environment

Compiler: gcc with pthreads support

Optional tools:

gprof (GNU profiler)

perf (Linux performance analysis)


```


---


🧵 **Producer–Consumer System**
Overview

A multithreaded model where several producers and consumers share a bounded buffer.
The objective was to eliminate race conditions, deadlocks, and improper shutdowns, while ensuring full data integrity.

Final Design Highlights

Shared circular buffer protected by:

One pthread_mutex_t

Two condition variables: not_empty and not_full

Producers and consumers coordinate through these conditions.

Global flag or counter indicates when all producers have completed, allowing graceful consumer termination once the buffer empties.

Key Improvements
Issue	Fix
Race conditions on shared indices	Added strict mutex locking
Lost wakeups	Replaced missing pthread_cond_signal with proper broadcast
Deadlock during shutdown	Added shared “producers active” flag
Consumers exiting prematurely	Checked both buffer state and producers flag

Result: Thread-safe, deadlock-free, and correctly synchronized system.

---

🔢 **Monte Carlo π Estimation**

Monte Carlo simulation estimates π by generating random (x, y) points in a unit square and checking whether they fall within the quarter circle (x² + y² ≤ 1).

Implementations
Version	Description
1. Sequential baseline
2. Basic multithreaded version
3. Performance scaling study
4. Thread-local counters, reduced contention
5. Memory and cache-friendly layout optimizations
6. Metrics Collected

Runtime (ms)

Speedup vs. sequential baseline

Parallel efficiency

Accuracy (difference from π)

Profiling data from gprof and perf

📈 Performance and Scalability
Thread Scaling (Task 2)

Experiments across 1–16 threads

Performance nearly linear up to the number of physical cores

Diminishing returns beyond that due to synchronization and cache contention

Plots:

runtime_vs_threads.png

speedup_vs_threads.png

scalability_analysis.png

Optimization Impact (Task 3 & 4)

Thread-local hit counters eliminated shared lock contention.

Cache-friendly memory partitioning prevented false sharing.

Result: Reduced runtime and better scalability across many cores.

Plots:

optimization_comparison.png

cache_partitioning_effect.png
