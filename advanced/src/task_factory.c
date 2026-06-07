#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Task *new_task(int id, int arrival, int prio, TaskKind kind, const char *prefix)
{
    Task *t = (Task *)calloc(1, sizeof(Task));
    t->id = id;
    snprintf(t->name, sizeof(t->name), "%s%d", prefix, id);
    t->arrival_time = arrival;
    t->priority     = prio;
    t->kind         = kind;
    t->state        = TASK_NEW;
    t->start_time = -1; t->completion_time = -1;
    t->ready_enter_time = -1; t->response_time = -1;
    return t;
}

static void finalize(Task *t)
{
    int sum = 0;
    for (int i = 0; i < t->n_bursts; ++i) sum += t->cpu_burst[i];
    t->total_cpu_need = sum;
    t->cur_burst_idx = 0;
    t->cur_burst_remain = t->cpu_burst[0];
}

Task *task_create_cpu_bound(int id, int arrival, int priority, int total_cpu)
{
    Task *t = new_task(id, arrival, priority, KIND_CPU_BOUND, "C");
    t->n_bursts = 1;
    t->cpu_burst[0] = total_cpu;
    finalize(t);
    return t;
}

Task *task_create_io_bound(int id, int arrival, int priority, int n_bursts,
                           int cpu_each, int io_each)
{
    Task *t = new_task(id, arrival, priority, KIND_IO_BOUND, "I");
    if (n_bursts > MAX_BURSTS) n_bursts = MAX_BURSTS;
    t->n_bursts = n_bursts;
    for (int i = 0; i < n_bursts; ++i) t->cpu_burst[i] = cpu_each;
    for (int i = 0; i < n_bursts - 1; ++i) t->io_burst[i] = io_each;
    finalize(t);
    return t;
}

Task *task_create_interactive(int id, int arrival, int priority, int n_bursts)
{
    Task *t = new_task(id, arrival, priority, KIND_INTERACTIVE, "X");
    if (n_bursts > MAX_BURSTS) n_bursts = MAX_BURSTS;
    t->n_bursts = n_bursts;
    for (int i = 0; i < n_bursts; ++i) t->cpu_burst[i] = 1 + (rand() % 3);
    for (int i = 0; i < n_bursts - 1; ++i) t->io_burst[i] = 3 + (rand() % 5);
    finalize(t);
    return t;
}

Task *task_create_batch(int id, int arrival, int priority, int total_cpu)
{
    Task *t = new_task(id, arrival, priority, KIND_BATCH, "B");
    t->n_bursts = 1;
    t->cpu_burst[0] = total_cpu;
    finalize(t);
    return t;
}

Task *task_create_realtime(int id, int arrival, int period, int deadline_offset,
                           int wcet, int n_jobs)
{
    Task *t = new_task(id, arrival, 0, KIND_REALTIME, "R");
    t->period          = period;
    t->deadline_offset = deadline_offset;
    t->job_count       = n_jobs;
    t->n_bursts        = 1;
    t->cpu_burst[0]    = wcet;
    finalize(t);
    t->rt_current_release  = arrival;
    t->rt_current_deadline = arrival + deadline_offset;
    return t;
}
