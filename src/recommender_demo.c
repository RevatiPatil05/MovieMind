/*
 * recommender_demo.c  -  ONE interactive program that shows the whole project.
 *
 *   ./recommender_demo
 *
 * It ASKS for: ratings file, number of users, number of movies, number of threads.
 * Then it
 *   1. runs the SEQUENTIAL version and the OpenMP version (same program, same
 *      compiler flags, so the comparison is fair),
 *   2. proves both give identical recommendations,
 *   3. prints time, speedup and efficiency,
 * and offers a menu:
 *   - show recommendations (with movie names) for any user,
 *   - run an independent correctness self-test,
 *   - run a thread-scaling test (1, 2, 4, ... threads, even more than the CPU has),
 *   - change users / movies / threads and run again.
 */
#include "common.h"
#include <omp.h>

/* ------------------------------------------------------------------ */
/* The two implementations. They call the SAME kernels from common.h;  */
/* the only difference is the "#pragma omp" line.                      */
/* ------------------------------------------------------------------ */
static void run_seq(const Data *d, float *sim, int *ri, float *rs, double *t_sim, double *t_rec)
{
    const int U = d->num_users, I = d->num_items;
    char *seen = calloc(I, 1);
    double t0 = wtime();
    for (int a = 0; a < I; a++) {
        sim[(size_t)a * I + a] = 0.0f;
        for (int b = a + 1; b < I; b++) {
            float s = cosine(d, a, b);
            sim[(size_t)a * I + b] = s;
            sim[(size_t)b * I + a] = s;
        }
    }
    double t1 = wtime();
    for (int u = 0; u < U; u++)
        recommend_one_user(d, sim, u, seen, ri + (size_t)u * TOP_N, rs + (size_t)u * TOP_N);
    double t2 = wtime();
    free(seen);
    *t_sim = t1 - t0;
    *t_rec = t2 - t1;
}

static void run_par(const Data *d, float *sim, int *ri, float *rs, int threads,
                    double *t_sim, double *t_rec)
{
    const int U = d->num_users, I = d->num_items;
    omp_set_num_threads(threads);
    double t0 = wtime();
    #pragma omp parallel for schedule(dynamic, 4)
    for (int a = 0; a < I; a++) {
        sim[(size_t)a * I + a] = 0.0f;
        for (int b = a + 1; b < I; b++) {
            float s = cosine(d, a, b);
            sim[(size_t)a * I + b] = s;
            sim[(size_t)b * I + a] = s;
        }
    }
    double t1 = wtime();
    #pragma omp parallel
    {
        char *seen = calloc(I, 1);
        #pragma omp for schedule(dynamic, 16)
        for (int u = 0; u < U; u++)
            recommend_one_user(d, sim, u, seen, ri + (size_t)u * TOP_N, rs + (size_t)u * TOP_N);
        free(seen);
    }
    double t2 = wtime();
    *t_sim = t1 - t0;
    *t_rec = t2 - t1;
}

/* bit-for-bit comparison of two result sets */
static int same_result(const int *ra, const float *sa, const int *rb, const float *sb, size_t total)
{
    return memcmp(ra, rb, total * sizeof(int)) == 0 && memcmp(sa, sb, total * sizeof(float)) == 0;
}

/* ------------------------------------------------------------------ */
/* State of the demo                                                   */
/* ------------------------------------------------------------------ */
typedef struct {
    char  path[512];
    int   U, I, T, cores;
    Data  d;
    float *sim;
    int   *ri_seq, *ri_par;
    float *rs_seq, *rs_par;
    double seq_total, par_total;
    char **titles;
    int   have_results;
} Demo;

static void release(Demo *s)
{
    if (s->have_results) {
        free_data(&s->d);
        free(s->sim); free(s->ri_seq); free(s->ri_par); free(s->rs_seq); free(s->rs_par);
        s->have_results = 0;
    }
}

