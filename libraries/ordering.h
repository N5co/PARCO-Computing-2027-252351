#ifndef ORDERING_H
#define ORDERING_H

#include "common.h"
#include "graph_io.h"

/* ---------- DATATYPES ---------- */

typedef struct {
    vid_t degree;
    vid_t v;
} order_t;

typedef struct {
    vid_t* list;
    uint_t len;
} uintlist_t;

/* ---------- DEFINITIONS ---------- */

void compute_degreelist(const edgelist_t* edgelist, const uint_t max_vertex, uintlist_t* degreelist);
int cmp_lt_orders(const void * a, const void * b);
int cmp_gt_orders(const void * a, const void * b);
void compute_ranklist(const uintlist_t* degreelist, const ordering_t* ordering, uintlist_t* ranklist);
void compute_relabeled_edgelist(const edgelist_t* edgelist, const uintlist_t* ranklist, edgelist_t* outlist);
void free_uintlist(uintlist_t** list);
static inline uint64_t splitmix64(uint64_t* seed);
static inline uint64_t random_generator(uint64_t* seed, uint64_t bound);
static inline void fill_random_ranks(uintlist_t* ranklist, uint64_t seed);

/* ---------- IMPLEMENTATIONS ---------- */

void compute_degreelist(const edgelist_t* edgelist, const uint_t max_vertex, uintlist_t* degreelist) {
    // compute number of edges for each vertex
    degreelist->list = (vid_t*) xcalloc(max_vertex + 1, sizeof(vid_t));
    degreelist->len = max_vertex + 1;
    
    for (uint_t i = 0; i < edgelist->len; i++) {
        (degreelist->list[edgelist->list[i].u])++;
        (degreelist->list[edgelist->list[i].v])++;
    }

    return;
}

int cmp_lt_orders(const void * a, const void * b) {
    // compare two order_t elements (a < b)
    order_t ea = *(order_t*) a;
    order_t eb = *(order_t*) b;
    
    if (ea.degree == eb.degree) {
        return (ea.v > eb.v) - (ea.v < eb.v);
    } else {
        return (ea.degree > eb.degree) - (ea.degree < eb.degree);
    }
}

int cmp_gt_orders(const void * a, const void * b) {
    // compare two order_t elements (a > b)
    order_t ea = *(order_t*) a;
    order_t eb = *(order_t*) b;
    
    if (ea.degree == eb.degree) {
        return (eb.v > ea.v) - (eb.v < ea.v);
    } else {
        return (eb.degree > ea.degree) - (eb.degree < ea.degree);
    }
}

void compute_ranklist(const uintlist_t* degreelist, const ordering_t* ordering, uintlist_t* ranklist) {
    if (ordering->order == ASC || ordering->order == DESC) {
        // order vertices by their degree
        order_t* tmp = (order_t*) xmalloc(sizeof(order_t) * degreelist->len);

        for (uint_t i = 0; i < degreelist->len; i++) {
            tmp[i].degree = degreelist->list[i];
            tmp[i].v = i;
        }

        // select ordering based on flag
        if (ordering->order == ASC) {
            qsort(tmp, degreelist->len, sizeof(order_t), cmp_lt_orders);
        } else if (ordering->order == DESC) {
            qsort(tmp, degreelist->len, sizeof(order_t), cmp_gt_orders);
        }

        // create ranklist based on order
        ranklist->list = (vid_t*) xmalloc(sizeof(vid_t) * degreelist->len);
        ranklist->len = degreelist->len;

        for (uint_t i = 0; i < degreelist->len; i++) {
            vid_t r_i = tmp[i].v;
            ranklist->list[r_i] = i; 
        }

        free(tmp);

    } else if (ordering->order == RAND) {
        ranklist->list = (vid_t*) xmalloc(sizeof(vid_t) * degreelist->len);
        ranklist->len = degreelist->len;
        fill_random_ranks(ranklist, ordering->seed);
    }
    
    return;
}

void compute_relabeled_edgelist(const edgelist_t* edgelist, const uintlist_t* ranklist, edgelist_t* outlist) {
    // change vertices id based on rank
    outlist->list = (edge_t*) xmalloc(sizeof(edge_t) * edgelist->len);
    outlist->len = edgelist->len;

    for (uint_t i = 0; i < edgelist->len; i++) {
        vid_t ru = ranklist->list[edgelist->list[i].u];  
        vid_t rv = ranklist->list[edgelist->list[i].v];

        vid_t u = min_uint32(ru, rv);
        vid_t v = max_uint32(ru, rv);
        
        outlist->list[i].u = u;
        outlist->list[i].v = v;
    }
}

void free_uintlist(uintlist_t** list) {
    if (list == NULL || *list == NULL) return;
    else if ((*list)->list != NULL) {
        free((*list)->list);
        (*list)->list = NULL;
    }
    free(*list);
    *list = NULL;
    return;
}

static inline uint64_t splitmix64(uint64_t* seed) {
    // alternative to rand(), equal on every machine
    uint64_t z = (*seed += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static inline uint64_t random_generator(uint64_t* seed, uint64_t bound) {
    // generate an int from 0 to bound - 1
    // alternative to modulo, to remove bias from it
    uint64_t threshold = (0 - bound) % bound; // 2^64 % bound

    while(1) {
        uint64_t r = splitmix64(seed);
        if (r >= threshold) {
            return r % bound;
        }
    }
}

static inline void fill_random_ranks(uintlist_t* ranklist, uint64_t seed) {
    // randomize ranklist with Fisher-Yates algorithm
    vid_t* list = ranklist->list;
    uint_t n = ranklist->len;

    // populate ranklist based on original order
    for (uint_t i = 0; i < n; i++) {
        list[i] = (vid_t) i;
    }

    // randomize ranklist
    for (uint_t i = n; i > 1; i--) {
        uint_t j = (uint_t) random_generator(&seed, i);
        vid_t tmp = list[i - 1];
        list[i - 1] = list[j];
        list[j] = tmp;
    }
}

#endif