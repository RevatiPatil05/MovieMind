# Build:  make          (needs gcc with OpenMP: Linux, WSL, or MSYS2 UCRT64 on Windows)
CC     = gcc
# -ffp-contract=off : forbid fused multiply-add so every build does identical float arithmetic
CFLAGS = -O3 -march=native -ffp-contract=off -Wall -std=gnu11

all: recommender_demo recommender_seq recommender_omp

recommender_demo: src/recommender_demo.c src/common.h
	$(CC) $(CFLAGS) -fopenmp -o $@ $< -lm

recommender_seq: src/recommender_seq.c src/common.h
	$(CC) $(CFLAGS) -o $@ $< -lm

recommender_omp: src/recommender_omp.c src/common.h
	$(CC) $(CFLAGS) -fopenmp -o $@ $< -lm

clean:
	rm -f recommender_demo recommender_seq recommender_omp *.exe recommendations_*.txt
