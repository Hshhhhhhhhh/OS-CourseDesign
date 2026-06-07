#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MLFQ_MAX_LEVELS 8

typedef struct QN { Task *t; struct QN *next; } QN;
typedef struct { QN *head, *tail; int size; } Q;

static void q_push(Q *q, Task *t) {
    QN *n = malloc(sizeof(QN)); n->t = t; n->next = NULL;
    if (q->tail) q->tail->next = n; else q->head = n;
    q->tail = n; q->size++;
}
static Task *q_pop(Q *q) {
    if (!q->head) return NULL;
    QN *n = q->head; q->head = n->next; if (!q->head) q->tail = NULL;
    Task *t = n->t; free(n); q->size--; return t;
}
static int q_empty(Q *q) { return q->size == 0; }

typedef struct {
    int n_levels;
    int boost_period;
    int quantum_per_level[MLFQ_MAX_LEVELS];
    Q   queues[MLFQ_MAX_LEVELS];
    int last_boost_time;
    int used;
    int cur_level;
} MLFQPriv;

static int task_level(Task *t) { return t->sched_priv ? *(int*)t->sched_priv : 0; }
static void task_set_level(Task *t, int lvl)
{
    if (!t->sched_priv) t->sched_priv = calloc(1, sizeof(int));
    *(int*)t->sched_priv = lvl;
}

static void mlfq_init(Scheduler *s, Simulator *sim) { (void)s; (void)sim; }
static void mlfq_destroy(Scheduler *s)
{
    MLFQPriv *p = (MLFQPriv *)s->priv;
    for (int i = 0; i < p->n_levels; ++i)
        while (!q_empty(&p->queues[i])) (void)q_pop(&p->queues[i]);
    free(p); free(s);
}

static void mlfq_arrive(Scheduler *s, Simulator *sim, Task *t)
{
    (void)sim;
    MLFQPriv *p = (MLFQPriv *)s->priv;
    if (!t->sched_priv) task_set_level(t, 0);
    int lvl = task_level(t);
    if (lvl < 0 || lvl >= p->n_levels) lvl = 0;
    q_push(&p->queues[lvl], t);
}

static void mlfq_yield(Scheduler *s, Simulator *sim, Task *t)
{
    (void)s; (void)sim; (void)t;
}

static Task *mlfq_pick(Scheduler *s, Simulator *sim)
{
    MLFQPriv *p = (MLFQPriv *)s->priv;

    if (sim->running) {
        int  lvl = p->cur_level;
        bool higher = false;
        for (int i = 0; i < lvl; ++i)
            if (!q_empty(&p->queues[i])) { higher = true; break; }
        bool quantum_used = (p->used >= p->quantum_per_level[lvl]);

        if (!higher && !quantum_used) return NULL;

        int back_level = lvl;
        if (quantum_used && lvl + 1 < p->n_levels) back_level = lvl + 1;
        task_set_level(sim->running, back_level);

        for (int i = 0; i < p->n_levels; ++i) {
            if (!q_empty(&p->queues[i])) {
                Task *t = q_pop(&p->queues[i]);
                p->cur_level = i;
                p->used = 0;
                return t;
            }
        }
        return NULL;
    }

    for (int i = 0; i < p->n_levels; ++i) {
        if (!q_empty(&p->queues[i])) {
            Task *t = q_pop(&p->queues[i]);
            p->cur_level = i;
            p->used = 0;
            return t;
        }
    }
    return NULL;
}

static void mlfq_tick(Scheduler *s, Simulator *sim)
{
    MLFQPriv *p = (MLFQPriv *)s->priv;
    if (sim->running) p->used++;
    else              p->used = 0;

    if (p->boost_period > 0 &&
        sim->cur_time - p->last_boost_time >= p->boost_period) {
        for (int i = 1; i < p->n_levels; ++i) {
            while (!q_empty(&p->queues[i])) {
                Task *t = q_pop(&p->queues[i]);
                task_set_level(t, 0);
                q_push(&p->queues[0], t);
            }
        }
        if (sim->running) {
            task_set_level(sim->running, 0);
            p->cur_level = 0;
        }
        p->last_boost_time = sim->cur_time;
    }
}

Scheduler *make_mlfq(int n_levels, int boost_period)
{
    if (n_levels < 2) n_levels = 2;
    if (n_levels > MLFQ_MAX_LEVELS) n_levels = MLFQ_MAX_LEVELS;

    Scheduler *s = (Scheduler *)calloc(1, sizeof(Scheduler));
    snprintf(s->name, sizeof(s->name), "MLFQ(L=%d,B=%d)", n_levels, boost_period);

    MLFQPriv *p = (MLFQPriv *)calloc(1, sizeof(MLFQPriv));
    p->n_levels = n_levels;
    p->boost_period = boost_period;
    int q = 1;
    for (int i = 0; i < n_levels; ++i) { p->quantum_per_level[i] = q; q *= 2; }
    s->priv = p;

    s->init = mlfq_init; s->destroy = mlfq_destroy;
    s->on_arrive = mlfq_arrive; s->on_yield = mlfq_yield;
    s->pick_next = mlfq_pick; s->on_tick = mlfq_tick;
    return s;
}
