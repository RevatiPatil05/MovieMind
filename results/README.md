# Measured results (team laptop, Windows, MSYS2 UCRT64 gcc)

`results.csv` / `summary.csv` and the PNG graphs come from the first measurement session
(MovieLens 1M, 6040 users x 3952 movies; 2x dataset with 12,080 users).

Honest notes
* Each configuration was run **once**. The (identical, serial) load phase took 0.52 s in some runs and
  1.16 s in others, so the machine speed varied; treat the numbers as indicative.
* OpenMP with 1 thread was slower than the sequential build (167.9 s vs 131.7 s): parallel-region
  overhead plus noise, and the two programs were built separately.
* Efficiency above 100% (2x dataset, 4 threads) is a measurement artefact, not real.
* All OpenMP runs produced the same checksum as the sequential run (37f48f06628f1ffc).
* `recommender_demo` runs sequential and OpenMP from the SAME binary, so a re-measurement with
  it (menu option 3, thread-scaling test) is the cleaner comparison. Repeat 3 times and average.
