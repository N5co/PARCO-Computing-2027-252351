#ifndef TIMING_H
#define TIMING_H

#include <time.h>



/* ---------- DECLARATIONS ---------- */

inline double now_time();

/* ---------- IMPLEMENTATIONS ---------- */

inline double now_time() {
    #ifdef _OPENMP
        return omp_get_wtime();
    #else
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC,&ts);
        return ts.tv_sec + ts.tv_nsec*1e-9;
    #endif
}

#endif