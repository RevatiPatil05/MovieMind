/*
 * recommender_seq.c  -  SEQUENTIAL item-based collaborative filtering.
 *
 * Two ways to run it:
 *   1) INTERACTIVE (just run it, it asks questions):
 *          ./recommender_seq
 *   2) With arguments (used by the benchmark scripts):
 *          ./recommender_seq ratings.dat MAX_USERS MAX_ITEMS [output_file]
 */
#include "common.h"

int main(int argc, char **argv)
{
    if (argc >= 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) { print_usage(argv[0], 0); return 0; }
    int interactive = (argc < 4);
    char path[512] = "ratings.dat";
    int max_users, max_items;
    const char *out = NULL;

    if (interactive) {
        interactive_setup("SEQUENTIAL", path, sizeof path, &max_users, &max_items, NULL, 0);
        out = "recommendations_seq.txt";
    } else {
        snprintf(path, sizeof path, "%s", argv[1]);
        max_users = atoi(argv[2]);
        max_items = atoi(argv[3]);
        out = argc > 4 ? argv[4] : NULL;
    }

    /* ---------- load (not part of the measured compute time) ---------- */
    if (interactive) printf("Loading data ...\n");
    double t0 = wtime();
    Data d = load_data(path, max_users, max_items);
    double t_load = wtime() - t0;
    const int U = d.num_users, I = d.num_items;

// Allocate memory for the movie similarity matrix
float *sim = calloc((size_t)I * I, sizeof(float));

// Allocate memory for recommended movie IDs
int *ri = calloc((size_t)U * TOP_N, sizeof(int));

// Allocate memory for predicted movie ratings
float *rs = calloc((size_t)U * TOP_N, sizeof(float));

// Allocate memory to track movies already watched
char *seen = calloc(I, sizeof(char));

    // Check whether all memory allocations were successful
    if (sim == NULL || ri == NULL || rs == NULL || seen == NULL)
    {
        // Display an error message
        fprintf(stderr, "Error: Memory allocation failed.\n");

        // Free all successfully allocated memory
        free(sim);
        free(ri);
        free(rs);
        free(seen);

        // Release the memory used by the dataset
        free_data(&d);

        // Stop the program because memory is unavailable
        return 1;
    }

  
    /* ---------- PHASE 1: item-item similarity matrix ---------- */
    if (interactive) printf("Phase 1: computing similarity between all pairs of movies ...\n");
    double t1 = wtime();
    for (int a = 0; a < I; a++) {
        sim[(size_t)a * I + a] = 0.0f;
        for (int b = a + 1; b < I; b++) {
            float s = cosine(&d, a, b);
            sim[(size_t)a * I + b] = s;
            sim[(size_t)b * I + a] = s;
        }
    }
    double t2 = wtime();

    /* ---------- PHASE 2: top-N recommendations for every user ---------- */
    if (interactive) printf("Phase 2: generating top-%d recommendations for every user ...\n", TOP_N);
    for (int u = 0; u < U; u++)
        recommend_one_user(&d, sim, u, seen, ri + (size_t)u * TOP_N, rs + (size_t)u * TOP_N);
    double t3 = wtime();

    if (out) write_recs(out, &d, ri, rs);

    print_report("SEQUENTIAL", path, &d, 1, t_load, t2 - t1, t3 - t2,
                 checksum(&d, ri, rs));

    if (interactive) {
        printf("All recommendations were saved in: %s\n", out);
        char **titles = load_titles_near(path, d.num_items);
        for (;;) {
            int u = ask_int("\nEnter a user ID to see that user's recommendations (0 = finish)", 0, d.num_users, 0);
            if (u == 0) break;
            show_recommendations(&d, titles, ri, rs, u - 1);
        }
        printf("\nPress Enter to exit ...");
                // Free memory allocated for movie titles
        if (titles != NULL)
        {
            for (int i = 1; i <= d.num_items; i++)
            {
                free(titles[i]);
            }
            free(titles);
        }
        char tmp[8]; read_line(tmp, sizeof tmp);
    } else {
        /* machine-readable line for the benchmark scripts:
           RESULT,version,users,items,ratings,threads,load,sim,rec,total,checksum */
        printf("RESULT,seq,%d,%d,%ld,1,%.6f,%.6f,%.6f,%.6f,%016llx\n",
               U, I, d.num_ratings, t_load, t2 - t1, t3 - t2, t3 - t1,
               (unsigned long long)checksum(&d, ri, rs));
    }

        // Free memory used by the recommendation system
    free(sim);
    free(ri);
    free(rs);
    free(seen);

    // Release memory used by the dataset
    free_data(&d);
    
return 0;

}