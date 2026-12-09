#ifndef GRAPH_IO_H
#define GRAPH_IO_H

#include "common.h"
#include <errno.h>

/* ---------- DATATYPES ---------- */

typedef struct {
    vid_t u;
    vid_t v;
} edge_t;

typedef struct {
    edge_t* list;
    uint_t len;
} edgelist_t;

/* ---------- DECLARATIONS ---------- */

int read_edgelist_from_file(const char* path, edgelist_t* edgelist);
int cmp_edges(const void * a, const void * b);
void sort_edgelist(edgelist_t* edgelist);
void remove_duplicates_edgelist(edgelist_t* edgelist);
void free_edgelist(edgelist_t** list);
int cmp_vid(const void* a, const void* b);
uint_t lowest_id_in_list(const vid_t* list, uint_t max_value, vid_t key);
uint_t compact_ids(edgelist_t* g);

/* ---------- IMPLEMENTATIONS ---------- */

int read_edgelist_from_file(const char* path, edgelist_t* edgelist) {
    // open file
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    uint_t capacity = 1024; // initial capacity to malloc list
    edgelist->len = 0;
    edgelist->list = (edge_t*) xmalloc(capacity * sizeof(edge_t));

    // travel file and populate edgelist
    vid_t u, v;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#') continue; // comment line

        // realloc to increase list size
        if (edgelist->len >= capacity) {
            capacity *= 2;
            edgelist->list = (edge_t*) xrealloc(edgelist->list, capacity * sizeof(edge_t));
        }

        // parse line and get (u, v)
        errno = 0; // reset error value
        char *end;
        unsigned long long a = strtoull(line, &end, 10);
        if (end == line) continue; // blank or malformed line
        char *end2;
        unsigned long long b = strtoull(end, &end2, 10);
        if (end2 == end) continue;

        // check for vertex greater that UINT32_MAX
        if (errno == ERANGE || a >= UINT32_MAX || b >= UINT32_MAX) {
            fprintf(stderr, "vertex id out of 32-bit range in %s\n", path);
            fclose(f);
            free(edgelist->list);
            return -2;
        }

        // remove self-loops
        if (a == b) continue;

        // set u, v as min(a, b), max(a, b)
        if (a < b) {
            u = (vid_t) a;
            v = (vid_t) b;
        } else {
            u = (vid_t) b;
            v = (vid_t) a;
        }

        edgelist->list[edgelist->len].u = u;
        edgelist->list[edgelist->len].v = v;
        edgelist->len++;
    }

    fclose(f);

    // xrealloc to actual size
    if (edgelist->len > 0) {
        edgelist->list = (edge_t*) xrealloc(edgelist->list, edgelist->len * sizeof(edge_t));

    } else {
        free(edgelist->list);
        edgelist->list = NULL;
    }

    return 0;
}

int cmp_edges(const void * a, const void * b) {
    // compare two edge_t elements
    edge_t ea = *(edge_t*) a;
    edge_t eb = *(edge_t*) b;
    
    if (ea.u == eb.u) {
        return (ea.v > eb.v) - (ea.v < eb.v);
    } else {
        return (ea.u > eb.u) - (ea.u < eb.u);
    }
}

void sort_edgelist(edgelist_t* edgelist) {
    if (edgelist->len > 1) {
        qsort(edgelist->list, edgelist->len, sizeof(edge_t), cmp_edges);
    }
    return;
}

void remove_duplicates_edgelist(edgelist_t* edgelist) {
    if (edgelist == NULL || edgelist->list == NULL || edgelist->len == 0) {
        return;
    }

    // create temporary list to hold non-duplicated edges
    edge_t* tmp = (edge_t*) xmalloc(sizeof(edge_t) * edgelist->len);
    uint_t len = 0;

    // copy edges between lists
    for (uint_t i = 0; i < edgelist->len - 1; i++) {
        if (cmp_edges((const void *) &(edgelist->list[i]), (const void *) &(edgelist->list[i+1])) != 0) {
            tmp[len].u = edgelist->list[i].u;
            tmp[len].v = edgelist->list[i].v;
            len++;
        }
    }

    // add last element
    tmp[len].u = edgelist->list[edgelist->len - 1].u;
    tmp[len].v = edgelist->list[edgelist->len - 1].v;
    len++;

    // adjust list size
    tmp = (edge_t*) xrealloc(tmp, sizeof(edge_t) * len);

    // swap lists
    free(edgelist->list);
    edgelist->list = tmp;
    edgelist->len = len;
    return;
}

void free_edgelist(edgelist_t** list) {
    // free edgelist pointer, struct and all its arguments
    if (list == NULL || *list == NULL) return;
    else if ((*list)->list != NULL) {
        free((*list)->list);
        (*list)->list = NULL;
    }
    free(*list);
    *list = NULL;
    return;
}

int cmp_vid(const void* a, const void* b) {
    // compare two vid_t elements
    vid_t x = *(const vid_t*) a;
    vid_t y = *(const vid_t*) b;

    return (x > y) - (x < y);
}

uint_t lowest_id_in_list(const vid_t* list, uint_t max_value, vid_t key) {
    // find the id in which key appears into the list
    // WARNING: the key MUST BE in list, otherwise discard the return value
    uint_t lo = 0;
    uint_t hi = max_value;

    while (lo < hi) {
        uint_t mid = lo + (hi - lo) / 2;
        if (list[mid] < key){
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

uint_t compact_ids(edgelist_t* g) {
    // swap original ids with compacted ones (as some ids may not appear in the original list)
    // return number of vertices in compacted list
    if (g->len == 0) return 0;

    // save original vertex ids into list
    size_t total = 2 * (size_t) g->len;
    vid_t* old_ids = (vid_t*) xmalloc(total * sizeof(vid_t));

    for (uint_t i = 0; i < g->len; i++) {
        old_ids[2 * (size_t) i] = g->list[i].u;
        old_ids[2 * (size_t) i + 1] = g->list[i].v;
    }

    // sort vertex list
    qsort(old_ids, total, sizeof(vid_t), cmp_vid);

    // remove duplicates in old_ids
    uint_t n = 1;
    for (size_t i = 1; i < total; i++) {
        if (old_ids[i] != old_ids[n - 1]) {
            old_ids[n] = old_ids[i];
            n++;
        }
    }

    // map old vertex ids to their position in old_ids
    for (uint_t i = 0; i < g->len; i++) {
        g->list[i].u = (vid_t) lowest_id_in_list(old_ids, n, g->list[i].u);
        g->list[i].v = (vid_t) lowest_id_in_list(old_ids, n, g->list[i].v);
    }
    
    free(old_ids);
    return n;
}

#endif