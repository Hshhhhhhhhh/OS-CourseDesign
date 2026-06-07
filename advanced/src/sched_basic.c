#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct QNode { Task *t; struct QNode *next; } QNode;
typedef struct { QNode *head, *tail; int size; } Queue;

static void q_push(Queue *q, Task *t)
{
    QNode *n = (QNode *)malloc(sizeof(QNode));
    n->t = t; n->next = NULL;
    if (q->tail) q->tail->next = n; else q->head = n;
    q->tail = n; q->size++;
}
static Task *q_pop(Queue *q)
{
    if (!q->head) return NULL;
    QNode *n = q->head; q->head = n->next; if (!q->head) q->tail = NULL;
    Task *t = n->t; free(n); q->size--;
    return t;
}
__attribute__((unused))
static int q_empty(Queue *q) { return q->size == 0; }

/* ============================== FCFS ============================== */
typedef struct { Queue q; } FCFSPriv;

static void fcfs_init(Scheduler *s, Simulator *sim) { (void)s; (void)sim; }
static void fcfs_destroy(Scheduler *s)
{
    FCFSPriv *p = (FCFSPriv *)s->priv;
    while (p->q.size > 0) (void)q_pop(&p->q);
    free(p); free(s);
}
static void fcfs_arrive(Scheduler *s, Simulator *sim, Task *t)
{
    (void)sim; q_push(&((FCFSPriv*)s->priv)->q, t);
}
static void fcfs_yield(Scheduler *s, Simulator *sim, Task *t)
{
    (void)s; (void)sim; (void)t;
}
static Task *fcfs_pick(Scheduler *s, Simulator *sim)
{
    FCFSPriv *p = (FCFSPriv *)s->priv;
    if (sim->running) return NULL;
    return q_pop(&p->q);
}
static void fcfs_tick(Scheduler *s, Simulator *sim) { (void)s; (void)sim; }

Scheduler *make_fcfs(void)
{
    Scheduler *s = (Scheduler *)calloc(1, sizeof(Scheduler));
    snprintf(s->name, sizeof(s->name), "FCFS");
    s->priv = calloc(1, sizeof(FCFSPriv));
    s->init = fcfs_init; s->destroy = fcfs_destroy;
    s->on_arrive = fcfs_arrive; s->on_yield = fcfs_yield;
    s->pick_next = fcfs_pick; s->on_tick = fcfs_tick;
    return s;
}

/* ============================== RR ============================== */
typedef struct {
    Queue q;
    int   quantum;
    int   used;
} RRPriv;

static void rr_init(Scheduler *s, Simulator *sim) { (void)s; (void)sim; }
static void rr_destroy(Scheduler *s)
{
    RRPriv *p = (RRPriv *)s->priv;
    while (p->q.size > 0) (void)q_pop(&p->q);
    free(p); free(s);
}
static void rr_arrive(Scheduler *s, Simulator *sim, Task *t)
{
    (void)sim; q_push(&((RRPriv*)s->priv)->q, t);
}
static void rr_yield(Scheduler *s, Simulator *sim, Task *t)
{
    (void)s; (void)sim; (void)t;
}
static Task *rr_pick(Scheduler *s, Simulator *sim)
{
    RRPriv *p = (RRPriv *)s->priv;
    if (sim->running) {
        if (p->used >= p->quantum) {
            Task *next = q_pop(&p->q);
            if (next) { p->used = 0; return next; }
            return NULL;
        }
        return NULL;
    }
    Task *t = q_pop(&p->q);
    if (t) p->used = 0;
    return t;
}
static void rr_tick(Scheduler *s, Simulator *sim)
{
    RRPriv *p = (RRPriv *)s->priv;
    if (sim->running) p->used++;
    else              p->used = 0;
}

Scheduler *make_rr(int quantum)
{
    Scheduler *s = (Scheduler *)calloc(1, sizeof(Scheduler));
    snprintf(s->name, sizeof(s->name), "RR(q=%d)", quantum);
    RRPriv *p = (RRPriv *)calloc(1, sizeof(RRPriv));
    p->quantum = quantum;
    s->priv = p;
    s->init = rr_init; s->destroy = rr_destroy;
    s->on_arrive = rr_arrive; s->on_yield = rr_yield;
    s->pick_next = rr_pick; s->on_tick = rr_tick;
    return s;
}
