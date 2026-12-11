#include "libraries/pipeline.h"
#include "libraries/argument_parsing.h"
#include "libraries/printing.h"
#include "libraries/count.h"
#include "libraries/results.h"
#include "libraries/count_omp.h"

int main(int argc, char* argv[]) {
    // set default arguments
    args_t* args = (args_t*) xmalloc(sizeof(args_t));
    args->input = NULL;
    args->warmup = 5;
    args->runs = 10;
    args->kernel = MERGE;
    args->order = (ordering_t*) xmalloc(sizeof(ordering_t));
    args->order->order = ORIG;
    args->order->seed = 42;
    args->nproc = 1;
    args->schedule = STATIC;
    args->chunk = 1024;

    // check invalid argument number
    if (parse_args(argc, argv, args) != 0) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    // check invalid settings
    if (args->runs < 1) {
        fprintf(stderr, "--runs must be at least 1\n");
        return EXIT_FAILURE;
    }
    if (args->nproc < 1) {
        fprintf(stderr, "--nproc must be at least 1\n");
        return EXIT_FAILURE;
    }
    if (strcmp(GIT_COMMIT, "unknown") == 0) {
        fprintf(stderr, "warning: built without git run_info (use make); CSV rows will say 'unknown'\n");
    }

    // get csr from file and compute preprocessing time
    uintlist_t* degreelist = (uintlist_t*) xmalloc(sizeof(uintlist_t));
    prep_times_t prep_times = {0};
    csr_t* csr = (csr_t*) xmalloc(sizeof(csr_t));
    from_file_to_csr(args->input, args->order, csr, &prep_times, degreelist);

    // populate csr statistics
    csr_stats_t csr_stats = compute_csr_stats(csr);

    // populate run info fields
    run_info_t run_info;
    run_info_init(&run_info);
    run_info.dataset = results_basename(args->input);
    run_info.n = csr->n;
    run_info.m = csr->entries;
    run_info.order = ordering_type_to_string(&(args->order->order));
    run_info.seed = args->order->seed;
    run_info.kernel = kernel_type_to_string(&(args->kernel));
    run_info.threads = 1;
    run_info.schedule = "none";
    run_info.chunk = 0;
    run_info.proc_bind = "none";
    run_info.warmup = args->warmup;

    // execute runs
    unsigned warmup = args->warmup;
    unsigned runs   = args->runs;
    double* samples = (double*) xmalloc((size_t)runs * sizeof(double)); // array to store all runs time (to avoid csr overhead during run)
    counter_t expected = 0;
    int have_expected = 0;
    counter_t triangles = 0;

    // r holds current run id, both warmup and runs are computed together
    for (unsigned r = 0; r < warmup + runs; r++) {
        double t0 = now_time();
        // check for parallel execution
        if (args->nproc > 1) {
            triangles = count_triangles_omp(csr, args->kernel, args->nproc, args->schedule, args->chunk);
        } else {
            triangles = count_triangles_seq(csr, args->kernel);
        }
        double dt = now_time() - t0; // delta t

        // check triangle counting correctness
        if (!have_expected) {
            // take triangle count from first iteration
            expected = triangles;
            have_expected = 1;
        } else if (triangles != expected) {
            // exit on count error
            fprintf(stderr, "ERROR: run %u returned %llu, expected %llu\n", r,
                    (unsigned long long) triangles, (unsigned long long) expected);
            return EXIT_FAILURE;
        }

        // save time for timed runs
        if (r >= warmup) {
            samples[r - warmup] = dt;
        }
    }

    // report results
    printf("Dataset:   %s\n", run_info.dataset);
    printf("Order:     %s   Kernel: %s\n", run_info.order, run_info.kernel);
    printf("Nodes:     %u\n", csr->n);
    printf("Edges:     %u\n", csr->entries);
    printf("Triangles: %llu\n", (unsigned long long) expected);
    printf("CSR:       max row length %u, empty rows %u\n", csr_stats.max_rowlen, csr_stats.empty_rows);

    print_preprocessing_time_struct(&prep_times);

    printf("Counting (%u warmup, %u runs): median %.9f s   p90 %.9f s   min %.9f s\n", warmup, runs, median_of(samples, runs), percentile_of(samples, runs, 90), percentile_of(samples, runs, 1));
    if (runs < 10) {
        printf("note: with fewer than 10 runs, p90 is close to the maximum\n");
    }

    // write results csv
    FILE* f = runs_csv_open("results/runs.csv");
    if (f == NULL) return EXIT_FAILURE;
    for (unsigned i = 0; i < runs; i++)
        runs_csv_write(f, &run_info, &prep_times, &csr_stats, (int) i, samples[i], expected);
    fclose(f);

    // compute and write dataset csv
    dataset_stats_t dataset_stats = compute_dataset_stats(degreelist->list, csr->n, csr->entries, triangles);
    datasets_csv_write("results/datasets.csv", run_info.dataset, &dataset_stats);

    // cleanup
    free(samples);
    free_csr(&csr);
    free(args->order);
    free(args);
    free_uintlist(&degreelist);
    return 0;
}