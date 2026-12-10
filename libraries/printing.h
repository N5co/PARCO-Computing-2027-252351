#ifndef PRINTING_H
#define PRINTING_H

#include "common.h"
#include "argument_parsing.h"
#include "timing.h"

/* ---------- DECLARATIONS ---------- */

void print_args_struct(const args_t* args);
void print_csr_struct(const csr_t* csr);
void print_preprocessing_time_struct(const prep_times_t* time);

/* ---------- IMPLEMENTATIONS ---------- */

void print_args_struct(const args_t* args) {
    printf("args_t struct:\n");
    printf("  input: %s\n", args->input);
    printf("  runs: %u\n", args->runs);
    printf("  warmup: %u\n", args->warmup);
    printf("  order: %s\n", ordering_type_to_string(&(args->order->order)));
    printf("  seed: %u\n", args->order->seed);
    printf("  kernel: %s\n", kernel_type_to_string(&(args->kernel)));
    printf("  nproc: %u\n", args->nproc);
    printf("  schedule: %s\n", schedule_type_to_string(&(args->schedule)));
    return;
}

void print_csr_struct(const csr_t* csr) {
    printf("CSR:\n");
    printf("  rowindex: [ ");

    for (uint_t i = 0; i < csr->n+1; i++) {
        printf("%u ", csr->rowindex[i]);
    }

    printf("]\n  column: [ ");

    for (uint_t i = 0; i < csr->entries; i++) {
        printf("%u ", csr->column[i]);
    }

    printf("]\n");
    printf("  n: %u\n", csr->n);
    printf("  entries: %u\n", csr->entries);
    return;
}

void print_preprocessing_time_struct(const prep_times_t* time) {
    printf("File reading time: %.9f\n", time->t_read);
    printf("Ids compaction time: %.9f\n", time->t_compact);
    printf("Ranking time: %.9f\n", time->t_rank);
    printf("Ids relabeling time: %.9f\n", time->t_relabel);
    printf("CSR building time: %.9f\n", time->t_csr);
}

#endif