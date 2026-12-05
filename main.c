#include "libraries/pipeline.h"
#include "libraries/argument_parsing.h"
#include "libraries/testing.h"
#include "libraries/count.h"

/* TODO: ordering.h -> implement random ordering
         count.h -> implement kernel types
*/

int main(int argc, char* argv[]) {
    preprocessing_time_t* preprocessing_time = (preprocessing_time_t*) malloc(sizeof(preprocessing_time_t));
    double t0 = 0;
    double t1 = 0;
    double counting_time = 0;

    // arguments parsing and sanification
    args_t* args = (args_t*) malloc(sizeof(args_t));

    // default values
    args->input = NULL;
    args->csv_out = NULL;
    args->warmup = 5;
    args->runs = 10;
    args->kernel = MERGE;
    args->order = (ordering_t*) malloc(sizeof(ordering_t));
    args->order->order = ORIG;
    args->order->seed = 42;

    if (parse_args(argc, argv, args) != 0) { 
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    // create csr from file
    csr_t* csr = (csr_t*) malloc(sizeof(csr_t));
    from_file_to_csr(args->input, args->order, csr, preprocessing_time);

    // count triangles
    t0 = now_time();
    counter_t triangles = count_triangles_seq(csr);
    t1 = now_time();
    counting_time = t1 - t0;

    printf("Nodes: %llu\n", csr->n);
    printf("Edges: %llu\n", csr->entries);
    printf("Triangles: %llu\n", triangles);

    print_preprocessing_time_struct(preprocessing_time);
    printf("Counting time: %f\n", counting_time);
    return 0;
}