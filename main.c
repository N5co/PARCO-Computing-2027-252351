#include "libraries/pipeline.h"
#include "libraries/argument_parsing.h"
#include "libraries/testing.h"
#include "libraries/count.h"
#include "libraries/csr.h"

/* TODO: ordering.h -> implement random ordering
         count.h -> implement kernel types
*/

int main(int argc, char* argv[]) {
    prep_times_t* preprocessing_time = (prep_times_t*) xmalloc(sizeof(prep_times_t));
    double t0 = 0;
    double t1 = 0;
    double counting_time = 0;
    
    run_info_t* run_info = (run_info_t*) xmalloc(sizeof(run_info_t));
    run_info_init(run_info); // initialize results struct

    // arguments parsing and sanification
    args_t* args = (args_t*) xmalloc(sizeof(args_t));

    // default values
    args->input = NULL;
    args->csv_out = NULL;
    args->warmup = 5;
    args->runs = 10;
    args->kernel = MERGE;
    args->order = (ordering_t*) xmalloc(sizeof(ordering_t));
    args->order->order = ORIG;
    args->order->seed = 42;

    if (parse_args(argc, argv, args) != 0) { 
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    // create csr from file
    csr_t* csr = (csr_t*) xmalloc(sizeof(csr_t));
    from_file_to_csr(args->input, args->order, csr, preprocessing_time);

    // populate run_info fields
    run_info->dataset = results_basename(args->input);
    run_info->n = csr->n;
    run_info->m = csr->entries;
    run_info->order = ordering_type_to_string(&(args->order->order));
    run_info->seed = args->order->seed;
    run_info->kernel = kernel_type_to_string(&(args->kernel));
    run_info->threads = 1;
    run_info->schedule = "none";
    run_info->chunk = 0;
    run_info->proc_bind = "none";
    run_info->warmup = args->warmup;

    // populate dataset statistics
    counter_t triangles = count_triangles_seq(csr);
    vid_t* degreelist = (vid_t*) xmalloc(csr->n * sizeof(vid_t));
    compute_degreelist_from_csr(csr, degreelist);
    dataset_stats_t dataset_stats = compute_dataset_stats(degreelist, csr->n, csr->entries, triangles);
    free(degreelist);

    // populate csr statistics
    csr_stats_t csr_stats = compute_csr_stats(csr);

    // write datasets.csv
    datasets_csv_write("results/datasets.csv", run_info->dataset, &dataset_stats);

    // open runs.csv
    FILE* runs_csv = runs_csv_open("results/runs.csv");

    // warmup rounds
    for (uint_t i = 0; i < args->warmup; i++) {
        triangles = count_triangles_seq(csr);
        triangles++; // avoid skipping the count by the compiler
    }

    // timed rounds
    for (uint_t i = 0; i < args->runs; i++) {
        t0 = now_time();
        triangles = count_triangles_seq(csr);
        t1 = now_time();
        counting_time = t1 - t0;

        // print results to csv
        runs_csv_write(runs_csv, run_info, preprocessing_time, &csr_stats, i, counting_time, triangles);
    }

    return 0;
}