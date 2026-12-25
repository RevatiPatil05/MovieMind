#!/bin/bash
# Hand-checkable test.  Run from the project folder after `make`:   bash tests/test_tiny.sh
# data/tiny.dat has 3 users and 3 movies. The expected values below were calculated BY HAND
# (see docs/CORRECTNESS.md):  user 2 -> movie 3 : 2.2326     user 3 -> movie 2 : 2.1498
set -e
./recommender_seq data/tiny.dat 3 3 /tmp/tiny_seq.txt > /dev/null
./recommender_omp data/tiny.dat 3 3 2 /tmp/tiny_omp.txt > /dev/null
cmp /tmp/tiny_seq.txt /tmp/tiny_omp.txt && echo "PASS  sequential and OpenMP outputs identical"
check() {   # line, movie, expected value
  got=$(awk -v u="$1" -v m="$2" '$1==u { split($2,a,":"); if (a[1]==m) print a[2] }' /tmp/tiny_seq.txt)
  ok=$(awk -v g="$got" -v e="$3" 'BEGIN { d=g-e; if (d<0) d=-d; print (d<0.0002) ? "yes" : "no" }')
  if [ "$ok" = "yes" ]; then echo "PASS  user $1, movie $2: program $got, hand calculation $3"
  else echo "FAIL  user $1, movie $2: program '$got', hand calculation $3"; exit 1; fi
}
check 2 3 2.2326
check 3 2 2.1498
echo "All tiny-example tests passed."
