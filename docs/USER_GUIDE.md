# User guide - for someone who has never seen this project

## What is this program?
It suggests movies. For every user it looks at the movies that user rated, finds *similar* movies the user has not
seen, and recommends the best 10. It does this two ways: **sequentially** (one CPU thread) and with **OpenMP**
(many CPU threads at once), so you can see how much faster the parallel version is.

## What you need in the folder
`ratings.dat` (MovieLens 1M, from grouplens.org) and, optionally, `movies.dat` (to see movie names instead of numbers).

## How to start
* Windows (Command Prompt or the VS Code terminal), inside the project folder:  `recommender_demo.exe`
  (or `.\recommender_omp.exe`). Do **not** type a `/` in front of the name.
* MSYS2 / Linux:  `./recommender_demo`
* For a short help text:  `recommender_omp.exe --help`

## The questions the program asks

| Question | What to type | What it means |
|---|---|---|
| Enter ratings file name | Enter (uses `ratings.dat`) or another file name | The data file with the ratings |
| Enter number of users | A number from 1 to the maximum shown | How many users (IDs 1, 2, 3 ...) get recommendations. More users = more work |
| Enter number of movies | A number from 1 to the maximum shown | How many movies (IDs 1, 2, 3 ...) are considered. More movies = much more work, because every pair of movies is compared |
| Enter number of threads | A number, e.g. the number of processors shown | How many CPU threads share the work. Using more threads than processors does not help |

Pressing Enter accepts the value in `[Enter = ...]`. If you type something invalid, the program explains and asks again.

## What the result means

```
=============== RESULT: OpenMP (PARALLEL) ===============
INPUT
  Ratings file ..................... ratings.dat       <- the data used
  Number of users used ............. 800               <- your answers
  Number of movies used ............ 600
  Ratings loaded ................... 55014             <- ratings that fall inside those limits
  Threads used ..................... 2
TIME
  Loading the file ................. 0.015 s           <- reading the file (not compared)
  Phase 1 - similarity of movies ... 0.020 s           <- compare every pair of movies
  Phase 2 - recommendations ........ 0.025 s           <- top 10 movies for every user
  TOTAL computing time ............. 0.045 s           <- Phase 1 + Phase 2  (this is what we compare)
CHECK
  Checksum of all recommendations .. 8f1380e6a2cca5bf  <- a fingerprint of every recommendation
```
(Example from a small test file; the real dataset takes much longer.)

* **Checksum:** run the sequential and the OpenMP program with the same users and movies. If the checksums
  are identical, both programs produced exactly the same recommendations.
* **Speedup** = sequential time / parallel time. **Efficiency** = speedup / number of threads.
  `recommender_demo` calculates both for you.
* After the result the program asks for a **user ID** and shows that user's favourite movies and the
  10 recommended movies with their predicted rating (type `0` to finish).

## Three programs, one idea

| Program | Use it when |
|---|---|
| `recommender_demo` | You want the full demonstration: both versions, comparison, self-test, thread-scaling test |
| `recommender_seq` | You want only the sequential version |
| `recommender_omp` | You want only the OpenMP version |

## Frequently asked questions
* **"File not found"** - copy `ratings.dat` into the folder you are running from, or type its full path.
* **It takes a long time** - with all 6,040 users and 3,952 movies the sequential version takes about two minutes on a laptop. Try fewer users and movies first (for example 1000 and 500).
* **Does more threads always mean faster?** No. See `THREADS.md`.
* **Are the recommendations good?** We checked the *calculation* thoroughly (see `CORRECTNESS.md`), but we have not measured recommendation quality; see `LIMITATIONS_AND_SCALABILITY.md`.
