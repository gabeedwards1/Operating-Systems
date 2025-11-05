#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "dyn_array.h"
#include "process_scheduling.h"


// private function
void virtual_cpu(ProcessControlBlock_t *process_control_block) 
{
    // decrement the burst time of the pcb
    --process_control_block->remaining_burst_time;
}

bool first_come_first_serve(dyn_array_t *ready_queue, ScheduleResult_t *result) 
{
        // validate pointers
        if (!ready_queue || !result) return false;

        size_t n = dyn_array_size(ready_queue);
        if (n == 0) {
            // setting everything to 0
            result->average_waiting_time    = 0.0f;
            result->average_turnaround_time = 0.0f;
            result->total_run_time          = 0UL; // unsigned long bc time cant be less than zero
            return true;
        }
    
        unsigned long clock = 0UL;   // keep track of time as processes run
        double total_wait = 0.0;     // sum of wait times
        double total_turn = 0.0;     // sum of turnaround times
    
       // JimR pushes the processes onto the back in reverse
       // so to get FCFS we need to pull them off the back
       // basically undoing the reversed ush so order is preserved
        while (!dyn_array_empty(ready_queue)) {
            ProcessControlBlock_t pcb;
            if (!dyn_array_extract_back(ready_queue, &pcb)) {
                // something went wrong pulling the pcb out
                return false;
            }
    
            // if the cpu is idle and the process hasn't arrived yet
            // jump to its arrival
            if (clock < pcb.arrival) {
                clock = pcb.arrival;
            }
    
            // waiting time = time we sat around since arrival before starting
            unsigned long wait_time   = clock - pcb.arrival;
    
            // run the process for its full burst
            unsigned long finish_time = clock + pcb.remaining_burst_time;
            unsigned long turnaround  = finish_time - pcb.arrival;
    
            // add the totals
            total_wait += (double)wait_time;
            total_turn += (double)turnaround;
    
            // move the clock forward
            clock = finish_time;
        }
    
        // average wait and turnaround = totals / number of processes
        result->average_waiting_time = (float)(total_wait / (double)n);
        result->average_turnaround_time = (float)(total_turn / (double)n);
        result->total_run_time = clock;
        
        // success
        return true;
}

bool shortest_job_first(dyn_array_t *ready_queue, ScheduleResult_t *result) 
{
    // validate pointers
    if (!ready_queue || !result) return false;

    size_t n = dyn_array_size(ready_queue);
    if (n == 0) {
        // setting everything to 0
        result->average_waiting_time    = 0.0f;
        result->average_turnaround_time = 0.0f;
        result->total_run_time          = 0UL; // nothing to run
        return true;
    }

    // make a local snapshot so we can mark jobs as done & record finish times
    ProcessControlBlock_t *pcbs = (ProcessControlBlock_t*)malloc(n * sizeof(*pcbs));
    uint32_t *finish = (uint32_t*)calloc(n, sizeof(uint32_t));
    bool *done = (bool*)calloc(n, sizeof(bool));
    if (!pcbs || !finish || !done) { free(pcbs); free(finish); free(done); return false; }
    for (size_t i = 0; i < n; ++i) pcbs[i] = *(ProcessControlBlock_t*)dyn_array_at(ready_queue, i);

    // start time at earliest arrival (avoids leading idle gap)
    uint32_t now = UINT32_MAX;
    for (size_t i = 0; i < n; ++i) if (pcbs[i].arrival < now) now = pcbs[i].arrival;
    if (now == UINT32_MAX) now = 0;

    // run until all processes have completed
    size_t completed = 0;
    while (completed < n) {
        // choose among arrived, unfinished processes the one with the smallest burst
        int best = -1;
        for (size_t i = 0; i < n; ++i) {
            if (!done[i] && pcbs[i].arrival <= now) {
                if (best == -1 || pcbs[i].remaining_burst_time < pcbs[best].remaining_burst_time) {
                    best = (int)i;
                }
            }
        }

        if (best == -1) {
            // CPU idle: jump to the next arrival strictly greater than 'now'
            uint32_t nextA = UINT32_MAX;
            for (size_t i = 0; i < n; ++i)
                if (!done[i] && pcbs[i].arrival > now && pcbs[i].arrival < nextA) nextA = pcbs[i].arrival;
            if (nextA == UINT32_MAX) break; // safety
            now = nextA;
            continue;
        }

        // non-preemptive: run chosen job to completion
        now += pcbs[best].remaining_burst_time;
        finish[best] = now;
        done[best] = true;
        ++completed;
    }

    // compute metrics: waiting, turnaround, and makespan
    double   total_wait = 0.0, total_turn = 0.0;
    uint32_t earliest = UINT32_MAX, last_finish = 0;
    for (size_t i = 0; i < n; ++i) {
        uint32_t bt = pcbs[i].remaining_burst_time;        // original burst
        uint32_t tat = finish[i] - pcbs[i].arrival;          // turnaround = finish - arrival
        uint32_t wt = tat - bt;                             // waiting = turnaround - burst
        total_wait += (double)wt;
        total_turn += (double)tat;
        if (pcbs[i].arrival < earliest) earliest = pcbs[i].arrival;
        if (finish[i] > last_finish) last_finish = finish[i];
    }

    result->average_waiting_time = (float)(total_wait / (double)n);
    result->average_turnaround_time = (float)(total_turn / (double)n);
    result->total_run_time = last_finish - earliest; // makespan

    // cleanup and success
    free(pcbs); free(finish); free(done);
    return true;
}

