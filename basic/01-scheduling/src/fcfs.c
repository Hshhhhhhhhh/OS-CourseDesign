#include "scheduler.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int cmp_arrival(const void *a, const void *b)
{
    const Process *pa = (const Process *)a;
    const Process *pb = (const Process *)b;
    if (pa->arrival_time != pb->arrival_time) return pa->arrival_time - pb->arrival_time;
    return pa->pid - pb->pid;
}

void sched_fcfs(const Process *procs, int n, SchedResult *result)
{
    memset(result, 0, sizeof(*result));
    snprintf(result->algorithm_name, sizeof(result->algorithm_name), "FCFS");

    memcpy(result->processes, procs, sizeof(Process) * n);
    result->n_processes = n;
    qsort(result->processes, n, sizeof(Process), cmp_arrival);

    int current_time = 0;
    for (int i = 0; i < n; ++i) {
        Process *p = &result->processes[i];

        if (current_time < p->arrival_time) {
            result_append_gantt(result, -1, "IDLE", current_time, p->arrival_time);
            current_time = p->arrival_time;
        }

        p->start_time      = current_time;
        result_append_gantt(result, p->pid, p->name, current_time, current_time + p->burst_time);
        current_time      += p->burst_time;
        p->completion_time = current_time;
        p->remaining_time  = 0;
        p->is_completed    = true;
    }
    result_finalize(result);
}
