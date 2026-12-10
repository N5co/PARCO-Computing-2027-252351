// This file was originally coded by Claude Sonnet 5.5, then revisioned.

#ifndef RESULTS_H
#define RESULTS_H

#include <string.h>
#include <time.h>
#include "common.h"
#include "csr.h"

/* ---------- BUILD INFO (set by the Makefile with -D) ---------- */

#ifndef GIT_COMMIT
#define GIT_COMMIT "unknown"
#endif
#ifndef GIT_DIRTY
#define GIT_DIRTY 1          /* unknown state counts as dirty */
#endif
#ifndef BUILD_FLAGS
#define BUILD_FLAGS "unknown"
#endif

/* ---------- DATATYPES ---------- */

/* Preprocessing times of one process (seconds). Use 0 for stages not timed. */
typedef struct {
    double t_read;      /* read + sort + dedupe     */
    double t_compact;   /* id compaction            */
    double t_rank;      /* degrees + rank           */
    double t_relabel;   /* relabel + second sort    */
    double t_csr;       /* compute_csr              */
} prep_times_t;

/* Structure of the final CSR. */
typedef struct {
    uint_t max_rowlen;
    uint_t empty_rows;
} csr_stats_t;

/* Configuration shared by all rows of one process invocation. */
typedef struct {
    char        run_id[32];   /* filled by run_info_init */
    char        timestamp[32];
    const char* dataset;      /* base name, no path      */
    uint_t      n;            /* vertices with degree > 0 */
    uint_t      m;            /* unique undirected edges  */
    const char* order;        /* orig | asc | desc | rand */
    long long   seed;         /* seed of the random order; -1 = not applicable */
    const char* kernel;       /* merge | ...              */
    int         threads;      /* 1 for sequential         */
    const char* schedule;     /* none | static | dynamic | guided */
    int         chunk;        /* 0 = not applicable       */
    const char* proc_bind;    /* none | close | spread ... */
    int         warmup;
} run_info_t;

/* Per-dataset properties (datasets.csv). */
typedef struct {
    uint_t   n;
    uint_t   m;
    double   avg_deg;
    uint_t   max_deg;
    double   wedges;            /* sum d(d-1)/2, as double to avoid overflow */
    double   wedges_per_edge;
    double   skew;              /* max_deg / avg_deg */
    counter_t triangles;
    double   clustering_coeff;  /* 3 * triangles / wedges */
} dataset_stats_t;

/* ---------- SMALL HELPERS ---------- */

/* Base name of a path: "data/ca-HepTh.txt" -> "ca-HepTh.txt". */
static inline const char* results_basename(const char* path) {
    const char* s = strrchr(path, '/');
    return s ? s + 1 : path;
}

/* Writes a field to f, replacing characters that would break a CSV line. */
static inline void results_put_field(FILE* f, const char* s) {
    if (s == NULL) s = "";
    for (; *s; s++) {
        char c = *s;
        if (c == ',' || c == '\n' || c == '\r' || c == '"') c = '_';
        fputc(c, f);
    }
}

static inline void run_info_init(run_info_t* r) {
    memset(r, 0, sizeof *r);
    time_t now = time(NULL);
    struct tm tmv;
    localtime_r(&now, &tmv);
    strftime(r->timestamp, sizeof r->timestamp, "%Y-%m-%dT%H:%M:%S", &tmv);
    snprintf(r->run_id, sizeof r->run_id, "r%lld", (long long)now);
    r->dataset   = "unknown";
    r->order     = "unknown";
    r->seed      = -1;
    r->kernel    = "merge";
    r->threads   = 1;
    r->schedule  = "none";
    r->chunk     = 0;
    r->proc_bind = "none";
}

/* ---------- STATISTICS ---------- */

static inline int results_cmp_double(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}

/* Nearest-rank percentile, pct in 1..100. Works on a copy; samples is not
 * modified. Returns 0 if n == 0. With n = 5, p90 is the maximum. */
static inline double percentile_of(const double* samples, uint_t n, int pct) {
    if (n == 0) return 0.0;
    double* tmp = (double*) xmalloc((size_t)n * sizeof(double));
    memcpy(tmp, samples, (size_t)n * sizeof(double));
    qsort(tmp, n, sizeof(double), results_cmp_double);
    if (pct < 1) pct = 1;
    if (pct > 100) pct = 100;
    size_t idx = ((size_t)pct * n + 99) / 100;      /* ceil(pct*n/100) */
    if (idx < 1) idx = 1;
    double v = tmp[idx - 1];
    free(tmp);
    return v;
}

static inline double median_of(const double* samples, uint_t n) {
    if (n == 0) return 0.0;
    double* tmp = (double*) xmalloc((size_t)n * sizeof(double));
    memcpy(tmp, samples, (size_t)n * sizeof(double));
    qsort(tmp, n, sizeof(double), results_cmp_double);
    double v = (n % 2) ? tmp[n / 2] : 0.5 * (tmp[n / 2 - 1] + tmp[n / 2]);
    free(tmp);
    return v;
}

/* ---------- STRUCTURE STATISTICS ---------- */