bool round_robin(dyn_array_t *ready_queue, ScheduleResult_t *result, size_t quantum) 
{
    // validate pointers and quantum
    if (!ready_queue || !result || quantum == 0) return false;

    size_t n = dyn_array_size(ready_queue);
    if (n == 0) {
        // setting everything to 0
        result->average_waiting_time = 0.0f;
        result->average_turnaround_time = 0.0f;
        result->total_run_time = 0UL; // nothing to run
        return true;
    }

    // snapshot + per-process state
    ProcessControlBlock_t *pcbs = (ProcessControlBlock_t*)malloc(n * sizeof(*pcbs));
    uint32_t *remain = (uint32_t*)malloc(n * sizeof(uint32_t));
    uint32_t *finish = (uint32_t*)calloc(n, sizeof(uint32_t));
    bool *done = (bool*)calloc(n, sizeof(bool));
    if (!pcbs || !remain || !finish || !done) { free(pcbs); free(remain); free(finish); free(done); return false; }

    for (size_t i = 0; i < n; ++i) {
        pcbs[i] = *(ProcessControlBlock_t*)dyn_array_at(ready_queue, i);
        remain[i] = pcbs[i].remaining_burst_time; // initialize remaining work
    }

    // start clock at earliest arrival
    uint32_t now = UINT32_MAX;
    for (size_t i = 0; i < n; ++i) if (pcbs[i].arrival < now) now = pcbs[i].arrival;
    if (now == UINT32_MAX) now = 0;

    // ---------- use dyn_array_t as FIFO ready queue ----------
    dyn_array_t *rq = dyn_array_create(0, sizeof(int), NULL);
    if (!rq) { free(pcbs); free(remain); free(finish); free(done); return false; }

    // seed queue with any processes that have already arrived
    // IMPORTANT: iterate BACK->FRONT so ties follow FCFS order expected by tests
    for (size_t i = n; i > 0; --i) {
        size_t idx = i - 1;
        if (!done[idx] && remain[idx] > 0 && pcbs[idx].arrival <= now) {
            int v = (int)idx;
            if (!dyn_array_push_back(rq, &v)) { dyn_array_destroy(rq); free(pcbs); free(remain); free(finish); free(done); return false; }
        }
    }

    size_t finished_cnt = 0;
    while (finished_cnt < n) {
        if (dyn_array_empty(rq)) {
            // CPU idle: jump to next arrival > now and enqueue anything ready by then
            uint32_t nextA = UINT32_MAX;
            for (size_t i = 0; i < n; ++i)
                if (!done[i] && remain[i] > 0 && pcbs[i].arrival > now && pcbs[i].arrival < nextA)
                    nextA = pcbs[i].arrival;

            if (nextA == UINT32_MAX) break; // nothing else will arrive
            now = nextA;

            // reseed everything ready by 'now' (BACK->FRONT to preserve FCFS among ties)
            for (size_t i = n; i > 0; --i) {
                size_t idx = i - 1;
                if (!done[idx] && remain[idx] > 0 && pcbs[idx].arrival <= now) {
                    int v = (int)idx;
                    if (!dyn_array_push_back(rq, &v)) { dyn_array_destroy(rq); free(pcbs); free(remain); free(finish); free(done); return false; }
                }
            }
            continue;
        }

        // dequeue front
        int idx = -1;
        if (!dyn_array_extract_front(rq, &idx)) { dyn_array_destroy(rq); free(pcbs); free(remain); free(finish); free(done); return false; }
        if (idx < 0 || done[(size_t)idx] || remain[(size_t)idx] == 0) continue; // safety

        // run for up to 'quantum'
        uint32_t slice = (uint32_t)quantum;
        uint32_t work;
        if (remain[(size_t)idx] < slice) {
            work = remain[(size_t)idx];
        } else {
            work = slice;
        }
        uint32_t end  = now + work;

        // enqueue any arrivals in (now, end]
        for (size_t i = 0; i < n; ++i) {
            if (!done[i] && remain[i] > 0 && pcbs[i].arrival > now && pcbs[i].arrival <= end) {
                int v = (int)i;
                if (!dyn_array_push_back(rq, &v)) { dyn_array_destroy(rq); free(pcbs); free(remain); free(finish); free(done); return false; }
            }
        }

        // advance time and update remaining
        now = end;
        remain[(size_t)idx] -= work;

        if (remain[(size_t)idx] == 0) {
            done[(size_t)idx] = true;
            finish[(size_t)idx] = now;
            ++finished_cnt;
        } else {
            // time slice used up but not finished -> requeue at back
            if (!dyn_array_push_back(rq, &idx)) { dyn_array_destroy(rq); free(pcbs); free(remain); free(finish); free(done); return false; }
        }
    }

    // compute metrics: waiting, turnaround, and makespan
    double   total_wait = 0.0, total_turn = 0.0;
    uint32_t earliest = UINT32_MAX, last_finish = 0;
    for (size_t i = 0; i < n; ++i) {
        uint32_t bt = pcbs[i].remaining_burst_time;           // original burst
        uint32_t tat = finish[i] - pcbs[i].arrival;           // turnaround = finish - arrival
        uint32_t wt = tat - bt;                               // waiting = turnaround - burst
        total_wait += (double)wt;
        total_turn += (double)tat;
        if (pcbs[i].arrival < earliest) earliest = pcbs[i].arrival;
        if (finish[i] > last_finish) last_finish = finish[i];
    }

    result->average_waiting_time = (float)(total_wait / (double)n);
    result->average_turnaround_time = (float)(total_turn / (double)n);
    result->total_run_time = last_finish - earliest; // makespan

    // cleanup and success
    dyn_array_destroy(rq);
    free(pcbs); free(remain); free(finish); free(done);
    return true;
}