/* load, run sequential, run parallel, compare, print table */
static void run_compare(Demo *s)
{
    release(s);
    printf("\nLoading data (users 1..%d, movies 1..%d) ...\n", s->U, s->I);
    double t0 = wtime();
    s->d = load_data(s->path, s->U, s->I);
    printf("  loaded %ld ratings from %d users and %d movies in %.2f s (not counted in timings)\n",
           s->d.num_ratings, s->d.num_users, s->d.num_items, wtime() - t0);

    const int U = s->d.num_users, I = s->d.num_items;
    size_t total = (size_t)U * TOP_N;
    s->sim    = malloc((size_t)I * I * sizeof(float));
    s->ri_seq = malloc(total * sizeof(int));
    s->ri_par = malloc(total * sizeof(int));
    s->rs_seq = malloc(total * sizeof(float));
    s->rs_par = malloc(total * sizeof(float));
    s->have_results = 1;

    double a1, a2, b1, b2;
    printf("Running SEQUENTIAL version (1 thread) ...\n");
    run_seq(&s->d, s->sim, s->ri_seq, s->rs_seq, &a1, &a2);
    s->seq_total = a1 + a2;
    printf("  done in %.3f s\n", s->seq_total);

    printf("Running OpenMP version with %d thread(s) ...\n", s->T);
    run_par(&s->d, s->sim, s->ri_par, s->rs_par, s->T, &b1, &b2);
    s->par_total = b1 + b2;
    printf("  done in %.3f s\n", s->par_total);

    write_recs("recommendations_seq.txt", &s->d, s->ri_seq, s->rs_seq);
    write_recs("recommendations_omp.txt",  &s->d, s->ri_par, s->rs_par);

    double sp = s->seq_total / s->par_total;
    printf("\n==================== RESULT ====================\n");
    printf("Users: %d   Movies: %d   Ratings: %ld   Threads: %d\n", U, I, s->d.num_ratings, s->T);
    printf("                         Phase 1      Phase 2        TOTAL\n");
    printf("  Sequential        %10.3f s %10.3f s %10.3f s\n", a1, a2, s->seq_total);
    printf("  OpenMP (%2d thr)   %10.3f s %10.3f s %10.3f s\n", s->T, b1, b2, s->par_total);
    printf("  Speedup    = T_seq / T_par     = %.2f\n", sp);
    printf("  Efficiency = Speedup / threads = %.1f %%\n", 100.0 * sp / s->T);
    if (same_result(s->ri_seq, s->rs_seq, s->ri_par, s->rs_par, total))
        printf("  CORRECTNESS: sequential and OpenMP recommendations are IDENTICAL\n"
               "               (all %d users, bit-for-bit; checksum %016llx)\n",
               U, (unsigned long long)checksum(&s->d, s->ri_seq, s->rs_seq));
    else
        printf("  CORRECTNESS: *** MISMATCH between sequential and OpenMP results ***\n");
    printf("  Files written: recommendations_seq.txt, recommendations_omp.txt\n");
    if (s->T > s->cores)
        printf("  Note: %d threads > %d logical processors, so extra threads only add overhead.\n",
               s->T, s->cores);
    printf("================================================\n");
}

/* ------------------------------------------------------------------ */
/* Menu 1: show recommendations for one user                           */
/* ------------------------------------------------------------------ */
static void show_user(Demo *s)
{
    int u = ask_int("Enter user ID", 1, s->d.num_users, 1) - 1;
    show_recommendations(&s->d, s->titles, s->ri_par, s->rs_par, u);
}

/* ------------------------------------------------------------------ */
/* Menu 2: correctness self-test, independent of the main code         */
/* ------------------------------------------------------------------ */
typedef struct { double score; int item; } Cand;

static int cmp_cand(const void *a, const void *b)
{
    const Cand *x = a, *y = b;
    if (x->score != y->score) return x->score < y->score ? 1 : -1;
    return x->item - y->item;
}

static unsigned lcg(unsigned *st) { *st = *st * 1664525u + 1013904223u; return *st >> 8; }

