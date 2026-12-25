# Parallel Movie Recommendation System (C + OpenMP)

Item-based collaborative filtering (cosine similarity) on the **MovieLens 1M** dataset, with a **sequential**
version and an **OpenMP** version, an **interactive demo**, **correctness self-tests** and a **thread-scaling test**.

## What it does
1. **Phase 1:** computes the similarity between every pair of movies (cosine similarity of their rating columns).
2. **Phase 2:** for every user, scores each unseen movie with a damped weighted average of the user's own ratings and keeps the **top 10**.
3. Runs the work sequentially and with OpenMP, proves the outputs are identical, and reports time, **speedup** (T_seq / T_par) and **efficiency** (speedup / threads).

## Requirements
* `gcc` with OpenMP and `make`
  * Linux / WSL: `sudo apt install build-essential`
  * Windows: install [MSYS2](https://www.msys2.org), open **MSYS2 UCRT64**, run `pacman -S --needed mingw-w64-ucrt-x86_64-toolchain make`
* The dataset: download **MovieLens 1M** from <https://grouplens.org/datasets/movielens/1m/> and copy `ratings.dat` (and `movies.dat` for movie names) into the project folder. It is not stored in this repository (size, licence).

## Build and run
```
make
./recommender_demo
```
The program **asks** for everything:
```
Enter ratings file name [Enter = ratings.dat]:
Dataset: 1000209 ratings, 6040 users, movie IDs up to 3952.
Enter number of users  [1-6040, Enter = 6040]:
Enter number of movies [1-3952, Enter = 3952]:
This computer has 8 logical processors.
Enter number of threads [1-256, Enter = 8]:
```
then runs sequential and OpenMP, prints the comparison table and `CORRECTNESS: ... IDENTICAL`, and shows a menu:
show a user's recommendations with movie names, run the self-test, run the thread-scaling test, or change the inputs.

| Program | Purpose |
|---|---|
| `recommender_demo` | Everything in one interactive program (use this for the demo) |
| `recommender_seq` | Sequential only. Interactive when started without arguments (`--help` explains), or `./recommender_seq ratings.dat USERS MOVIES [out.txt]` |
| `recommender_omp` | OpenMP only. Interactive, or `./recommender_omp ratings.dat USERS MOVIES THREADS [out.txt]` |

## Tests
```
bash tests/test_tiny.sh      # hand-calculated example (data/tiny.dat)
./recommender_demo           # menu option 2: independent self-test on the real data
```
Details: [docs/CORRECTNESS.md](docs/CORRECTNESS.md).

**New to the project?** Read [docs/USER_GUIDE.md](docs/USER_GUIDE.md): what each question means and how to read the results.

## Batch experiments and graphs
```
python tools/run_benchmark.py --data ratings.dat --users 1000 6040 --items 1000 3952 --threads 1 2 4 8 --reps 3
python tools/plot_results.py
python tools/make_scaled_dataset.py ratings.dat ratings_x2.dat 2     # larger dataset: users copied twice
```

## Project structure
```
src/        common.h (loading, cosine, recommendation kernel, checksum, prompts)
            recommender_demo.c  recommender_seq.c  recommender_omp.c
tools/      run_benchmark.py  plot_results.py  make_scaled_dataset.py  make_synthetic.py
tests/      test_tiny.sh  expected_tiny.txt
data/       tiny.dat  README.md (how to get MovieLens 1M)
docs/       USER_GUIDE.md  CORRECTNESS.md  THREADS.md  LIMITATIONS_AND_SCALABILITY.md
results/    measured results of the first session + honest notes
PROMPTS.md  prompts given to the AI assistant
```

## Parallel design in one paragraph
Each movie row of the similarity matrix (Phase 1) and each user (Phase 2) is an independent task. We share them
with `#pragma omp parallel for schedule(dynamic, ...)`. Every iteration writes only its own memory, so there are no
race conditions, locks or atomics. Output is bit-identical to the sequential run because dot products are integer,
float sums have a fixed order, ties are broken by movie ID, and the build uses `-ffp-contract=off`.
See [docs/THREADS.md](docs/THREADS.md) for how performance changes with the number of threads.

## Results (team laptop, first session; see results/README.md for caveats)
MovieLens 1M, 6040 users x 3952 movies, single runs:

| Threads | Time (s) | Speedup | Efficiency |
|---|---|---|---|
| Sequential | 131.70 | 1.00 | 100% |
| OpenMP 4 | 33.27 | 3.96 | 99% |
| OpenMP 8 | 24.70 | 5.33 | 67% |

Test machine: **TODO: CPU model, physical cores / logical processors, RAM, Windows version, gcc version.**

## Limitations and scalability
See [docs/LIMITATIONS_AND_SCALABILITY.md](docs/LIMITATIONS_AND_SCALABILITY.md).

## Team
| Member | Main contributions |
|---|---|
| Akanksha Patil | Dataset selection and validation, input format, sequential workflow, documentation and references |
| Revati Patil | OpenMP design (vs MPI / CUDA), dynamic scheduling, thread-scaling analysis |
| Shreyada Shinde | Environment setup, building and running on Windows, correctness and performance experiments |
| Sakshi Solanki | Algorithm and complexity, code flow, graphs and tables, final report |

## Data citation
F. Maxwell Harper and Joseph A. Konstan. 2015. *The MovieLens Datasets: History and Context.* ACM Transactions on Interactive Intelligent Systems 5(4), Article 19.
