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

int read_edgelist_from_file(const char* path, edgelist_t* edgelist, uint_t* max_vertex);
int cmp_edges(const void * a, const void * b);
void sort_edgelist(edgelist_t* edgelist);
void remove_duplicates_edgelist(edgelist_t* edgelist);
void free_edgelist(edgelist_t** list);

/* ---------- IMPLEMENTATIONS ---------- */

int read_edgelist_from_file(const char* path, edgelist_t* edgelist, uint_t* max_vertex) {
    // open file
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    uint_t capacity = 1024; // initial capacity to malloc list
    edgelist->len = 0;
    edgelist->list = (edge_t*) xmalloc(capacity * sizeof(edge_t));
    *max_vertex = 0;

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

        // modify max_vertex if needed (v > u by construction)
        if (v > *max_vertex) {
            *max_vertex = v;
        }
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