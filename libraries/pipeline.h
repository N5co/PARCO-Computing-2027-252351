#ifndef PIPELINE_H
#define PIPELINE_H

#include "common.h"
#include "csr.h"
#include "ordering.h"
#include "timing.h"

/* ---------- DEFINITIONS ---------- */

void from_file_to_csr(const char* path, ordering_t* ordering, csr_t* csr, preprocessing_time_t* p_time);

/* ---------- IMPLEMENTATIONS ---------- */

void from_file_to_csr(const char* path, ordering_t* ordering, csr_t* csr, preprocessing_time_t* p_time) {
    // wrapper to call all functions in the correct order and hide unused lists
    // csr must be xmalloc() before calling function
    edgelist_t* edgelist = (edgelist_t*) xmalloc(sizeof(edgelist_t));
    uint_t max_vertex = 0;
    uintlist_t* degreelist = (uintlist_t*) xmalloc(sizeof(uintlist_t));
    uintlist_t* ranklist = (uintlist_t*) xmalloc(sizeof(uintlist_t));
    edgelist_t* outlist = (edgelist_t*) xmalloc(sizeof(edgelist_t));

    // timing variables
    double t0 = 0;
    double t1 = 0; 

    // check file reading status
    t0 = now_time();
    int out = read_edgelist_from_file(path, edgelist);
    t1 = now_time();
    p_time->file_reading_time = t1 - t0;

    if (out == -1) {
        fprintf(stderr, "opening file \"%s\"\n", path);
        exit(EXIT_FAILURE);
    } else if (out == -2) {
        fprintf(stderr, "vertex ids exceed 32 bits\n");
        exit(EXIT_FAILURE);
    }

    // process lists
    t0 = now_time();
    sort_edgelist(edgelist);
    remove_duplicates_edgelist(edgelist);
    uint_t n = compact_ids(edgelist);
    if (n == 0) return;
    max_vertex = n - 1;
    t1 = now_time();
    p_time->sanitizing_input_time = t1 - t0;

    // different pipeline for different ordering
    if (ordering->order == ORIG) {
        p_time->ordering_time = 0;

        // free intermediate lists
        free_uintlist(&degreelist);
        free_uintlist(&ranklist);
        free_edgelist(&outlist);

        // compute csr
        t0 = now_time();
        compute_csr(edgelist, max_vertex, csr);
        t1 = now_time();
        p_time->csr_creation_time = t1 - t0;

        free_edgelist(&edgelist);
    }
    else {
        // order matrix
        t0 = now_time();
        compute_degreelist(edgelist, max_vertex, degreelist);
        compute_ranklist(degreelist, ordering, ranklist);
        compute_relabeled_edgelist(edgelist, ranklist, outlist);
        sort_edgelist(outlist);
        t1 = now_time();
        p_time->ordering_time = t1 - t0;

        // free intermediate lists
        free_edgelist(&edgelist);
        free_uintlist(&degreelist);
        free_uintlist(&ranklist);

        // compute csr
        t0 = now_time();
        compute_csr(outlist, max_vertex, csr);
        t1 = now_time();
        p_time->csr_creation_time = t1 - t0;

        free_edgelist(&outlist);
    }
    return;
}

#endif