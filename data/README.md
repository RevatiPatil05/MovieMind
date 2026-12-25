# Data

* `tiny.dat` - 7 ratings, 3 users, 3 movies. Small enough to check by hand (see `docs/CORRECTNESS.md`).
* The real dataset is NOT stored in this repository (size and licence). Download **MovieLens 1M**
  from https://grouplens.org/datasets/movielens/1m/ and copy `ratings.dat` (and `movies.dat`, optional,
  for movie names) into the project folder.

Format of `ratings.dat`: `UserID::MovieID::Rating::Timestamp`, e.g. `1::1193::5::978300760`.

Citation: F. Maxwell Harper and Joseph A. Konstan. 2015. *The MovieLens Datasets: History and Context.*
ACM Transactions on Interactive Intelligent Systems 5, 4, Article 19.
