#ifndef CSR_H
#define CSR_H

#include "common.h"
#include "graph_io.h"

/* ---------- DATATYPES ---------- */

typedef struct {
    vid_t* column;
    vid_t* rowindex; // rowindex has number of vertex + 1 entries (n + 1)
    uint_t n;
    uint_t entries;
} csr_t;

/* ---------- DEFINITIONS ---------- */

void compute_csr(const edgelist_t* edgelist, const uint_t max_vertex, csr_t* csr);
int validate_asc_csr(const csr_t* csr);
void compute_degreelist_from_csr(const csr_t* csr, vid_t* degreelist);
void free_csr(csr_t** csr);

/* ---------- IMPLEMENTATIONS ---------- */

void compute_csr(const edgelist_t* edgelist, const uint_t max_vertex, csr_t* csr) {
    // allocate lists from an ORDERED edgelist
    csr->entries = edgelist->len;
    csr->n = max_vertex + 1;
    csr->column = (vid_t*) xmalloc(csr->entries * sizeof(vid_t));
    csr->rowindex = (vid_t*) xcalloc(csr->n + 1, sizeof(vid_t));

    vid_t* outdeg = (vid_t*) xcalloc(max_vertex + 1, sizeof(vid_t));

    // compute number of elements per row
    for (uint_t i = 0; i < edgelist->len; i++) {
        (outdeg[edgelist->list[i].u])++;
    }

    // compute row indexes
    for (uint_t i = 0; i < csr->n; i++) {
        csr->rowindex[i+1] = csr->rowindex[i] + outdeg[i];
    }

    // compute column values
    for (uint_t i = 0; i < csr->entries; i++) {
        csr->column[i] = edgelist->list[i].v;
    }

    free(outdeg);
}

int validate_asc_csr(const csr_t* csr) {
    // check all csr invariants

    // check for NULL csr or rowindex
    if (csr == NULL || csr->rowindex == NULL) {
        fprintf(stderr, "csr_validate: null csr/rowindex\n");
        return 1;
    }
    // check for null columns
    if (csr->entries > 0 && csr->column == NULL) {
        fprintf(stderr, "csr_validate: null column with %u entries\n", csr->entries);
        return 2;
    }
    // check for wrong first rowindex entry
    if (csr->rowindex[0] != 0) {
        fprintf(stderr, "csr_validate: rowindex[0] = %u, expected 0\n", csr->rowindex[0]);
        return 3;
    }
    // check if number of entries and last rowindex value matches
    if (csr->rowindex[csr->n] != csr->entries) {
        fprintf(stderr, "csr_validate: rowindex[n] = %u, entries = %u\n",
                csr->rowindex[csr->n], csr->entries);
        return 4;
    }

    for (uint_t u = 0; u < csr->n; u++) {
        uint_t start = csr->rowindex[u];
        uint_t end   = csr->rowindex[u + 1];

        // check for increasing offset
        if (start > end) {
            fprintf(stderr, "csr_validate: rowindex decreases at row %u (%u -> %u)\n",
                    u, start, end);
            return 5;
        }
        // check for out-of-bound index
        if (end > csr->entries) {
            fprintf(stderr, "csr_validate: row %u ends at %u > entries %u\n",
                    u, end, csr->entries);
            return 6;
        }

        for (uint_t k = start; k < end; k++) {
            vid_t w = csr->column[k];
            // check edge orientation
            if (w <= u) {
                fprintf(stderr, "csr_validate: row %u has neighbour %u <= row id\n", u, w);
                return 7;
            }
            // check if vertex id is smaller than maximum vertex
            if (w >= csr->n) {
                fprintf(stderr, "csr_validate: row %u has neighbour %u >= n (%u)\n",
                        u, w, csr->n);
                return 8;
            }
            // check for duplicates or non-increasing rows
            if (k > start && csr->column[k - 1] >= w) {
                fprintf(stderr, "csr_validate: row %u not strictly increasing at position %u\n",
                        u, k - start);
                return 9;
            }
        }
    }
    return 0;
}

void compute_degreelist_from_csr(const csr_t* csr, vid_t* degreelist) {
    for (uint_t i = 0; i < csr->n; i++) {
        degreelist[i] = csr->rowindex[i+1] - csr->rowindex[i];
    }
    return;
}

void free_csr(csr_t** csr) {
    if (csr == NULL || *csr == NULL) return;
    if ((*csr)->column != NULL) {
        free((*csr)->column);
        (*csr)->column = NULL;
    }
    if ((*csr)->rowindex != NULL) {
        free((*csr)->rowindex);
        (*csr)->rowindex = NULL;
    }
    free(*csr);
    *csr = NULL;
    return;
}

#endif