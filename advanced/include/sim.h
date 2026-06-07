#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define MAX_TASKS    1024
#define MAX_BURSTS   32

typedef enum {
    TASK_NEW = 0,
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_DONE,
} TaskState;

typedef enum {
    KIND_CPU_BOUND = 0,
    KIND_IO_BOUND,
    KIND_INTERACTIVE,
    KIND_BATCH,
    KIND_REALTIME,
} TaskKind;

typedef struct {
    int  id;
    char name[16];
    TaskKind kind;
    int  arrival_time;
    int  priority;

    int  cpu_burst[MAX_BURSTS];
    int  io_burst [MAX_BURSTS];
    int  n_bursts;

    int  period;
    int  deadline_offset;
    int  job_count;

    TaskState state;
    int   cur_burst_idx;
    int   cur_burst_remain;
    int   io_remain;
    int   total_cpu_need;
    int   total_cpu_done;

    int   rt_job_index;
    int   rt_current_deadline;
    int   rt_current_release;
    int   rt_jobs_completed;
    int   rt_jobs_missed;

    void *sched_priv;

    int   start_time;
    int   completion_time;
    int   ready_enter_time;
    long  total_wait_time;
    int   response_time;
    int   context_switches;
} Task;

struct Simulator;
typedef struct Simulator Simulator;

typedef struct Scheduler {
    char  name[32];
    void *priv;

    void (*init)      (struct Scheduler *self, Simulator *sim);
    void (*destroy)   (struct Scheduler *self);
    void (*on_arrive) (struct Scheduler *self, Simulator *sim, Task *t);
    void (*on_yield)  (struct Scheduler *self, Simulator *sim, Task *t);
    Task*(*pick_next) (struct Scheduler *self, Simulator *sim);
    void (*on_tick)   (struct Scheduler *self, Simulator *sim);
} Scheduler;

struct Simulator {
    int       cur_time;
    Task     *tasks[MAX_TASKS];
    int       n_tasks;
    Scheduler *sched;

    int total_rt_jobs;
    int total_rt_missed;

    Task *running;
    int   total_idle_ticks;
    int   total_run_ticks;
    int   total_context_switches;
};

typedef struct {
    char algo[32];
    char workload[32];
    int  n_tasks;
    int  total_time;

    double avg_turnaround;
    double avg_wait;
    double avg_response;
    double cpu_util;
    double throughput;
    int    context_switches;

    int    rt_jobs;
    int    rt_missed;
    double miss_rate;

    double jain_fairness;
} Metrics;

void sim_init   (Simulator *sim, Scheduler *sched);
void sim_add    (Simulator *sim, Task *t);
void sim_run    (Simulator *sim, int max_time);
void sim_metrics(const Simulator *sim, Metrics *m);
void sim_reset_tasks(Simulator *sim);
void sim_destroy(Simulator *sim);

Task *task_create_cpu_bound  (int id, int arrival, int priority, int total_cpu);
Task *task_create_io_bound   (int id, int arrival, int priority, int n_bursts, int cpu_each, int io_each);
Task *task_create_interactive(int id, int arrival, int priority, int n_bursts);
Task *task_create_batch      (int id, int arrival, int priority, int total_cpu);
Task *task_create_realtime   (int id, int arrival, int period, int deadline_offset, int wcet, int n_jobs);

Scheduler *make_fcfs    (void);
Scheduler *make_rr      (int quantum);
Scheduler *make_mlfq    (int n_levels, int boost_period);
Scheduler *make_cfs     (void);
Scheduler *make_edf     (void);

void metrics_print     (const Metrics *m);
void metrics_csv_header(FILE *fp);
void metrics_csv_row   (FILE *fp, const Metrics *m);
const char *task_kind_name(TaskKind k);

#endif
