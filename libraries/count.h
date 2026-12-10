#ifndef COUNT_H
#define COUNT_H

#include "common.h"
#include "csr.h"

/* ---------- DEFINITIONS ---------- */

counter_t count_triangles_seq(const csr_t* csr, kernel_type_t kernel);
counter_t merge_count(const csr_t* csr);
uint_t count_common_values_between_lists(const vid_t* a, const vid_t* b, const uint_t a_len, const uint_t b_len);
counter_t binary_count(const csr_t* csr);
int key_search(const vid_t key, const vid_t* b, const uint_t b_len);

/* ---------- IMPLEMENTATIONS ---------- */

counter_t count_triangles_seq(const csr_t* csr, kernel_type_t kernel) {
    if (kernel == MERGE) {
        return merge_count(csr);
    } else if (kernel == BINARY) {
        return binary_count(csr);
    } else {
        return 0;
    }
}

counter_t merge_count(const csr_t* csr) {
    // iterate through rowindex list and extract row entries
    counter_t count = 0;

    vid_t u = 0; // index of rowindex list (swipes rows) and element of (u,v) edge
    uint_t column_i = 0; // index of column list (swipes elements)
    while (column_i < csr->entries) {
        // check for new row
        while (column_i >= csr->rowindex[u+1]) {
            u++;
        }

        vid_t v = csr->column[column_i]; // element of (u,v) edge

        const vid_t* u_row_entries = &(csr->column[csr->rowindex[u]]); // row u
        const vid_t* v_row_entries = &(csr->column[csr->rowindex[v]]); // row v

        uint_t u_len = csr->rowindex[u+1] - csr->rowindex[u]; // len of row u
        uint_t v_len = csr->rowindex[v+1] - csr->rowindex[v]; // len of row v

        count += count_common_values_between_lists(u_row_entries, v_row_entries, u_len, v_len);

        column_i++;
    }

    return count;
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

counter_t binary_count(const csr_t* csr) {
    // iterate through rowindex list and extract row entries
    counter_t count = 0;

    vid_t u = 0; // index of rowindex list (swipes rows) and element of (u,v) edge
    uint_t column_i = 0; // index of column list (swipes elements)
    while (column_i < csr->entries) {
        // check for new row
        while (column_i >= csr->rowindex[u+1]) {
            u++;
        }

        vid_t v = csr->column[column_i]; // element of (u,v) edge

        const vid_t* u_row_entries = &(csr->column[csr->rowindex[u]]); // row u
        const vid_t* v_row_entries = &(csr->column[csr->rowindex[v]]); // row v

        uint_t u_len = csr->rowindex[u+1] - csr->rowindex[u]; // len of row u
        uint_t v_len = csr->rowindex[v+1] - csr->rowindex[v]; // len of row v

        // check for shortest list
        if (u_len < v_len) {
            for (uint_t i = 0; i < u_len; i++) {
                count += key_search(u_row_entries[i], v_row_entries, v_len);
            }
        } else {
            for (uint_t i = 0; i < v_len; i++) {
                count += key_search(v_row_entries[i], u_row_entries, u_len);
            }
        }

        column_i++;
    }

    return count;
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