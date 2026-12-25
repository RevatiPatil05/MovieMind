# Backend Testing and Verification

## 1. Compilation

- Sequential version: Successful
- OpenMP version: Successful
- No compilation errors or warnings.

## 2. Dataset

- Movies used: 3,952
- Ratings loaded: 1,000,209
- Users used: 6,040

## 3. OpenMP Performance

- Threads used: 12
- Similarity calculation: 0.443 seconds
- Recommendation calculation: 3.630 seconds
- Total computing time: 4.073 seconds

## 4. Output Verification

| Version    | Checksum         |
| ---------- | ---------------- |
| Sequential | 37f48f06628f1ffc |
| OpenMP     | 37f48f06628f1ffc |

## 5. Conclusion

Both sequential and OpenMP versions generated identical checksums. This confirms that parallel execution preserves the recommendation results.