dyn_array_t *load_process_control_blocks(const char *input_file) 
{
    // make sure we actually got a file path
    if (!input_file) {
        return NULL;
    }

    // try to open file for reading
    int fd = open(input_file, O_RDONLY);
    if (fd < 0) {
        return NULL; // file could not be opened
    }

    uint32_t n = 0;
    // first thing in the file is the # of processes
    if (read(fd, &n, sizeof(uint32_t)) != sizeof(uint32_t)) {
        close(fd);
        return NULL; // couldnt read the count properly
    }

    // make a dynamic array big enough to hold all the pcbs
    dyn_array_t *arr = dyn_array_create(n, sizeof(ProcessControlBlock_t), NULL);
    if (!arr) {
        close(fd);
        return NULL; // allocation failed
    }

    // now loop and read each pcb (burst, priority, arrival)
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t burst = 0, priority = 0, arrival = 0;

        // read the three values for this pcb
        if (read(fd, &burst, sizeof(uint32_t)) != sizeof(uint32_t) ||
            read(fd, &priority, sizeof(uint32_t)) != sizeof(uint32_t) ||
            read(fd, &arrival, sizeof(uint32_t)) != sizeof(uint32_t)) {
            // if any read fails bail out and clean up
            dyn_array_destroy(arr);
            close(fd);
            return NULL;
        }

        // set up the struct sith the values we just read
        ProcessControlBlock_t pcb = {
            .remaining_burst_time = burst,
            .priority = priority,
            .arrival = arrival,
            .started = false
        };

        // push it on the dyn_array
        if (!dyn_array_push_back(arr, &pcb)) {
            dyn_array_destroy(arr);
            close(fd);
            return NULL; // failed to insert
        }
    }
    
    // all good close the file and return the array
    close(fd);
    return arr;
}

