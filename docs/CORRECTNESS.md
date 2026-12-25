# How we check that the answers are correct

"Sequential output = parallel output" only proves the *parallel* code copies the *sequential* code.
It does not prove the sequential code is right. So we check in four layers.

## Layer 1 - A tiny example calculated by hand (`data/tiny.dat`)

3 users, 3 movies. Rating vectors per movie (user 1, user 2, user 3):

| Movie | Ratings | Length (norm) |
|---|---|---|
| 1 | (5, 4, 5) | sqrt(66) = 8.1240 |
| 2 | (4, 5, 0) | sqrt(41) = 6.4031 |
| 3 | (1, 0, 2) | sqrt(5)  = 2.2361 |

Dot products: M1.M2 = 40, M1.M3 = 15, M2.M3 = 4.
Cosine similarities: sim(1,2) = 40/(8.1240 x 6.4031) = 0.7690, sim(1,3) = 15/(8.1240 x 2.2361) = 0.8257,
sim(2,3) = 4/(6.4031 x 2.2361) = 0.2794.

**User 2** rated movie 1 = 4 and movie 2 = 5. Only movie 3 is unseen:
numerator = 0.8257 x 4 + 0.2794 x 5 = 4.6998; sum of similarities = 1.1051;
score = 4.6998 / (1.1051 + 1) = **2.2326**.

**User 3** rated movie 1 = 5 and movie 3 = 2. Only movie 2 is unseen:
numerator = 0.7690 x 5 + 0.2794 x 2 = 4.4038; sum = 1.0484; score = 4.4038 / 2.0484 = **2.150**.

**User 1** rated all three movies, so there is nothing to recommend.

The program prints `2 3:2.232560` and `3 2:2.149801`. Run it yourself: `bash tests/test_tiny.sh`.

## Layer 2 - Independent re-computation on the real data (demo menu option 2)

The self-test re-computes results with a *different method* from the main code:

| Test | What it checks |
|---|---|
| 1 | Sequential and OpenMP outputs are identical (every number, bit for bit) |
| 2 | For ALL users: only unrated movies are recommended, no duplicates, sorted best first, score within the rating range |
| 3 | 200 random movie pairs: cosine re-computed from the raw rating lists in double precision (no dense table) and compared with the matrix; also similarity(a,b) = similarity(b,a) |
| 4 | 20 random users: all candidate scores re-computed in double precision and fully sorted; top 10 compared with the program's list |

## Layer 3 - Sequential vs OpenMP, every run

* `recommender_demo` compares all result arrays with `memcmp` (bit for bit).
* The batch programs print an FNV-1a style 64-bit checksum; `tools/run_benchmark.py` also compares the output files byte by byte.

Why they can be identical: the dot products use integers (exact, order does not matter); each user's
float sum runs in a fixed order inside one thread; ties are broken by the lower movie ID; and the compiler
flag `-ffp-contract=off` stops fused multiply-add from changing the rounding.

## Layer 4 - Plausibility by eye

Demo menu option 1 shows a user's five highest-rated movies and their top-10 recommendations *with
movie names* (needs `movies.dat`). Check that the recommendations are reasonable for the user's taste.

## What we do NOT verify (be honest in the viva)

We verify that the code computes the formula correctly. We have **not** measured how *good* the
recommendations are (RMSE, precision@10 on a hidden test set). That is listed as future work.
