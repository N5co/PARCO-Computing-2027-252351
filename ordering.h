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

typedef enum {RAND, ASC, DESC} ordering_type_t;

typedef struct {
    ordering_type_t order;
    uint_t seed;
} ordering_t;

/* ---------- DEFINITIONS ---------- */

void compute_degreelist(const edgelist_t* edgelist, const uint_t max_vertex, uintlist_t* degreelist);
int cmp_lt_orders(const void * a, const void * b);
int cmp_gt_orders(const void * a, const void * b);
void compute_ranklist(const uintlist_t* degreelist, const ordering_t* ordering, uintlist_t* ranklist);
void compute_relabeled_edgelist(const edgelist_t* edgelist, const uintlist_t* ranklist, edgelist_t* outlist);
void free_uintlist(uintlist_t** list);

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
    // compare two order_t elements (a >= b)
    order_t ea = *(order_t*) a;
    order_t eb = *(order_t*) b;
    
    if (ea.degree == eb.degree) {
        return (eb.v > ea.v) - (eb.v < ea.v);
    } else {
        return (eb.degree > ea.degree) - (eb.degree < ea.degree);
    }
}

void compute_ranklist(const uintlist_t* degreelist, const ordering_t* ordering, uintlist_t* ranklist) {
    // order vertices by their degree
    order_t* tmp = (order_t*) xmalloc(sizeof(order_t) * degreelist->len);

    for (uint_t i = 0; i < degreelist->len; i++) {
        tmp[i].degree = degreelist->list[i];
        tmp[i].v = i;
    }

    // select ordering based on flag
    if (ordering->order == ASC) qsort(tmp, degreelist->len, sizeof(order_t), cmp_lt_orders);
    else if (ordering->order == DESC) qsort(tmp, degreelist->len, sizeof(order_t), cmp_gt_orders);

    // create ranklist based on order
    ranklist->list = (vid_t*) xmalloc(sizeof(vid_t) * degreelist->len);
    ranklist->len = degreelist->len;

    for (uint_t i = 0; i < degreelist->len; i++) {
        vid_t r_i = tmp[i].v;
        ranklist->list[r_i] = i; 
    }

    free(tmp);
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
    if ((*list)->list != NULL) {
        free((*list)->list);
        (*list)->list = NULL;
    }
    free(*list);
    *list = NULL;
    return;
}

#endif