static void self_test(Demo *s)
{
    const Data *d = &s->d;
    const int U = d->num_users, I = d->num_items;
    const float *sim = s->sim;
    const int *ri = s->ri_par;
    const float *rs = s->rs_par;
    unsigned st = 12345u;
    char *seen = calloc(I, 1);
    long bad;

    printf("\n--------------- CORRECTNESS SELF-TEST ---------------\n");

    /* Test 1: sequential == parallel */
    int same = same_result(s->ri_seq, s->rs_seq, s->ri_par, s->rs_par, (size_t)U * TOP_N);
    printf("Test 1  sequential vs OpenMP output identical        : %s\n", same ? "PASS" : "FAIL");

    /* Test 2: rules every recommendation list must obey (all users) */
    int maxr = 0;
    for (long k = 0; k < d->num_ratings; k++) if (d->u_rat[k] > maxr) maxr = d->u_rat[k];
    bad = 0;
    for (int u = 0; u < U; u++) {
        for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++) seen[d->u_item[k]] = 1;
        for (int k = 0; k < TOP_N; k++) {
            int it = ri[(size_t)u * TOP_N + k];
            float sc = rs[(size_t)u * TOP_N + k];
            if (it < 0) { for (int q = k; q < TOP_N; q++) if (ri[(size_t)u * TOP_N + q] >= 0) bad++; break; }
            if (it >= I || seen[it]) bad++;                              /* only UNRATED movies */
            for (int q = 0; q < k; q++) if (ri[(size_t)u * TOP_N + q] == it) bad++;   /* no duplicates */
            if (k > 0 && sc > rs[(size_t)u * TOP_N + k - 1]) bad++;      /* sorted best first */
            if (sc < 0.0f || sc > (float)maxr) bad++;                    /* sensible score range */
        }
        for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++) seen[d->u_item[k]] = 0;
    }
    printf("Test 2  rules for all %5d users (unrated, no dup, sorted): %s (%ld violations)\n",
           U, bad == 0 ? "PASS" : "FAIL", bad);

    /* Test 3: recompute 200 similarities with a DIFFERENT method:
       raw ratings list, double precision, no dense table */
    int pairs = I > 1 ? 200 : 0;
    bad = 0;
    double worst = 0.0;
    for (int p = 0; p < pairs; p++) {
        int a = lcg(&st) % I, b = lcg(&st) % I;
        if (a == b) { p--; continue; }
        double na = 0, nb = 0, dot = 0;
        for (int u = 0; u < U; u++) {
            int ra = 0, rb = 0;
            for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++) {
                if (d->u_item[k] == a) ra = d->u_rat[k];
                if (d->u_item[k] == b) rb = d->u_rat[k];
            }
            na += (double)ra * ra; nb += (double)rb * rb; dot += (double)ra * rb;
        }
        double expect = (na > 0 && nb > 0) ? dot / (sqrt(na) * sqrt(nb)) : 0.0;
        double got = sim[(size_t)a * I + b];
        double err = fabs(expect - got);
        if (err > worst) worst = err;
        if (err > 1e-5 || sim[(size_t)a * I + b] != sim[(size_t)b * I + a]) bad++;
    }
    printf("Test 3  %3d random cosine similarities re-computed    : %s (largest error %.2e)\n",
           pairs, bad == 0 ? "PASS" : "FAIL", worst);

    /* Test 4: recompute recommendations of 20 users with a different method:
       double precision + full sort of ALL candidates */
    int nusers = U < 20 ? U : 20;
    bad = 0;
    Cand *c = malloc((size_t)I * sizeof(Cand));
    for (int t = 0; t < nusers; t++) {
        int u = lcg(&st) % U, nc = 0;
        for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++) seen[d->u_item[k]] = 1;
        for (int i = 0; i < I; i++) {
            if (seen[i]) continue;
            double num = 0, den = 0;
            for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++) {
                double sv = sim[(size_t)i * I + d->u_item[k]];
                num += sv * d->u_rat[k];
                den += sv;
            }
            if (den <= 0) continue;
            c[nc].score = num / (den + DAMP); c[nc].item = i; nc++;
        }
        for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++) seen[d->u_item[k]] = 0;
        qsort(c, nc, sizeof(Cand), cmp_cand);
        for (int k = 0; k < TOP_N; k++) {
            int got = ri[(size_t)u * TOP_N + k];
            if (k >= nc) { if (got >= 0) bad++; continue; }
            if (got != c[k].item && fabs(c[k].score - rs[(size_t)u * TOP_N + k]) > 1e-4) bad++;
        }
    }
    free(c);
    printf("Test 4  top-%d lists of %2d random users re-computed    : %s (%ld differences)\n",
           TOP_N, nusers, bad == 0 ? "PASS" : "FAIL", bad);
    printf("(Hand-checkable example: see data/tiny.dat and docs/CORRECTNESS.md)\n");
    printf("-----------------------------------------------------\n");
    free(seen);
}

