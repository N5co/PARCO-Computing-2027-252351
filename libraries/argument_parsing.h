#ifndef ARGUMENT_PARSING_H
#define ARGUMENT_PARSING_H

#include <string.h>
#include <errno.h>
#include "common.h"

/* FLAGS:
    --warmup    number of warmups 
    --runs      number of runs
    --input     input file
    --kernel    [merge, binary] options
    --order     [orig, asc, desc, rand], row ordering
    --seed      seed for random order
    --nproc     number of processors to use
    --schedule  [static, dynamic, guided] openmp schedule
    --chunk     chunk size for omp scheduling
*/

/* ---------- DATATYPES ---------- */

#define MAX_ARGS 10 // also counting program name
#define MAX_ARGC (MAX_ARGS*2 - 1)
#define MAX_RUNS 10000
#define MAX_REPS 1000
#define MAX_PROC 96
#define MAX_CHUNK 8192

typedef struct {
    uint_t warmup;
    uint_t runs;
    const char* input;
    kernel_type_t kernel;
    ordering_t* order; // includes both order and seed
    uint_t nproc;
    schedule_type_t schedule;
    uint_t chunk;
} args_t;

/* ---------- DECLARATIONS ---------- */

uint_t parse_uint(const char* s, uint_t min, uint_t max, uint_t* out);
int parse_order(const char* s, ordering_type_t* order);
int parse_kernel(const char* s, kernel_type_t* kernel);
void usage(const char* prog);
int parse_args(int argc, char** argv, args_t* args);

/* ---------- IMPLEMENTATIONS ---------- */

uint_t parse_uint(const char* s, uint_t min, uint_t max, uint_t* out) {
    if (s == NULL || *s == '\0') return -1; // missing or empty string
    char* end;
    errno = 0; // reset error before call
    unsigned long long v = strtoull(s, &end, 10); // parse number
    if (errno == ERANGE) return -1; // check for overflow
    if (*end != '\0') return -1; // check end char correctness
    if (v < min || v > max || v >= UINT32_MAX) return -1; // out of range
    *out = (uint_t) v;
    return 0;
}

int parse_order(const char* s, ordering_type_t* order) {
    // parse order string
    if (strcmp(s, "ORIG") == 0) { *order = ORIG; return 0; }
    if (strcmp(s, "ASC") == 0) { *order = ASC; return 0; }
    if (strcmp(s, "DESC") == 0) { *order = DESC; return 0; }
    if (strcmp(s, "RAND") == 0) { *order = RAND; return 0; }
    return -1;
}

int parse_kernel(const char* s, kernel_type_t* kernel) {
    // parse kernel string
    if (strcmp(s, "MERGE") == 0) { *kernel = MERGE; return 0; }
    if (strcmp(s, "BINARY") == 0) { *kernel = BINARY; return 0; }
    return -1;
}

int parse_schedule(const char* s, schedule_type_t* schedule) {
    // parse schedule string
    if (strcmp(s, "STATIC") == 0) { *schedule = STATIC; return 0; }
    if (strcmp(s, "DYNAMIC") == 0) { *schedule = DYNAMIC; return 0; }
    if (strcmp(s, "GUIDED") == 0) { *schedule = GUIDED; return 0; }
    return -1;
}

void usage(const char* prog) {
    // print usage help message
    fprintf(stderr, "usage: %s --input FILE [--runs N] [--warmup N] [--order ORIG|ASC|DESC|RAND] [--seed N] [--kernel MERGE|BINARY] [--nproc N] [--schedule STATIC|DYNAMIC|GUIDED]\n", prog);
}

int parse_args(int argc, char** argv, args_t* args) {
    // check for too many arguments
    if (argc > MAX_ARGC) {
        fprintf(stderr, "too many arguments!\n");
        return -1;
    }

    // run each argument
    int i = 1;
    while(i < argc) {
        // parse flag
        const char* flag = argv[i];

        // check if flag has a following argument
        if (i+1 >= argc) {
            fprintf(stderr, "option %s needs a value\n", flag);
            return -1;
        }

        // parse value
        i++;
        const char* value = argv[i];
        i++;

        // mathc flag
        if (strcmp(flag, "--input") == 0) {
            args->input = value;
        }
        else if (strcmp(flag, "--runs") == 0) {
            if (parse_uint(value, 1, MAX_RUNS, &(args->runs))) { // check number validity
                fprintf(stderr, "bad --runs: %s\n", value);
                return -1;
            }
        }
        else if (strcmp(flag, "--warmup") == 0) {
            if (parse_uint(value, 1, MAX_REPS, &(args->warmup))) {
                fprintf(stderr, "bad --warmup: %s\n", value);
                return -1;
            }
        }
        else if (strcmp(flag, "--order") == 0) {
            if(parse_order(value, &(args->order->order))) {
                fprintf(stderr, "bad --order: %s\n", value);
                return -1;
            }
        }
        else if (strcmp(flag, "--seed") == 0) {
            if (parse_uint(value, 0, 100, &(args->order->seed))) {
                fprintf(stderr, "bad --seed: %s\n", value);
                return -1;
            }
        }
        else if (strcmp(flag, "--kernel") == 0) {
            if(parse_kernel(value, &(args->kernel))) {
                fprintf(stderr, "bad --kernel: %s\n", value);
                return -1;
            }
        }
        else if (strcmp(flag, "--nproc") == 0) {
            if (parse_uint(value, 1, MAX_PROC, &(args->nproc))) { // check number validity
                fprintf(stderr, "bad --nproc: %s\n", value);
                return -1;
            }
        }
        else if (strcmp(flag, "--schedule") == 0) {
            if(parse_schedule(value, &(args->schedule))) {
                fprintf(stderr, "bad --schedule: %s\n", value);
                return -1;
            }
        }
        else if (strcmp(flag, "--chunk") == 0) {
            if (parse_uint(value, 1, MAX_CHUNK, &(args->chunk))) { // check number validity
                fprintf(stderr, "bad --chunk: %s\n", value);
                return -1;
            }
        }
        else {
            fprintf(stderr, "unknown option: %s\n", flag);
            return -1;
        }
    }

    // check if input file is there
    if (args->input == NULL) {
        fprintf(stderr, "--input is required\n");
        return -1;
    }

    return 0;
}

#endif