#ifndef COMMON_H
#define COMMON_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

/* ---------- DATATYPES ---------- */

typedef uint32_t vid_t; // for vertex numbers and ids
typedef uint32_t uint_t; // for general unsigned int usage
typedef uint64_t counter_t; // for triangle counter

typedef enum {ORIG, ASC, DESC, RAND} ordering_type_t;
typedef enum {MERGE, BINARY} kernel_type_t;
typedef enum {STATIC, DINAMIC, GUIDED} schedule_type_t;

typedef struct {
    ordering_type_t order;
    uint_t seed;
} ordering_t;

/* ---------- DECLARATIONS ---------- */

static void* xmalloc(size_t n);
static void* xcalloc(size_t count, size_t size);
static void* xrealloc(void* old, size_t n);
static inline uint32_t min_uint32(uint32_t a, uint32_t b);
static inline uint32_t max_uint32(uint32_t a, uint32_t b);
const char* ordering_type_to_string (const ordering_type_t* order);
const char* kernel_type_to_string (const kernel_type_t* kernel);
const char* schedule_type_to_string (const schedule_type_t* schedule);

/* ---------- IMPLEMENTATIONS ---------- */

// wrappers for safe memory allocation
static void* xmalloc(size_t n) {
    void* p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "out of memory (%zu bytes)\n", n); exit(EXIT_FAILURE); }
    return p;
}

static void* xcalloc(size_t count, size_t size) {
    void* p = calloc(count ? count : 1, size ? size : 1);
    if (!p) { fprintf(stderr, "out of memory (%zu x %zu bytes)\n", count, size); exit(EXIT_FAILURE); }
    return p;
}

static void* xrealloc(void* old, size_t n) {
    void* p = realloc(old, n ? n : 1);
    if (!p) { fprintf(stderr, "out of memory (%zu bytes)\n", n); exit(EXIT_FAILURE); }
    return p;
}

static inline uint32_t min_uint32(uint32_t a, uint32_t b) {
    if (a <= b) {
        return a;
    }
    return b;
}

static inline uint32_t max_uint32(uint32_t a, uint32_t b) {
    if (a >= b) {
        return a;
    }
    return b;
}

const char* ordering_type_to_string (const ordering_type_t* order) {
    const char* ret = "NONE";
    
    if (*order == ORIG) {
        ret = "ORIG";
    } else if (*order == ASC) {
        ret = "ASC";
    } else if (*order == DESC) {
        ret = "DESC";
    } else if (*order == RAND) {
        ret = "RAND";
    }

    return ret;
}

const char* kernel_type_to_string (const kernel_type_t* kernel) {
    const char* ret = "NONE";
    
    if (*kernel == MERGE) {
        ret = "MERGE";
    } else if (*kernel == BINARY) {
        ret = "BINARY";
    }

    return ret;
}

const char* schedule_type_to_string (const schedule_type_t* schedule) {
    const char* ret = "NONE";
    
    if (*schedule == STATIC) {
        ret = "STATIC";
    } else if (*schedule == DINAMIC) {
        ret = "DINAMIC";
    } else if (*schedule == GUIDED) {
        ret = "GUIDED";
    }

    return ret;
}

#endif