bool shortest_remaining_time_first(dyn_array_t *ready_queue, ScheduleResult_t *result) 
{
    // validate pointers
    if (!ready_queue || !result) return false;

    size_t n = dyn_array_size(ready_queue);
    if (n == 0) {
        // setting everything to 0
        result->average_waiting_time = 0.0f;
        result->average_turnaround_time = 0.0f;
        result->total_run_time = 0UL; // nothing to run
        return true;
    }

    // snapshot + per-process state
    ProcessControlBlock_t *pcbs = (ProcessControlBlock_t*)malloc(n * sizeof(*pcbs));
    uint32_t *remain = (uint32_t*)malloc(n * sizeof(uint32_t));
    uint32_t *finish = (uint32_t*)calloc(n, sizeof(uint32_t));
    bool *done = (bool*)calloc(n, sizeof(bool));
    if (!pcbs || !remain || !finish || !done) { free(pcbs); free(remain); free(finish); free(done); return false; }
    for (size_t i = 0; i < n; ++i) {
        pcbs[i]  = *(ProcessControlBlock_t*)dyn_array_at(ready_queue, i);
        remain[i]= pcbs[i].remaining_burst_time; // initialize remaining work
    }

    // start time at earliest arrival
    uint32_t now = UINT32_MAX;
    for (size_t i = 0; i < n; ++i) if (pcbs[i].arrival < now) now = pcbs[i].arrival;
    if (now == UINT32_MAX) now = 0;

    // main loop: always run the arrived process with the least remaining time
    size_t completed = 0;
    while (completed < n) {
        // pick the best candidate among arrived, unfinished processes
        int best = -1;
        for (size_t i = 0; i < n; ++i) {
            if (!done[i] && pcbs[i].arrival <= now && remain[i] > 0) {
                if (best == -1 || remain[i] < remain[best]) best = (int)i;
            }
        }

        if (best == -1) {
            // nothing ready: jump to next arrival strictly greater than 'now'
            uint32_t nextA = UINT32_MAX;
            for (size_t i = 0; i < n; ++i)
                if (!done[i] && pcbs[i].arrival > now && pcbs[i].arrival < nextA) nextA = pcbs[i].arrival;
            if (nextA == UINT32_MAX) break; // safety
            now = nextA;
            continue;
        }

        // determine the next event:
        // either this process finishes, or a new arrival happens (which may preempt)
        uint32_t time_to_finish = remain[best];
        uint32_t nextA = UINT32_MAX;
        for (size_t i = 0; i < n; ++i) {
            if (!done[i] && pcbs[i].arrival > now && pcbs[i].arrival < nextA) {
                nextA = pcbs[i].arrival;
            }
        }

        if (nextA == UINT32_MAX) {
            // no more arrivals -> run to completion
            now += time_to_finish;
            remain[best] = 0;
        } else {
            // run until either finish time or just before the next arrival
            uint32_t window = nextA - now;
            uint32_t run;
            if (time_to_finish < window) {
                run = time_to_finish;
            } else {
                run = window;
            }
            now += run;
            remain[best] -= run;
        }

        if (remain[best] == 0) {
            // finished: record and count it
            done[best] = true;
            finish[best] = now;
            ++completed;
        }
    }

    // compute metrics: waiting, turnaround, and makespan
    double   total_wait = 0.0, total_turn = 0.0;
    uint32_t earliest = UINT32_MAX, last_finish = 0;
    for (size_t i = 0; i < n; ++i) {
        uint32_t bt = pcbs[i].remaining_burst_time;          // original burst
        uint32_t tat = finish[i] - pcbs[i].arrival;           // turnaround = finish - arrival
        uint32_t wt = tat - bt;                              // waiting = turnaround - burst
        total_wait += (double)wt;
        total_turn += (double)tat;
        if (pcbs[i].arrival < earliest) earliest = pcbs[i].arrival;
        if (finish[i] > last_finish) last_finish = finish[i];
    }

    result->average_waiting_time = (float)(total_wait / (double)n);
    result->average_turnaround_time = (float)(total_turn / (double)n);
    result->total_run_time = last_finish - earliest; // makespan

    // cleanup and success
    free(pcbs); 
    free(remain); 
    free(finish); 
    free(done);
    return true;
}
