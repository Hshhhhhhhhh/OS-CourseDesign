#include "scheduler.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define RR_QSIZE 4096

typedef struct {
    int data[RR_QSIZE];
    int head, tail, size;
} IntQueue;

static void q_init(IntQueue *q)               { q->head = q->tail = q->size = 0; }
static int  q_empty(const IntQueue *q)        { return q->size == 0; }
static void q_push(IntQueue *q, int v)        { q->data[q->tail++] = v; if (q->tail == RR_QSIZE) q->tail = 0; q->size++; }
static int  q_pop(IntQueue *q)                { int v = q->data[q->head++]; if (q->head == RR_QSIZE) q->head = 0; q->size--; return v; }

void sched_rr(const Process *procs, int n, int quantum, SchedResult *result)
{
    memset(result, 0, sizeof(*result));
    snprintf(result->algorithm_name, sizeof(result->algorithm_name),
             "RR (q=%d)", quantum);

    memcpy(result->processes, procs, sizeof(Process) * n);
    result->n_processes = n;

    int *enqueued = (int *)calloc(n, sizeof(int));

    IntQueue q; q_init(&q);
    int current_time = 0;
    int completed    = 0;

    int earliest = result->processes[0].arrival_time;
    for (int i = 1; i < n; ++i) {
        if (result->processes[i].arrival_time < earliest) {
            earliest = result->processes[i].arrival_time;
        }
    }
    if (current_time < earliest) {
        result_append_gantt(result, -1, "IDLE", current_time, earliest);
        current_time = earliest;
    }

    for (int i = 0; i < n; ++i) {
        if (result->processes[i].arrival_time <= current_time) {
            q_push(&q, i);
            enqueued[i] = 1;
        }
    }

    while (completed < n) {
        if (q_empty(&q)) {
            int next_arrival = -1;
            for (int i = 0; i < n; ++i) {
                if (!enqueued[i] && !result->processes[i].is_completed) {
                    if (next_arrival == -1 || result->processes[i].arrival_time < next_arrival) {
                        next_arrival = result->processes[i].arrival_time;
                    }
                }
            }
            if (next_arrival < 0) break;
            result_append_gantt(result, -1, "IDLE", current_time, next_arrival);
            current_time = next_arrival;
            for (int i = 0; i < n; ++i) {
                if (!enqueued[i] && result->processes[i].arrival_time <= current_time) {
                    q_push(&q, i);
                    enqueued[i] = 1;
                }
            }
            continue;
        }

        int idx = q_pop(&q);
        Process *p = &result->processes[idx];

        if (p->start_time < 0) p->start_time = current_time;

        int run = p->remaining_time < quantum ? p->remaining_time : quantum;
        result_append_gantt(result, p->pid, p->name, current_time, current_time + run);
        current_time      += run;
        p->remaining_time -= run;

        for (int i = 0; i < n; ++i) {
            if (!enqueued[i] && result->processes[i].arrival_time <= current_time) {
                q_push(&q, i);
                enqueued[i] = 1;
            }
        }

        if (p->remaining_time == 0) {
            p->completion_time = current_time;
            p->is_completed    = true;
            completed++;
        } else {
            q_push(&q, idx);
        }
    }

    free(enqueued);
    result_finalize(result);
}
