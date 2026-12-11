#ifndef COUNT_H
#define COUNT_H

#include "common.h"
#include "csr.h"

/* ---------- DEFINITIONS ---------- */

counter_t count_triangles_seq(const csr_t* csr, kernel_type_t kernel);
counter_t merge_count_seq(const csr_t* csr);
uint_t count_common_values_between_lists(const vid_t* a, const vid_t* b, const uint_t a_len, const uint_t b_len);
counter_t binary_count_seq(const csr_t* csr);
int key_search(const vid_t key, const vid_t* b, const uint_t b_len);

/* ---------- IMPLEMENTATIONS ---------- */

counter_t count_triangles_seq(const csr_t* csr, kernel_type_t kernel) {
    if (kernel == MERGE) {
        return merge_count_seq(csr);
    } else if (kernel == BINARY) {
        return binary_count_seq(csr);
    } else {
        return 0;
    }
}

counter_t merge_count_seq(const csr_t* csr) {
    // iterate through rowindex list and extract row entries
    counter_t total = 0;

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

uint_t count_common_values_between_lists(const vid_t* a, const vid_t* b, const uint_t a_len, const uint_t b_len) {
    // run two lists and find common values in them
    uint_t ia = 0;
    uint_t ib = 0;
    uint_t count = 0;

    while (ia < a_len && ib < b_len) {
        if (a[ia] == b[ib]) {
            count++;
            ia++;
            ib++;
        } else if (a[ia] < b[ib]) {
            ia++;
        } else {
            ib++;
        }
    }

    return count;
}

counter_t binary_count_seq(const csr_t* csr) {
    counter_t total = 0;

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

int key_search(const vid_t key, const vid_t* b, const uint_t b_len) {
    // find occurrencies of key in B SORTED!
    if (b_len == 0) {
        return 0;
    }

    uint_t lower = 0;
    uint_t upper = b_len;
    
    while (lower < upper) {
        uint_t middle = lower + (upper - lower) / 2;

        if (b[middle] == key) {
            return 1;
        } else if (b[middle] < key) {
            lower = middle + 1;
        } else {
            upper = middle;
        }
    }

    return 0;
}

#endif