#ifndef COUNT_OMP_H
#define COUNT_OMP_H

#include <omp.h>
#include "count.h"

/* ---------- DEFINITIONS ---------- */

counter_t count_triangles_omp(csr_t* csr, kernel_type_t kernel, uint_t nproc, schedule_type_t schedule, uint_t chunk);
int set_omp_schedule(schedule_type_t schedule, uint_t chunk);
counter_t merge_count_omp(const csr_t* csr);
counter_t binary_count_omp(const csr_t* csr);

/* ---------- IMPLEMENTATIONS ---------- */
counter_t count_triangles_omp(csr_t* csr, kernel_type_t kernel, uint_t nproc, schedule_type_t schedule, uint_t chunk) {
    // set omp environment
    #pragma omp parallel num_threads(nproc)
    set_omp_schedule(schedule, chunk);
    
    if (kernel == MERGE) {
        return merge_count_omp(csr);
    } else if (kernel == BINARY) {
        return binary_count_omp(csr);
    } else {
        return 0;
    }
}


int set_omp_schedule(schedule_type_t schedule, uint_t chunk) {
    // set OMP schedule based on aruments
    omp_sched_t k;

    if (schedule == STATIC) {
        k = omp_sched_static;
    } else if (schedule == DYNAMIC) {
        k = omp_sched_dynamic;
    } else if (schedule == GUIDED) {
        k = omp_sched_guided;
    } else {
        return -1;
    }

    omp_set_schedule(k, chunk);
    return 0;
}

counter_t merge_count_omp(const csr_t* csr) {
    counter_t total = 0;

    #pragma omp parallel for schedule(runtime) reduction(+:total)
    for (uint_t u = 0; u < csr->n; u++) {
        // cycle each row

        const vid_t* u_row = csr->column + csr->rowindex[u]; // row of u
        uint_t u_len = csr->rowindex[u + 1] - csr->rowindex[u]; // lenght of row u

        for (uint_t k = 0; k < u_len; k++) {
            // cycle each neighbour of u
            vid_t v = u_row[k]; //
            const vid_t* v_row = csr->column + csr->rowindex[v]; // row of v
            uint_t v_len = csr->rowindex[v + 1] - csr->rowindex[v]; // length of row v

            total += count_common_values_between_lists(u_row, v_row, u_len, v_len);
        }
    }

    return total;
}

counter_t binary_count_omp(const csr_t* csr) {
    counter_t total = 0;

    #pragma omp parallel for schedule(runtime) reduction(+:total)
    for (uint_t u = 0; u < csr->n; u++) {
        // cycle each row

        const vid_t* u_row = csr->column + csr->rowindex[u]; // row of u
        uint_t u_len = csr->rowindex[u + 1] - csr->rowindex[u]; // lenght of row u

        for (uint_t k = 0; k < u_len; k++) {
            // cycle each neighbour of u
            vid_t v = u_row[k]; //
            const vid_t* v_row = csr->column + csr->rowindex[v]; // row of v
            uint_t v_len = csr->rowindex[v + 1] - csr->rowindex[v]; // length of row v

            // check for shortest list
            if (u_len < v_len) {
                for (uint_t i = 0; i < u_len; i++) {
                    total += key_search(u_row[i], v_row, v_len);
                }
            } else {
                for (uint_t i = 0; i < v_len; i++) {
                    total += key_search(v_row[i], u_row, u_len);
                }
            }
        }
    }

    return total;
}

#endif