static inline csr_stats_t compute_csr_stats(const csr_t* csr) {
    csr_stats_t s = {0, 0};
    for (uint_t u = 0; u < csr->n; u++) {
        uint_t len = csr->rowindex[u + 1] - csr->rowindex[u];
        if (len > s.max_rowlen) s.max_rowlen = len;
        if (len == 0) s.empty_rows++;
    }
    return s;
}

/* deg[i] = undirected degree of vertex i, n vertices (compacted, so all > 0). */
static inline dataset_stats_t compute_dataset_stats(const uint_t* deg, uint_t n,
                                                    uint_t m, counter_t triangles) {
    dataset_stats_t s;
    memset(&s, 0, sizeof s);
    s.n = n; s.m = m; s.triangles = triangles;
    double wedges = 0.0;
    uint_t maxd = 0;
    for (uint_t i = 0; i < n; i++) {
        double d = (double)deg[i];
        wedges += d * (d - 1.0) / 2.0;
        if (deg[i] > maxd) maxd = deg[i];
    }
    s.max_deg = maxd;
    s.avg_deg = n ? 2.0 * (double)m / (double)n : 0.0;
    s.wedges = wedges;
    s.wedges_per_edge = m ? wedges / (double)m : 0.0;
    s.skew = s.avg_deg > 0.0 ? (double)maxd / s.avg_deg : 0.0;
    s.clustering_coeff = wedges > 0.0 ? 3.0 * (double)triangles / wedges : 0.0;
    return s;
}

/* ---------- CSV: runs.csv ---------- */

#define RUNS_HEADER \
    "git_commit,dirty,timestamp,run_id,dataset,n,m,order,seed,kernel,threads," \
    "schedule,chunk,proc_bind,rep,warmup,time_count_s,triangles," \
    "t_read_s,t_compact_s,t_rank_s,t_relabel_s,t_csr_s,max_rowlen,empty_rows\n"

/* Opens path for appending. Writes the header only if the file is new/empty.
 * Returns NULL on failure (message printed). */
static inline FILE* runs_csv_open(const char* path) {
    FILE* f = fopen(path, "a");
    if (!f) { perror(path); return NULL; }
    fseek(f, 0, SEEK_END);
    if (ftell(f) == 0) { fputs(RUNS_HEADER, f); fflush(f); }
    return f;
}

/* One row per timed repetition. Flushes so finished samples survive a crash. */
static inline void runs_csv_write(FILE* f, const run_info_t* r,
                                  const prep_times_t* p, const csr_stats_t* cs,
                                  int rep, double time_count_s, counter_t triangles) {
    fputs(GIT_COMMIT, f);                       fputc(',', f);
    fprintf(f, "%d,", GIT_DIRTY);
    results_put_field(f, r->timestamp);         fputc(',', f);
    results_put_field(f, r->run_id);            fputc(',', f);
    results_put_field(f, r->dataset);           fputc(',', f);
    fprintf(f, "%u,%u,", (unsigned)r->n, (unsigned)r->m);
    results_put_field(f, r->order);             fputc(',', f);
    if (r->seed >= 0) fprintf(f, "%lld", r->seed);   /* empty when not applicable */
    fputc(',', f);
    results_put_field(f, r->kernel);            fputc(',', f);
    fprintf(f, "%d,", r->threads);
    results_put_field(f, r->schedule);          fputc(',', f);
    fprintf(f, "%d,", r->chunk);
    results_put_field(f, r->proc_bind);         fputc(',', f);
    fprintf(f, "%d,%d,%.9f,%llu,", rep, r->warmup, time_count_s,
            (unsigned long long)triangles);
    fprintf(f, "%.9f,%.9f,%.9f,%.9f,%.9f,", p->t_read, p->t_compact,
            p->t_rank, p->t_relabel, p->t_csr);
    fprintf(f, "%u,%u\n", (unsigned)cs->max_rowlen, (unsigned)cs->empty_rows);
    fflush(f);
}

/* ---------- CSV: datasets.csv ---------- */

#define DATASETS_HEADER \
    "dataset,n,m,avg_deg,max_deg,skew,wedges,wedges_per_edge,triangles,clustering_coeff\n"

/* Appends one row per dataset. Skips writing if the dataset is already listed. */
static inline int datasets_csv_write(const char* path, const char* dataset,
                                     const dataset_stats_t* s) {
    FILE* f = fopen(path, "a+");
    if (!f) { perror(path); return -1; }

    fseek(f, 0, SEEK_END);
    if (ftell(f) == 0) fputs(DATASETS_HEADER, f);

    /* avoid duplicate rows for the same dataset */
    rewind(f);
    char line[512];
    size_t dlen = strlen(dataset);
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, dataset, dlen) == 0 && line[dlen] == ',') {
            fclose(f);
            return 0;
        }
    }

    fseek(f, 0, SEEK_END);
    results_put_field(f, dataset);
    fprintf(f, ",%u,%u,%.6f,%u,%.6f,%.0f,%.6f,%llu,%.9f\n",
            (unsigned)s->n, (unsigned)s->m, s->avg_deg, (unsigned)s->max_deg,
            s->skew, s->wedges, s->wedges_per_edge,
            (unsigned long long)s->triangles, s->clustering_coeff);
    fclose(f);
    return 0;
}

#endif