/* ------------------------------------------------------------------ */
/* Menu 3: thread-scaling test                                         */
/* ------------------------------------------------------------------ */
static void scaling_test(Demo *s)
{
    int list[16], n = 0;
    for (int t = 1; t <= s->cores && n < 12; t *= 2) list[n++] = t;
    if (list[n - 1] != s->cores) list[n++] = s->cores;
    list[n++] = 2 * s->cores;
    printf("\nThis runs the OpenMP version %d times (threads:", n);
    for (int k = 0; k < n; k++) printf(" %d", list[k]);
    printf(").\nSequential time for reference: %.3f s. Continue? (1 = yes, 0 = no)\n", s->seq_total);
    if (!ask_int("Your choice", 0, 1, 1)) return;

    size_t total = (size_t)s->d.num_users * TOP_N;
    int *ri = malloc(total * sizeof(int));
    float *rs = malloc(total * sizeof(float));
    printf("\n Threads |   Time (s) | Speedup | Efficiency | Same as sequential\n");
    printf("---------+------------+---------+------------+-------------------\n");
    for (int k = 0; k < n; k++) {
        double t1, t2;
        run_par(&s->d, s->sim, ri, rs, list[k], &t1, &t2);
        double tt = t1 + t2, sp = s->seq_total / tt;
        printf(" %7d | %10.3f | %7.2f | %9.1f%% | %s%s\n", list[k], tt, sp, 100.0 * sp / list[k],
               same_result(s->ri_seq, s->rs_seq, ri, rs, total) ? "YES" : "NO !!!",
               list[k] > s->cores ? "   (more threads than processors)" : "");
        fflush(stdout);
    }
    free(ri); free(rs);
    printf("\nRead the table: speedup grows while threads <= processors, then flattens or drops.\n");
}

/* ------------------------------------------------------------------ */
static void ask_settings(Demo *s, int first)
{
    int mu, mi;
    long n;
    if (first) {
        printf("==============================================================\n");
        printf("  Movie Recommendation System  -  interactive demo\n");
        printf("  Sequential vs OpenMP, item-based collaborative filtering\n");
        printf("==============================================================\n");
        for (;;) {
            ask_str("Enter ratings file name", s->path, sizeof s->path, "ratings.dat");
            if (file_exists(s->path)) break;
            printf("  File '%s' not found. Copy it into this folder or type its full path.\n", s->path);
        }
        s->titles = load_titles_near(s->path, 100000);
    }
    printf("Scanning file ...\n");
    scan_limits(s->path, &mu, &mi, &n);
    if (n == 0) { printf("No valid ratings found (expected UserID::MovieID::Rating::Timestamp).\n"); exit(1); }
    printf("Dataset: %ld ratings, %d users, movie IDs up to %d.\n\n", n, mu, mi);
    printf("USERS  : how many users (IDs 1,2,3...) to produce recommendations for. More users = more work.\n");
    s->U = ask_int("Enter number of users ", 1, mu, mu);
    printf("MOVIES : how many movies (IDs 1,2,3...) to consider. More movies = much more work (grows with the square).\n");
    s->I = ask_int("Enter number of movies", 1, mi, mi);
    printf("THREADS: how many CPU threads share the work. The best choice is about the number of processors.\n");
    printf("This computer has %d logical processors.\n", s->cores);
    s->T = ask_int("Enter number of threads", 1, 256, s->cores);
}

int main(void)
{
    Demo s;
    memset(&s, 0, sizeof s);
    s.cores = omp_get_num_procs();
    ask_settings(&s, 1);
    run_compare(&s);

    for (;;) {
        printf("\n------------------------------ MENU ------------------------------\n");
        printf("  1. Show recommendations for a user (with movie names)\n");
        printf("  2. Run correctness self-test\n");
        printf("  3. Thread-scaling test (1, 2, 4 ... threads)\n");
        printf("  4. Change users / movies / threads and run again\n");
        printf("  0. Exit\n");
        int c = ask_int("Your choice", 0, 4, 0);
        if (c == 0) break;
        if (c == 1) show_user(&s);
        else if (c == 2) self_test(&s);
        else if (c == 3) scaling_test(&s);
        else if (c == 4) { ask_settings(&s, 0); run_compare(&s); }
    }
    release(&s);
    printf("Goodbye.\n");
    return 0;
}
