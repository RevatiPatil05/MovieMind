/*
 * common.h  -  Code shared by the sequential and the OpenMP version.
 *
 * Algorithm: ITEM-BASED COLLABORATIVE FILTERING with COSINE SIMILARITY
 *   Step 1: similarity between every pair of movies  (items x items)
 *   Step 2: for every user, predict a score for each movie the user has
 *           NOT rated, then keep the TOP_N best movies.
 *
 * Both versions call exactly the same kernels below, so any difference in
 * output can only come from the parallelisation itself (there is none).
 */
#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <time.h>

#define TOP_N 10  /* recommendations per user            */
#define DAMP 1.0f /* shrinkage: avoids "one neighbour => 5.0 stars" */

typedef struct
{
    int num_users; /* number of users actually used                 */
    int num_items; /* number of items (movie ids) actually used     */
    long num_ratings;
    uint8_t *mat;   /* dense, ITEM-major: mat[item*num_users + user], 0 = not rated */
    int *u_ptr;     /* CSR by user: ratings of user u are u_ptr[u]..u_ptr[u+1]-1 */
    int *u_item;    /* item index of each rating                      */
    uint8_t *u_rat; /* rating value of each rating                    */
    float *norm;    /* Euclidean norm of every item column            */
} Data;
// Declare the cleanup function before it is used
static inline void free_data(Data *d);

