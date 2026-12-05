#ifndef TESTING_H
#define TESTING_H

#include "common.h"
#include "argument_parsing.h"
#include "timing.h"

/* ---------- DECLARATIONS ---------- */

void print_args_struct(const args_t* args);
void print_csr_struct(const csr_t* csr);
void print_preprocessing_time_struct(const preprocessing_time_t* time);

/* ---------- IMPLEMENTATIONS ---------- */

void print_args_struct(const args_t* args) {
    printf("args_t struct:\n");
    printf("  input: %s\n", args->input);
    printf("  csv_out: %s\n", args->csv_out);
    printf("  runs: %llu\n", args->runs);
    printf("  warmup: %llu\n", args->warmup);
    printf("  order: %s\n", ordering_type_to_string(&(args->order->order)));
    printf("  seed: %llu\n", args->order->seed);
    printf("  kernel: %s\n", kernel_type_to_string(&(args->kernel)));
    return;
}

void print_csr_struct(const csr_t* csr) {
    printf("CSR:\n");
    printf("  rowindex: [ ");

    for (int i = 0; i < csr->n+1; i++) {
        printf("%llu ", csr->rowindex[i]);
    }

    printf("]\n  column: [ ");

    for (int i = 0; i < csr->entries; i++) {
        printf("%llu ", csr->column[i]);
    }

    printf("]\n");
    printf("  n: %llu\n", csr->n);
    printf("  entries: %llu\n", csr->entries);
    return;
}

void print_preprocessing_time_struct(const preprocessing_time_t* time) {
    printf("File reading time: %f\n", time->file_reading_time);
    printf("Sanitizing input time: %f\n", time->sanitizing_input_time);
    printf("Ordering time: %f\n", time->ordering_time);
    printf("CSR creation time: %f\n", time->csr_creation_time);
}

#endif