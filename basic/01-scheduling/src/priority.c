#include "scheduler.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

void sched_priority_nonpreemptive(const Process *procs, int n, SchedResult *result)
{
    memset(result, 0, sizeof(*result));
    snprintf(result->algorithm_name, sizeof(result->algorithm_name),
             "Priority (Non-preemptive)");

    memcpy(result->processes, procs, sizeof(Process) * n);
    result->n_processes = n;

    int completed    = 0;
    int current_time = 0;

    while (completed < n) {
        int idx = -1;
        int best_pri = INT_MAX;

        for (int i = 0; i < n; ++i) {
            Process *p = &result->processes[i];
            if (!p->is_completed && p->arrival_time <= current_time) {
                if (p->priority < best_pri ||
                    (p->priority == best_pri && idx >= 0 &&
                     p->arrival_time < result->processes[idx].arrival_time)) {
                    best_pri = p->priority;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; ++i) {
                Process *p = &result->processes[i];
                if (!p->is_completed && p->arrival_time < next_arrival) {
                    next_arrival = p->arrival_time;
                }
            }
            result_append_gantt(result, -1, "IDLE", current_time, next_arrival);
            current_time = next_arrival;
            continue;
        }

        Process *p = &result->processes[idx];
        p->start_time = current_time;
        result_append_gantt(result, p->pid, p->name, current_time, current_time + p->burst_time);
        current_time      += p->burst_time;
        p->completion_time = current_time;
        p->remaining_time  = 0;
        p->is_completed    = true;
        completed++;
    }
    result_finalize(result);
}

void sched_priority_preemptive(const Process *procs, int n, SchedResult *result)
{
    memset(result, 0, sizeof(*result));
    snprintf(result->algorithm_name, sizeof(result->algorithm_name),
             "Priority (Preemptive)");

    memcpy(result->processes, procs, sizeof(Process) * n);
    result->n_processes = n;

    int completed    = 0;
    int current_time = 0;

    while (completed < n) {
        int idx = -1;
        int best_pri = INT_MAX;

        for (int i = 0; i < n; ++i) {
            Process *p = &result->processes[i];
            if (!p->is_completed && p->arrival_time <= current_time && p->remaining_time > 0) {
                if (p->priority < best_pri) {
                    best_pri = p->priority;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; ++i) {
                Process *p = &result->processes[i];
                if (!p->is_completed && p->arrival_time < next_arrival) {
                    next_arrival = p->arrival_time;
                }
            }
            result_append_gantt(result, -1, "IDLE", current_time, next_arrival);
            current_time = next_arrival;
            continue;
        }

        Process *p = &result->processes[idx];
        if (p->start_time < 0) p->start_time = current_time;

        result_append_gantt(result, p->pid, p->name, current_time, current_time + 1);
        current_time++;
        p->remaining_time--;

        if (p->remaining_time == 0) {
            p->completion_time = current_time;
            p->is_completed    = true;
            completed++;
        }
    }
    result_finalize(result);
}