/* wall-clock time in seconds (works on Linux and on Windows/MinGW) */
#ifdef _WIN32
#include <windows.h>
static double wtime(void)
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}
#else
static double wtime(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
#endif

/* ------------------------------------------------------------------ */
/* Load a MovieLens file: "UserID::MovieID::Rating::Timestamp" (1M) or tab separated (100K u.data).           */
/* Only users <= max_users and movies <= max_items are kept -> this is */
/* how we create smaller datasets from the full one.                   */
/* ------------------------------------------------------------------ */
static Data load_data(const char *path, int max_users, int max_items)
{
    Data d;
    memset(&d, 0, sizeof d);
    FILE *f = fopen(path, "r");
    if (!f)
    {
        perror("cannot open ratings file");
        exit(1);
    }

    long cap = 1 << 20, n = 0;
    int *tu = malloc(cap * sizeof(int));
    int *ti = malloc(cap * sizeof(int));
    uint8_t *tr = malloc(cap);
    // Check whether all temporary memory allocations were successful
    if (tu == NULL || ti == NULL || tr == NULL)
    {
        fprintf(stderr, "Error: Memory allocation failed while loading ratings.\n");

        free(tu);
        free(ti);
        free(tr);

        fclose(f);
        exit(EXIT_FAILURE);
    }
    int u, i, r, seen_u = 0, seen_i = 0;

    while (fscanf(f, "%d%*[:\t ,]%d%*[:\t ,]%d%*[:\t ,]%*d", &u, &i, &r) == 3)
    {
        if (u > max_users || i > max_items)
            continue;
        if (n == cap)
        {
            // Increase the capacity of the temporary arrays
            long new_cap = cap * 2;

            int *new_tu = realloc(tu, (size_t)new_cap * sizeof(int));
            if (new_tu == NULL)
            {
                fprintf(stderr, "Error: Unable to increase memory for user ratings.\n");
                free(tu);
                free(ti);
                free(tr);
                fclose(f);
                exit(EXIT_FAILURE);
            }
            tu = new_tu;

            int *new_ti = realloc(ti, (size_t)new_cap * sizeof(int));
            if (new_ti == NULL)
            {
                fprintf(stderr, "Error: Unable to increase memory for movie ratings.\n");
                free(tu);
                free(ti);
                free(tr);
                fclose(f);
                exit(EXIT_FAILURE);
            }
            ti = new_ti;

            uint8_t *new_tr = realloc(tr, (size_t)new_cap);
            if (new_tr == NULL)
            {
                fprintf(stderr, "Error: Unable to increase memory for rating values.\n");
                free(tu);
                free(ti);
                free(tr);
                fclose(f);
                exit(EXIT_FAILURE);
            }
            tr = new_tr;

            cap = new_cap;
        }
        tu[n] = u - 1;
        ti[n] = i - 1;
        tr[n] = (uint8_t)r;
        n++;
        if (u > seen_u)
            seen_u = u;
        if (i > seen_i)
            seen_i = i;
    }
    fclose(f);

    d.num_users = seen_u;
    d.num_items = seen_i;
    d.num_ratings = n;

    /* dense item-major matrix */
    d.mat = calloc((size_t)d.num_items * d.num_users, 1);
    // Check whether memory allocation for the ratings matrix was successful
    if (d.mat == NULL && d.num_items > 0 && d.num_users > 0)
    {
        fprintf(stderr, "Error: Unable to allocate memory for the ratings matrix.\n");

        free(tu);
        free(ti);
        free(tr);
        free_data(&d);

        exit(EXIT_FAILURE);
    }
    for (long k = 0; k < n; k++)
        d.mat[(size_t)ti[k] * d.num_users + tu[k]] = tr[k];

    /* CSR by user (counting sort) */
    d.u_ptr = calloc(d.num_users + 1, sizeof(int));
    d.u_item = malloc(n * sizeof(int));
    d.u_rat = malloc(n);
    // Check whether memory allocation for CSR data was successful
    if (d.u_ptr == NULL ||
        (n > 0 && (d.u_item == NULL || d.u_rat == NULL)))
    {
        fprintf(stderr, "Error: Unable to allocate memory for CSR data.\n");

        free(tu);
        free(ti);
        free(tr);
        free_data(&d);

        exit(EXIT_FAILURE);
    }
    for (long k = 0; k < n; k++)
        d.u_ptr[tu[k] + 1]++;
    for (int x = 0; x < d.num_users; x++)
        d.u_ptr[x + 1] += d.u_ptr[x];

    // Allocate memory for the CSR position tracking array
    int *fill = malloc((size_t)(d.num_users > 0 ? d.num_users : 1) * sizeof(int));

    // Check whether memory allocation was successful
    if (fill == NULL)
    {
        fprintf(stderr, "Error: Unable to allocate memory for CSR position tracking.\n");

        free(tu);
        free(ti);
        free(tr);
        free_data(&d);

        exit(EXIT_FAILURE);
    }

    memcpy(fill, d.u_ptr, (size_t)d.num_users * sizeof(int));
    for (long k = 0; k < n; k++)
    {
        int pos = fill[tu[k]]++;
        d.u_item[pos] = ti[k];
        d.u_rat[pos] = tr[k];
    }

    /* item norms */
    d.norm = malloc(d.num_items * sizeof(float));
    // Check whether memory allocation for item norms was successful
    if (d.norm == NULL && d.num_items > 0)
    {
        fprintf(stderr, "Error: Unable to allocate memory for item norms.\n");

        free(tu);
        free(ti);
        free(tr);
        free(fill);
        free_data(&d);

        exit(EXIT_FAILURE);
    }
    for (int a = 0; a < d.num_items; a++)
    {
        long s = 0;
        const uint8_t *row = d.mat + (size_t)a * d.num_users;
        for (int k = 0; k < d.num_users; k++)
            s += row[k] * row[k];
        d.norm[a] = sqrtf((float)s);
    }

    free(tu);
    free(ti);
    free(tr);
    free(fill);
    return d;
}

/* ------------------------------------------------------------------ */
/* KERNEL 1: cosine similarity between item a and item b.              */
/* The dot product is done in INTEGERS, so it is exact and does not    */
/* depend on the order of additions (important for identical results). */
/* ------------------------------------------------------------------ */
static inline float cosine(const Data *d, int a, int b)
{
    float den = d->norm[a] * d->norm[b];
    if (den == 0.0f)
        return 0.0f;
    const uint8_t *x = d->mat + (size_t)a * d->num_users;
    const uint8_t *y = d->mat + (size_t)b * d->num_users;
    int dot = 0;
    for (int k = 0; k < d->num_users; k++)
        dot += x[k] * y[k];
    return (float)dot / den;
}

/* ------------------------------------------------------------------ */
/* KERNEL 2: top-N recommendations for ONE user.                       */
/*   score(i) = sum_j sim(i,j)*rating(u,j) / (sum_j sim(i,j) + DAMP)   */
/*   j runs over the movies user u has rated, i over the unrated ones. */
/* `seen` is a scratch array (size num_items, all zeros on entry/exit).*/
/* Ties are broken by lower item id -> output is fully deterministic.  */
/* ------------------------------------------------------------------ */
static void recommend_one_user(const Data *d, const float *sim, int u,
                               char *seen, int *out_item, float *out_score)
{
    const int I = d->num_items;
    for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++)
        seen[d->u_item[k]] = 1;

    int cnt = 0;
    for (int i = 0; i < I; i++)
    {
        if (seen[i])
            continue;
        const float *row = sim + (size_t)i * I;
        float num = 0.0f, den = 0.0f;
        for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++)
        {
            float s = row[d->u_item[k]];
            num += s * d->u_rat[k];
            den += s;
        }
        if (den <= 0.0f)
            continue;
        float score = num / (den + DAMP);

        /* insertion into the sorted top-N list (descending score) */
        int p = cnt < TOP_N ? cnt : TOP_N;
        while (p > 0 && score > out_score[p - 1])
            p--;
        if (p >= TOP_N)
            continue;
        int last = cnt < TOP_N ? cnt : TOP_N - 1;
        for (int q = last; q > p; q--)
        {
            out_score[q] = out_score[q - 1];
            out_item[q] = out_item[q - 1];
        }
        out_score[p] = score;
        out_item[p] = i;
        if (cnt < TOP_N)
            cnt++;
    }
    for (int k = cnt; k < TOP_N; k++)
    {
        out_item[k] = -1;
        out_score[k] = 0.0f;
    }

    for (int k = d->u_ptr[u]; k < d->u_ptr[u + 1]; k++)
        seen[d->u_item[k]] = 0;
}

