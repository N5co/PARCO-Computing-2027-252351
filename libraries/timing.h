#ifndef TIMING_H
#define TIMING_H

#include <time.h>

/* ---------- DATATYPES ---------- */

typedef struct {
    double file_reading_time;
    double sanitizing_input_time;
    double ordering_time;
    double csr_creation_time;
} preprocessing_time_t;

/* ---------- DECLARATIONS ---------- */

double now_time();

/* ---------- IMPLEMENTATIONS ---------- */

double now_time() {
    #ifdef _OPENMP
        return omp_get_wtime();
    #else
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC,&ts);
        return ts.tv_sec + ts.tv_nsec*1e-9;
    #endif
}

#endif