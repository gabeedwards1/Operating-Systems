#include <stdio.h>
#include <stdlib.h>

#include "dyn_array.h"
#include "process_scheduling.h"

#define FCFS "FCFS"
#define P "P"
#define RR "RR"
#define SJF "SJF"

// Add and comment your analysis code in this function.
// THIS IS NOT FINISHED.
int main(int argc, char **argv) 
{
    // Basic CLI validation: need at least file + algorithm
    if (argc < 3) 
    {
        // usage message matches the spec
        printf("%s <pcb file> <schedule algorithm> [quantum]\n", argv[0]);
        printf("  schedule algorithm: %s | %s | %s | %s\n", FCFS, SJF, P, RR);
        printf("  quantum: required only for %s\n", RR);
        return EXIT_FAILURE;
    }

    // pull args
    const char *pcb_file = argv[1];
    const char *algo     = argv[2];

    // load PCBs from file into our ready queue
    dyn_array_t *ready = load_process_control_blocks(pcb_file);
    if (!ready)
    {
        fprintf(stderr, "Error: failed to load PCBs from '%s'\n", pcb_file);
        return EXIT_FAILURE;
    }

    // record how many processes we *attempted* to schedule (fcfs will drain the queue)
    const size_t n_procs = dyn_array_size(ready);

    // set up result holder
    ScheduleResult_t sr;
    memset(&sr, 0, sizeof(sr));

    // Decide which algorithm to run.
    // Accept exact tokens per assignment. Also accept lowercase to be user-friendly.
    int ran = 0; // track success path selection

    // FCFS
    if (strcmp(algo, FCFS) == 0 || strcmp(algo, "fcfs") == 0)
    {
        if (!first_come_first_serve(ready, &sr))
        {
            fprintf(stderr, "Error: FCFS scheduling failed.\n");
            dyn_array_destroy(ready);
            return EXIT_FAILURE;
        }
        ran = 1;
    }
    // SJF (non-preemptive)
    else if (strcmp(algo, SJF) == 0 || strcmp(algo, "sjf") == 0)
    {
        if (!shortest_job_first(ready, &sr))
        {
            fprintf(stderr, "Error: SJF scheduling failed.\n");
            dyn_array_destroy(ready);
            return EXIT_FAILURE;
        }
        ran = 1;
    }
    // SRTF (preemptive), token "P" in the assignment
    else if (strcmp(algo, P) == 0 || strcmp(algo, "p") == 0)
    {
        if (!shortest_remaining_time_first(ready, &sr))
        {
            fprintf(stderr, "Error: SRTF (P) scheduling failed.\n");
            dyn_array_destroy(ready);
            return EXIT_FAILURE;
        }
        ran = 1;
    }
    // Round Robin (requires quantum argument)
    else if (strcmp(algo, RR) == 0 || strcmp(algo, "rr") == 0)
    {
        if (argc < 4)
        {
            fprintf(stderr, "Error: RR requires a time quantum.\n");
            fprintf(stderr, "Usage: %s %s %s <quantum>\n", argv[0], pcb_file, RR);
            dyn_array_destroy(ready);
            return EXIT_FAILURE;
        }

        // parse quantum as size_t via strtoul
        char *endptr = NULL;
        unsigned long q_ul = strtoul(argv[3], &endptr, 10);

        if (endptr == argv[3] || *endptr != '\0')
        {
            fprintf(stderr, "Error: quantum '%s' is not a valid integer.\n", argv[3]);
            dyn_array_destroy(ready);
            return EXIT_FAILURE;
        }
        if (q_ul == 0UL)
        {
            fprintf(stderr, "Error: quantum must be > 0.\n");
            dyn_array_destroy(ready);
            return EXIT_FAILURE;
        }

        size_t quantum = (size_t)q_ul;

        if (!round_robin(ready, &sr, quantum))
        {
            fprintf(stderr, "Error: RR scheduling failed.\n");
            dyn_array_destroy(ready);
            return EXIT_FAILURE;
        }
        ran = 1;
    }
    else
    {
        fprintf(stderr, "Error: unknown algorithm '%s'. Use %s | %s | %s | %s\n",
                algo, FCFS, SJF, P, RR);
        dyn_array_destroy(ready);
        return EXIT_FAILURE;
    }

    // we should have run something at this point
    if (!ran)
    {
        fprintf(stderr, "Error: no algorithm executed.\n");
        dyn_array_destroy(ready);
        return EXIT_FAILURE;
    }

    // Print results in a human-readable format (copy-paste into README if needed).
    // Using 6 decimals for floats to match test style.
    printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
    printf("----- Scheduling Analysis -----\n");
    printf("  PCB file      : %s\n", pcb_file);
    printf("  Algorithm     : %s\n", algo);
    printf("  # of processes: %zu\n", n_procs);
    printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
    printf("Average Waiting Time   : %.6f\n", sr.average_waiting_time);
    printf("Average Turnaround Time : %.6f\n", sr.average_turnaround_time);
    printf("Total Clock Time        : %lu\n",  sr.total_run_time);
    printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");

    // cleanup
    dyn_array_destroy(ready);

    return EXIT_SUCCESS;
}
