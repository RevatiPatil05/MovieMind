
/*
 * recommender_omp.c - OpenMP version of the same algorithm.
 *
 * Two ways to run it:
 *   1) INTERACTIVE:
 *          ./recommender_omp
 *
 *   2) With arguments:
 *          ./recommender_omp ratings.dat MAX_USERS MAX_ITEMS THREADS [output_file]
 *
 * Phase 1: each item row 'a' of the similarity matrix is an independent task.
 * Phase 2: each user is an independent task (own output slot, own scratch array).
 *
 * No two threads ever write the same memory location.
 */

#include "common.h"
#include <omp.h>

int main(int argc, char **argv)
{
    if (argc >= 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help")))
    {
        print_usage(argv[0], 1);
        return 0;
    }

    int interactive = (argc < 5);

    char path[512] = "ratings.dat";
    int max_users = 0, max_items = 0, threads = 1;
    const char *out = NULL;

    if (interactive)
    {
        interactive_setup("OpenMP (PARALLEL)", path, sizeof path,
                          &max_users, &max_items, &threads,
                          omp_get_num_procs());

        out = "recommendations_omp.txt";
    }
    else
    {
        snprintf(path, sizeof path, "%s", argv[1]);

        max_users = atoi(argv[2]);
        max_items = atoi(argv[3]);
        threads = atoi(argv[4]);

        out = argc > 5 ? argv[5] : NULL;
    }

    omp_set_num_threads(threads);

    if (interactive)
        printf("Loading data ...\n");

    double t0 = wtime();

    Data d = load_data(path, max_users, max_items);

    double t_load = wtime() - t0;

    const int U = d.num_users;
    const int I = d.num_items;

    // Allocate memory for the similarity matrix and recommendation results
    float *sim = malloc((size_t)I * I * sizeof(float));
    int *ri = malloc((size_t)U * TOP_N * sizeof(int));
    float *rs = malloc((size_t)U * TOP_N * sizeof(float));

    // Check whether all main memory allocations were successful
    if (sim == NULL || ri == NULL || rs == NULL)
    {
        fprintf(stderr, "Error: Memory allocation failed in OpenMP version.\n");

        free(sim);
        free(ri);
        free(rs);
        free_data(&d);

        return 1;
    }

    /* ---------- PHASE 1: item-item similarity matrix ---------- */

    /* Row a has (I-a-1) pairs -> uneven work -> schedule(dynamic). */

    if (interactive)
    {
        printf("Phase 1 on %d threads: similarity between all pairs of movies ...\n",
               threads);
    }

    double t1 = wtime();

#pragma omp parallel for schedule(dynamic, 4)
    for (int a = 0; a < I; a++)
    {
        sim[(size_t)a * I + a] = 0.0f;

        for (int b = a + 1; b < I; b++)
        {
            float s = cosine(&d, a, b);

            sim[(size_t)a * I + b] = s;
            sim[(size_t)b * I + a] = s;
        }
    }

    double t2 = wtime();

    /* ---------- PHASE 2: top-N recommendations for every user ---------- */

    if (interactive)
    {
        printf("Phase 2 on %d threads: top-%d recommendations for every user ...\n",
               threads, TOP_N);
    }

    // Records whether any thread failed to allocate its scratch array
    int allocation_failed = 0;

#pragma omp parallel reduction(| : allocation_failed)
    {
        // Each thread gets its own scratch array
        char *seen = calloc(I, 1);

        // Check whether memory allocation was successful
        if (seen == NULL)
        {
            allocation_failed = 1;
        }

#pragma omp for schedule(dynamic, 16)
        for (int u = 0; u < U; u++)
        {
            if (seen != NULL)
            {
                recommend_one_user(
                    &d,
                    sim,
                    u,
                    seen,
                    ri + (size_t)u * TOP_N,
                    rs + (size_t)u * TOP_N);
            }
        }

        free(seen);
    }

    // Stop safely if any thread could not allocate its scratch array
    if (allocation_failed)
    {
        fprintf(stderr, "Error: Memory allocation failed for OpenMP thread.\n");

        free(sim);
        free(ri);
        free(rs);
        free_data(&d);

        return 1;
    }

    double t3 = wtime();

    if (out)
    {
        write_recs(out, &d, ri, rs);
    }

    uint64_t chk = checksum(&d, ri, rs);

    print_report(
        "OpenMP (PARALLEL)",
        path,
        &d,
        threads,
        t_load,
        t2 - t1,
        t3 - t2,
        chk);

    // Keep the title pointer available for cleanup after the interactive section
    char **titles = NULL;

    if (interactive)
    {
        printf("All recommendations were saved in: %s\n", out);

        printf("Tip: run recommender_seq with the same users/movies; "
               "its checksum must be identical.\n");

        titles = load_titles_near(path, d.num_items);

        for (;;)
        {
            int u = ask_int(
                "\nEnter a user ID to see that user's recommendations (0 = finish)",
                0,
                d.num_users,
                0);

            if (u == 0)
                break;

            show_recommendations(&d, titles, ri, rs, u - 1);
        }

        printf("\nPress Enter to exit ...");

        char tmp[8];
        read_line(tmp, sizeof tmp);
    }
    else
    {
        /* Machine-readable line for the benchmark scripts */

        printf(
            "RESULT,omp,%d,%d,%ld,%d,%.6f,%.6f,%.6f,%.6f,%016llx\n",
            U,
            I,
            d.num_ratings,
            threads,
            t_load,
            t2 - t1,
            t3 - t2,
            t3 - t1,
            (unsigned long long)chk);
    }

    // Release memory used for movie titles
    if (titles != NULL)
    {
        for (int i = 1; i <= d.num_items; i++)
        {
            free(titles[i]);
        }

        free(titles);
    }

    // Release all main memory allocations
    free(sim);
    free(ri);
    free(rs);

    // Release memory used by the ratings dataset
    free_data(&d);

    return 0;
}
