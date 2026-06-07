#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_PROCESSES   128
#define MAX_GANTT_SEGS  4096
#define MAX_NAME_LEN    16

typedef struct {
    int  pid;
    char name[MAX_NAME_LEN];
    int  arrival_time;
    int  burst_time;
    int  priority;

    int  remaining_time;
    int  start_time;
    int  completion_time;
    int  waiting_time;
    int  turnaround_time;
    int  response_time;
    bool is_completed;
} Process;

typedef struct {
    int  pid;
    char name[MAX_NAME_LEN];
    int  start;
    int  end;
} GanttSegment;

typedef struct {
    char         algorithm_name[32];
    Process      processes[MAX_PROCESSES];
    int          n_processes;
    GanttSegment gantt[MAX_GANTT_SEGS];
    int          n_gantt;
    int          total_time;
    int          context_switches;

    double avg_waiting_time;
    double avg_turnaround_time;
    double avg_response_time;
    double cpu_utilization;
    double throughput;
} SchedResult;

void sched_fcfs(const Process *procs, int n, SchedResult *result);
void sched_sjf_nonpreemptive(const Process *procs, int n, SchedResult *result);
void sched_sjf_preemptive(const Process *procs, int n, SchedResult *result);
void sched_rr(const Process *procs, int n, int quantum, SchedResult *result);
void sched_priority_nonpreemptive(const Process *procs, int n, SchedResult *result);
void sched_priority_preemptive(const Process *procs, int n, SchedResult *result);

void result_finalize(SchedResult *r);
void result_append_gantt(SchedResult *r, int pid, const char *name, int start, int end);
void result_print(const SchedResult *r);
void result_compare(const SchedResult *results, int n);

int  load_demo_workload(Process *procs, int max_n);
int  load_workload_interactive(Process *procs, int max_n);
int  load_workload_from_file(const char *path, Process *procs, int max_n);

#endif
