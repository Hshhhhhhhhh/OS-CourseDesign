#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void add_all(Simulator *sim, Task **arr, int n)
{
    for (int i = 0; i < n; ++i) sim_add(sim, arr[i]);
}

int wl_cpu_heavy(Simulator *sim, int n_tasks)
{
    Task *arr[MAX_TASKS]; int idx = 0;
    for (int i = 0; i < n_tasks; ++i) {
        int arr_t = (i % 3) * 5;
        int prio  = i % 3;
        int total = 20 + (rand() % 40);
        arr[idx++] = task_create_cpu_bound(i + 1, arr_t, prio, total);
    }
    add_all(sim, arr, idx);
    return idx;
}

int wl_io_heavy(Simulator *sim, int n_tasks)
{
    Task *arr[MAX_TASKS]; int idx = 0;
    for (int i = 0; i < n_tasks; ++i) {
        int arr_t = (i % 4) * 3;
        int prio  = i % 3;
        int n_b = 4 + (rand() % 4);
        int cpu_e = 1 + (rand() % 3);
        int io_e  = 4 + (rand() % 6);
        arr[idx++] = task_create_io_bound(i + 1, arr_t, prio, n_b, cpu_e, io_e);
    }
    add_all(sim, arr, idx);
    return idx;
}

int wl_mixed(Simulator *sim, int n_tasks)
{
    Task *arr[MAX_TASKS]; int idx = 0;
    for (int i = 0; i < n_tasks; ++i) {
        int kind = i % 4;
        int arr_t = (i % 5) * 4;
        int prio  = i % 3;
        if (kind == 0)
            arr[idx++] = task_create_cpu_bound(i + 1, arr_t, prio, 15 + rand() % 30);
        else if (kind == 1)
            arr[idx++] = task_create_io_bound(i + 1, arr_t, prio, 3 + rand() % 4, 1 + rand() % 3, 3 + rand() % 5);
        else if (kind == 2)
            arr[idx++] = task_create_interactive(i + 1, arr_t, prio, 4 + rand() % 4);
        else
            arr[idx++] = task_create_batch(i + 1, arr_t, prio, 30 + rand() % 30);
    }
    add_all(sim, arr, idx);
    return idx;
}

int wl_realtime(Simulator *sim, int n_tasks)
{
    Task *arr[MAX_TASKS]; int idx = 0;
    int n_rt = n_tasks / 2;
    for (int i = 0; i < n_rt; ++i) {
        int period   = 10 + (rand() % 20);
        int wcet     = 1 + (rand() % (period / 4 + 1));
        int deadline = period;
        int n_jobs   = 5 + (rand() % 6);
        arr[idx++] = task_create_realtime(i + 1, 0, period, deadline, wcet, n_jobs);
    }
    for (int i = n_rt; i < n_tasks; ++i) {
        int kind = i % 3;
        int arr_t = (i % 5) * 4;
        if (kind == 0)
            arr[idx++] = task_create_cpu_bound(i + 1, arr_t, 1, 10 + rand() % 20);
        else if (kind == 1)
            arr[idx++] = task_create_io_bound(i + 1, arr_t, 1, 3, 2, 4);
        else
            arr[idx++] = task_create_interactive(i + 1, arr_t, 1, 3);
    }
    add_all(sim, arr, idx);
    return idx;
}

int workload_gen(Simulator *sim, const char *name, int n_tasks)
{
    if (!strcmp(name, "cpu_heavy")) return wl_cpu_heavy(sim, n_tasks);
    if (!strcmp(name, "io_heavy"))  return wl_io_heavy (sim, n_tasks);
    if (!strcmp(name, "mixed"))     return wl_mixed    (sim, n_tasks);
    if (!strcmp(name, "realtime"))  return wl_realtime (sim, n_tasks);
    fprintf(stderr, "未知 workload: %s\n", name);
    return 0;
}
