# Limitations and how to make the project scalable

## Limitations

| # | Limitation | Why it matters |
|---|---|---|
| 1 | The similarity matrix is **dense**: items x items floats | Memory grows with items squared: 3,952 movies = 62 MB, 50,000 items = 10 GB |
| 2 | The rating table is **dense** and about 96% zeros | Phase 1 cost is items^2 x users whatever the sparsity; most multiplications are 0 x something |
| 3 | Runs on **one computer** (shared memory only) | Cannot use a cluster |
| 4 | **Recommendation quality is not measured** (no RMSE, no precision@10 on a hidden test set) | We prove the computation is correct, not that the suggestions are the best |
| 5 | **Offline / batch**: new ratings mean recomputing everything | No real-time or incremental updates |
| 6 | **Cold start**: a new user or movie has no ratings | No recommendation for them |
| 7 | Simple scoring formula (damped weighted average, no bias or mean-centering) | Popular and obscure movies are not handled separately |
| 8 | Larger datasets were made by **copying users** | Artificial users; not real growth |
| 9 | Performance measured on **one laptop**, few repetitions, with run-to-run noise | Numbers are indicative; speedup depends on hardware |
| 10 | Bit-identical output depends on the compile flags (`-ffp-contract=off`) | A different compiler setting could change low-order digits |
| 11 | Terminal only: no user interface or web service | Not usable by end customers yet |

## How to make it scalable (roadmap)

| Step | Change | Effect |
|---|---|---|
| 1 | Store each movie's ratings as a **sparse list (CSR)** and compute dot products by merging lists | Cost follows the number of ratings, not users x items: roughly 25x fewer operations at 4% density |
| 2 | Keep only the **top K most similar movies** per movie (e.g. K = 50) | Memory items x K instead of items^2; Phase 2 faster |
| 3 | **Cache blocking (tiling)** and SIMD in Phase 1 | Better use of cache and vector units; improves speedup with many threads |
| 4 | **Hybrid MPI + OpenMP**: split movie rows (Phase 1) and users (Phase 2) across machines; threads inside each machine | Scales beyond one computer |
| 5 | **GPU (CUDA)**: cosine similarity is a normalised matrix product R^T R | Thousands of cores for Phase 1 |
| 6 | **Incremental updates**: recompute only the rows touched by new ratings; precompute recommendations offline and serve them from a cache or API | Real-time usage |
| 7 | **Evaluate quality**: train/test split, RMSE, precision@10, recall@10 | Shows the recommendations are useful |
| 8 | **Cold start**: fall back to popular movies, or use genres from `movies.dat` | Handles new users and movies |
| 9 | Engineering: automated tests, configuration file, logging, web API | Closer to a product |

## What to say when Sir asks "is it scalable / sellable?"

"Our project demonstrates the parallelisation principle and scales across the cores of one machine: about 5x on 8 threads in our measurement. It is not a production system. Its main limits are the dense similarity matrix and single-machine memory, and we know the next steps: sparse storage, top-K neighbours, tiling, MPI+OpenMP or GPU, incremental updates and a quality evaluation."
