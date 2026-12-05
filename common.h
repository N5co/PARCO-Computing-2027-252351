#ifndef COMMON_H
#define COMMON_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

/* ---------- DATATYPES ---------- */

typedef uint32_t vid_t; // for vertex numbers and ids
typedef uint32_t uint_t; // for general unsigned int usage
typedef uint64_t counter_t; // for triangle counter

/* ---------- DECLARATIONS ---------- */

static void* xmalloc(size_t n);
static void* xcalloc(size_t count, size_t size);
static void* xrealloc(void* old, size_t n);
static inline uint32_t min_uint32(uint32_t a, uint32_t b);
static inline uint32_t max_uint32(uint32_t a, uint32_t b);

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

#endif