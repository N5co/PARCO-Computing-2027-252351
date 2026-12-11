#ifndef TIMING_H
#define TIMING_H

#include <time.h>
#include <omp.h>

/* ---------- DECLARATIONS ---------- */

inline double now_time();

/* ---------- IMPLEMENTATIONS ---------- */

inline double now_time() {
    return omp_get_wtime();
}

#endif