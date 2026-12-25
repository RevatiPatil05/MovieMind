# Threads and performance

## What happens when you increase the number of threads?

OpenMP starts a *team* of threads. The loop iterations are shared among them. A processor core can run
one thread at a time (two if the CPU has hyper-threading). `omp_get_num_procs()` tells how many *logical
processors* the computer has; the demo prints this number.

Typical curve of speedup against threads:

| Threads | What happens | Why |
|---|---|---|
| 1 up to the number of physical cores | Speedup rises, close to linear | Each thread has its own core |
| Physical cores up to logical processors | Small extra gain | Hyper-threads share one core's execution units |
| More than logical processors | No gain, usually slower | The operating system time-slices several threads on one processor: context switches, cache eviction, scheduling overhead |

Other reasons the speedup is below ideal:
* **Memory bandwidth.** Phase 1 reads two long rows of the rating table per movie pair; all cores share the same memory.
* **Serial part (Amdahl's law).** Speedup <= 1 / (f + (1 - f)/p), where f is the serial fraction (loading, writing output) and p the threads. With f = 1% and p = 8: at most 7.5x. With f = 5%: at most 5.9x.
* **Overhead.** Starting threads and handing out iterations costs time; it matters when the work is small.
* **Load imbalance.** Rows of the similarity matrix and users have different amounts of work; `schedule(dynamic)` reduces this.

Efficiency (speedup / threads) normally falls as threads increase.

## "If there are 100 users, can we use 100 threads?"

You *can* ask OpenMP for 100 threads, but it is the wrong way to think about it.

1. **The best thread count depends on the processors, not on the number of users.** OpenMP shares loop
   iterations among a small fixed team; it does not need one thread per user. On an 8-processor laptop only 8
   threads run at the same time, the other 92 would wait and be time-sliced.
2. **Tiny problems are dominated by overhead.** With 100 users Phase 1 does 100 multiplications per movie pair instead of 6,040, so
   the work per thread is very small and thread start-up and scheduling become a large share.
3. **Chunk size limits parallelism in Phase 2.** The loop over users uses `schedule(dynamic, 16)`: 100 users become
   only ceil(100/16) = 7 chunks, so at most 7 threads can have work in Phase 2.
4. **Expected result:** for 100 users the best time is at a small thread count (about the number of cores);
   100 threads is the same or slower. Prove it live: run `recommender_demo` with 100 users, then menu option 3.

## How to produce the thread-scaling table and graph

1. Run `recommender_demo`; enter users = 6040, movies = 3952 (full size). Choose menu option 3.
2. It runs 1, 2, 4, ... up to the number of logical processors, then 2x that number, and prints time, speedup, efficiency and
   whether the output is identical to sequential. Because sequential and OpenMP run in the same program with the same
   compiler flags, the comparison is fair.
3. Repeat 3 times (laptop plugged in, "Best performance" power mode, other programs closed) and average.
4. Repeat with 100 users x 500 movies to show how small problems behave.
5. Put the tables and a speedup/efficiency graph in the report. Always write down your CPU model, physical cores and logical processors.
