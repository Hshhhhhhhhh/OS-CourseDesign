#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NICE_0_LOAD  1024

typedef struct CFSNode {
    Task   *t;
    double  vruntime;
    struct CFSNode *next;
} CFSNode;

typedef struct {
    CFSNode *head;
    int      size;
    double   min_vruntime;
} CFSPriv;

typedef struct { double vruntime; double weight; } CFSTaskPriv;

static double prio_to_weight(int prio)
{
    if (prio < 0) prio = 0;
    if (prio > 20) prio = 20;
    return NICE_0_LOAD * pow(1.0 / 1.25, prio);
}

static void list_insert_sorted(CFSPriv *p, CFSNode *node)
{
    if (!p->head || p->head->vruntime >= node->vruntime) {
        node->next = p->head; p->head = node;
    } else {
        CFSNode *c = p->head;
        while (c->next && c->next->vruntime < node->vruntime) c = c->next;
        node->next = c->next; c->next = node;
    }
    p->size++;
}

static CFSNode *list_pop_min(CFSPriv *p)
{
    if (!p->head) return NULL;
    CFSNode *n = p->head; p->head = n->next; p->size--;
    return n;
}

static void cfs_init(Scheduler *s, Simulator *sim) { (void)s; (void)sim; }
static void cfs_destroy(Scheduler *s)
{
    CFSPriv *p = (CFSPriv *)s->priv;
    while (p->head) { CFSNode *n = p->head; p->head = n->next; free(n); }
    free(p); free(s);
}

static void cfs_arrive(Scheduler *s, Simulator *sim, Task *t)
{
    (void)sim;
    CFSPriv *p = (CFSPriv *)s->priv;
    if (!t->sched_priv) {
        CFSTaskPriv *tp = (CFSTaskPriv *)calloc(1, sizeof(CFSTaskPriv));
        tp->weight = prio_to_weight(t->priority);
        tp->vruntime = p->min_vruntime;
        t->sched_priv = tp;
    }
    CFSTaskPriv *tp = (CFSTaskPriv *)t->sched_priv;
    if (tp->vruntime < p->min_vruntime) tp->vruntime = p->min_vruntime;

    CFSNode *node = (CFSNode *)malloc(sizeof(CFSNode));
    node->t = t; node->vruntime = tp->vruntime; node->next = NULL;
    list_insert_sorted(p, node);
    if (p->head) p->min_vruntime = p->head->vruntime;
}

static void cfs_yield(Scheduler *s, Simulator *sim, Task *t)
{ (void)s; (void)sim; (void)t; }

static Task *cfs_pick(Scheduler *s, Simulator *sim)
{
    CFSPriv *p = (CFSPriv *)s->priv;
    if (sim->running) {
        CFSTaskPriv *tp = (CFSTaskPriv *)sim->running->sched_priv;
        if (p->head && p->head->vruntime < tp->vruntime) {
            CFSNode *next = list_pop_min(p);
            Task *t = next->t; free(next);
            if (p->head) p->min_vruntime = p->head->vruntime;
            return t;
        }
        return NULL;
    }
    CFSNode *next = list_pop_min(p);
    if (!next) return NULL;
    Task *t = next->t; free(next);
    if (p->head) p->min_vruntime = p->head->vruntime;
    return t;
}

static void cfs_tick(Scheduler *s, Simulator *sim)
{
    CFSPriv *p = (CFSPriv *)s->priv;
    if (sim->running) {
        CFSTaskPriv *tp = (CFSTaskPriv *)sim->running->sched_priv;
        tp->vruntime += NICE_0_LOAD / tp->weight;
    }
    if (p->head && p->head->vruntime < p->min_vruntime) p->min_vruntime = p->head->vruntime;
}

Scheduler *make_cfs(void)
{
    Scheduler *s = (Scheduler *)calloc(1, sizeof(Scheduler));
    snprintf(s->name, sizeof(s->name), "CFS");
    CFSPriv *p = (CFSPriv *)calloc(1, sizeof(CFSPriv));
    s->priv = p;
    s->init = cfs_init; s->destroy = cfs_destroy;
    s->on_arrive = cfs_arrive; s->on_yield = cfs_yield;
    s->pick_next = cfs_pick; s->on_tick = cfs_tick;
    return s;
}