/* ------------------------------------------------------------------ */
/* Output helpers                                                      */
/* ------------------------------------------------------------------ */
static void write_recs(const char *path, const Data *d, const int *ri, const float *rs)
{
    FILE *f = fopen(path, "w");
    if (!f)
    {
        perror("cannot write output");
        exit(1);
    }
    for (int u = 0; u < d->num_users; u++)
    {
        fprintf(f, "%d", u + 1);
        for (int k = 0; k < TOP_N; k++)
        {
            if (ri[(size_t)u * TOP_N + k] < 0)
                break; /* no more recommendations */
            fprintf(f, " %d:%.6f", ri[(size_t)u * TOP_N + k] + 1, rs[(size_t)u * TOP_N + k]);
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

/* FNV-1a checksum over all recommended item ids and score bit patterns */
static uint64_t checksum(const Data *d, const int *ri, const float *rs)
{
    uint64_t h = 1469598103934665603ULL;
    size_t total = (size_t)d->num_users * TOP_N;
    for (size_t k = 0; k < total; k++)
    {
        uint32_t bits;
        memcpy(&bits, &rs[k], 4);
        h = (h ^ (uint32_t)ri[k]) * 1099511628211ULL;
        h = (h ^ bits) * 1099511628211ULL;
    }
    return h;
}

/* ================================================================== */
/* Interactive helpers: the program ASKS the user for its inputs       */
/* ================================================================== */

/* read one line from the keyboard, remove the newline */
static inline void read_line(char *buf, size_t n)
{
    if (!fgets(buf, (int)n, stdin))
    {
        printf("\nInput closed. Exiting.\n");
        exit(0);
    }
    size_t L = strlen(buf);
    while (L && (buf[L - 1] == '\n' || buf[L - 1] == '\r'))
        buf[--L] = 0;
}

/* ask for a whole number in [lo, hi]; pressing Enter gives the default */
static inline int ask_int(const char *prompt, int lo, int hi, int def)
{
    char b[128];
    for (;;)
    {
        printf("%s [%d-%d, Enter = %d]: ", prompt, lo, hi, def);
        fflush(stdout);
        read_line(b, sizeof b);
        if (b[0] == 0)
            return def;
        char *e;
        long v = strtol(b, &e, 10);
        if (*e == 0 && v >= lo && v <= hi)
            return (int)v;
        printf("  Invalid input. Please type a whole number from %d to %d.\n", lo, hi);
    }
}

static inline void ask_str(const char *prompt, char *out, size_t n, const char *def)
{
    printf("%s [Enter = %s]: ", prompt, def);
    fflush(stdout);
    read_line(out, n);
    if (out[0] == 0)
        snprintf(out, n, "%s", def);
}

static inline int file_exists(const char *p)
{
    FILE *f = fopen(p, "r");
    if (!f)
        return 0;
    fclose(f);
    return 1;
}

/* quick pass over the file: how many ratings, highest user id, highest movie id */
static inline void scan_limits(const char *path, int *maxu, int *maxi, long *count)
{
    FILE *f = fopen(path, "r");
    int u, i, r;
    *maxu = *maxi = 0;
    *count = 0;
    if (!f)
        return;
    while (fscanf(f, "%d%*[:\t ,]%d%*[:\t ,]%d%*[:\t ,]%*d", &u, &i, &r) == 3)
    {
        (*count)++;
        if (u > *maxu)
            *maxu = u;
        if (i > *maxi)
            *maxi = i;
    }
    fclose(f);
}

/* asks: file name, number of users, number of movies (and threads if cores > 0) */
static inline void interactive_setup(const char *mode, char *path, size_t pn,
                                     int *U, int *I, int *T, int cores)
{
    int mu, mi;
    long n;
    printf("==============================================================\n");
    printf("  Movie Recommendation System  -  %s version\n", mode);
    printf("  Item-based collaborative filtering (cosine similarity)\n");
    printf("==============================================================\n");
    for (;;)
    {
        ask_str("Enter ratings file name", path, pn, "ratings.dat");
        if (file_exists(path))
            break;
        printf("  File '%s' not found. Copy it into this folder or type its full path.\n", path);
    }
    printf("Scanning file ...\n");
    scan_limits(path, &mu, &mi, &n);
    if (n == 0)
    {
        printf("The file has no valid ratings (expected UserID::MovieID::Rating::Timestamp).\n");
        exit(1);
    }
    printf("Dataset: %ld ratings, %d users, movie IDs up to %d.\n\n", n, mu, mi);
    printf("USERS  : how many users (IDs 1,2,3...) to produce recommendations for. More users = more work.\n");
    *U = ask_int("Enter number of users ", 1, mu, mu);
    printf("MOVIES : how many movies (IDs 1,2,3...) to consider. More movies = much more work (grows with the square).\n");
    *I = ask_int("Enter number of movies", 1, mi, mi);
    if (T && cores > 0)
    {
        printf("THREADS: how many CPU threads share the work. The best choice is about the number of processors.\n");
        printf("This computer has %d logical processors.\n", cores);
        *T = ask_int("Enter number of threads", 1, 256, cores);
        if (*T > cores)
            printf("  Note: more threads than processors cannot run at the same time; expect no gain.\n");
    }
    printf("\n");
}

/* movie titles from movies.dat (MovieID::Title::Genres); NULL if file missing */
static inline char **load_titles(const char *path, int max_id)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return NULL;

    char **t = calloc((size_t)max_id + 1, sizeof(char *));

    // Check whether memory allocation was successful
    if (t == NULL)
    {
        fclose(f);
        return NULL;
    }

    char line[1024];

    while (fgets(line, sizeof line, f))
    {
        char *p = strstr(line, "::");
        if (!p)
            continue;

        *p = 0;
        int id = atoi(line);

        char *title = p + 2;
        char *q = strstr(title, "::");
        if (q)
            *q = 0;

        if (id >= 1 && id <= max_id)
        {
            t[id] = strdup(title);

            // Check whether memory allocation for the title succeeded
            if (t[id] == NULL)
            {
                // Free all titles allocated so far
                for (int i = 1; i <= max_id; i++)
                {
                    free(t[i]);
                }

                free(t);
                fclose(f);
                return NULL;
            }
        }
    }

    fclose(f);
    return t;
}
static inline void free_data(Data *d)
{
    free(d->mat);
    free(d->u_ptr);
    free(d->u_item);
    free(d->u_rat);
    free(d->norm);
    memset(d, 0, sizeof *d);
}

/* ================================================================== */
/* Friendly output: labelled results, movie names, help text           */
/* ================================================================== */

/* movies.dat in the same folder as the ratings file (titles are optional) */
static inline char **load_titles_near(const char *ratings_path, int max_id)
{
    char mp[600];
    snprintf(mp, sizeof mp, "%s", ratings_path);
    char *sl = strrchr(mp, '/'), *bs = strrchr(mp, '\\');
    if (bs != NULL && (sl == NULL || bs > sl))
    {
        sl = bs;
    }
    if (sl)
        snprintf(sl + 1, sizeof mp - (size_t)(sl + 1 - mp), "movies.dat");
    else
        snprintf(mp, sizeof mp, "movies.dat");
    return load_titles(mp, max_id);
}

static inline const char *title_of(char **titles, int id, char *buf, size_t n)
{
    if (titles && titles[id])
        return titles[id];
    snprintf(buf, n, "Movie ID %d", id);
    return buf;
}

/* a user's 5 favourite movies and the top-N recommendations */
static inline void show_recommendations(const Data *d, char **titles, const int *ri, const float *rs, int u)
{
    char buf[64];
    int k0 = d->u_ptr[u], n = d->u_ptr[u + 1] - k0;
    printf("\nUser %d has rated %d movies. Highest-rated by this user:\n", u + 1, n);
    char *used = calloc(n ? n : 1, 1);

    // Check whether memory allocation was successful
    if (used == NULL)
    {
        fprintf(stderr, "Error: Memory allocation failed for user recommendations.\n");
        return;
    }
    for (int r = 0; r < 5 && r < n; r++)
    {
        int best = -1;
        for (int k = 0; k < n; k++)
        {
            if (used[k])
                continue;
            if (best < 0 || d->u_rat[k0 + k] > d->u_rat[k0 + best] ||
                (d->u_rat[k0 + k] == d->u_rat[k0 + best] && d->u_item[k0 + k] < d->u_item[k0 + best]))
                best = k;
        }
        used[best] = 1;
        printf("   %d stars  %s\n", d->u_rat[k0 + best], title_of(titles, d->u_item[k0 + best] + 1, buf, sizeof buf));
    }
    free(used);
    printf("\nTop %d recommended movies for user %d (predicted rating):\n", TOP_N, u + 1);
    int shown = 0;
    for (int k = 0; k < TOP_N; k++)
    {
        int it = ri[(size_t)u * TOP_N + k];
        if (it < 0)
            break;
        printf("  %2d. %-55s %.3f\n", k + 1, title_of(titles, it + 1, buf, sizeof buf), rs[(size_t)u * TOP_N + k]);
        shown++;
    }
    if (!shown)
        printf("  (nothing to recommend for this user)\n");
    if (!titles)
        printf("(Put movies.dat next to ratings.dat to see movie names instead of IDs.)\n");
}

/* labelled result block, same layout for the sequential and the OpenMP program */
static inline void print_report(const char *mode, const char *path, const Data *d, int threads,
                                double t_load, double t_sim, double t_rec, uint64_t chk)
{
    printf("\n=============== RESULT: %s ===============\n", mode);
    printf("INPUT\n");
    printf("  Ratings file ..................... %s\n", path);
    printf("  Number of users used ............. %d\n", d->num_users);
    printf("  Number of movies used ............ %d\n", d->num_items);
    printf("  Ratings loaded ................... %ld\n", d->num_ratings);
    printf("  Threads used ..................... %d%s\n", threads, threads == 1 ? "  (sequential)" : "");
    printf("TIME\n");
    printf("  Loading the file ................. %10.3f s   (not counted in the comparison)\n", t_load);
    printf("  Phase 1 - similarity of movies ... %10.3f s   (compare every pair of movies)\n", t_sim);
    printf("  Phase 2 - recommendations ........ %10.3f s   (top %d movies for every user)\n", t_rec, TOP_N);
    printf("  TOTAL computing time ............. %10.3f s   (Phase 1 + Phase 2)\n", t_sim + t_rec);
    printf("CHECK\n");
    printf("  Checksum of all recommendations .. %016llx\n", (unsigned long long)chk);
    printf("  (the sequential and OpenMP programs must print the SAME checksum for the same users/movies)\n");
    printf("================================================================\n");
}

static inline void print_usage(const char *prog, int needs_threads)
{
    printf("Movie Recommendation System (item-based collaborative filtering)\n\n");
    printf("Easiest way: run it with no arguments and answer the questions:\n    %s\n\n", prog);
    printf("Or give the answers on the command line:\n    %s ratings.dat USERS MOVIES%s [output_file]\n\n", prog,
           needs_threads ? " THREADS" : "");
    printf("  ratings.dat  MovieLens file  (UserID::MovieID::Rating::Timestamp)\n");
    printf("  USERS        how many users to use (1,2,3,...)\n");
    printf("  MOVIES       how many movies to use (1,2,3,...)\n");
    if (needs_threads)
        printf("  THREADS      how many CPU threads to use\n");
    printf("  output_file  optional: text file for the recommendations\n");
}

#endif
