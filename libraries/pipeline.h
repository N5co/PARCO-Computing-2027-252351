#ifndef PIPELINE_H
#define PIPELINE_H

#include "common.h"
#include "csr.h"
#include "ordering.h"

/* ---------- DEFINITIONS ---------- */

void from_file_to_csr(const char* path, ordering_t* ordering, csr_t* csr);

/* ---------- IMPLEMENTATIONS ---------- */

void from_file_to_csr(const char* path, ordering_t* ordering, csr_t* csr) {
    // wrapper to call all functions in the correct order and hide unused lists
    // csr must be xmalloc() before calling function
    edgelist_t* edgelist = (edgelist_t*) xmalloc(sizeof(edgelist_t));
    uint_t max_vertex = 0;
    uintlist_t* degreelist = (uintlist_t*) xmalloc(sizeof(uintlist_t));
    uintlist_t* ranklist = (uintlist_t*) xmalloc(sizeof(uintlist_t));
    edgelist_t* outlist = (edgelist_t*) xmalloc(sizeof(edgelist_t));

    // check file reading status
    int out = read_edgelist_from_file(path, edgelist, &max_vertex);
    if (out == -1) {
        fprintf(stderr, "opening file \"%s\"\n", path);
        exit(EXIT_FAILURE);
    } else if (out == -2) {
        fprintf(stderr, "vertex ids exceed 32 bits\n");
        exit(EXIT_FAILURE);
    }

    // process lists
    sort_edgelist(edgelist);
    remove_duplicates_edgelist(edgelist);

    compute_degreelist(edgelist, max_vertex, degreelist);
    compute_ranklist(degreelist, ordering, ranklist);
    compute_relabeled_edgelist(edgelist, ranklist, outlist);

    // free intermediate lists
    free_edgelist(&edgelist);
    free_uintlist(&degreelist);
    free_uintlist(&ranklist);

    // compute csr
    sort_edgelist(outlist);
    compute_csr(outlist, max_vertex, csr);

    free_edgelist(&outlist);
    return;
}

#endif