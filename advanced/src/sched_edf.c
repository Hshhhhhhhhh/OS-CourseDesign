#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef struct EN { Task *t; struct EN *next; } EN;
typedef struct { EN *head; int size; } EList;

static int task_deadline(const Task *t)
{
    if (t->kind == KIND_REALTIME) return t->rt_current_deadline;
    return INT_MAX;
}

static void elist_insert(EList *l, Task *t)
{
    EN *n = (EN *)malloc(sizeof(EN)); n->t = t; n->next = NULL;
    if (!l->head || task_deadline(l->head->t) > task_deadline(t)) {
        n->next = l->head; l->head = n;
    } else {
        EN *c = l->head;
        while (c->next && task_deadline(c->next->t) <= task_deadline(t)) c = c->next;
        n->next = c->next; c->next = n;
    }
    l->size++;
}

static Task *elist_pop_min(EList *l)
{
    if (!l->head) return NULL;
    EN *n = l->head; l->head = n->next; l->size--;
    Task *t = n->t; free(n); return t;
}

typedef struct { EList list; } EDFPriv;

static void edf_init(Scheduler *s, Simulator *sim) { (void)s; (void)sim; }
static void edf_destroy(Scheduler *s)
{
    EDFPriv *p = (EDFPriv *)s->priv;
    while (p->list.head) (void)elist_pop_min(&p->list);
    free(p); free(s);
}

static void edf_arrive(Scheduler *s, Simulator *sim, Task *t)
{ (void)sim; elist_insert(&((EDFPriv*)s->priv)->list, t); }
static void edf_yield(Scheduler *s, Simulator *sim, Task *t)
{ (void)s; (void)sim; (void)t; }

static Task *edf_pick(Scheduler *s, Simulator *sim)
{
    EDFPriv *p = (EDFPriv *)s->priv;
    if (sim->running) {
        if (p->list.head &&
            task_deadline(p->list.head->t) < task_deadline(sim->running)) {
            return elist_pop_min(&p->list);
        }
        return NULL;
    }
    return elist_pop_min(&p->list);
}
static void edf_tick(Scheduler *s, Simulator *sim) { (void)s; (void)sim; }

Scheduler *make_edf(void)
{
    Scheduler *s = (Scheduler *)calloc(1, sizeof(Scheduler));
    snprintf(s->name, sizeof(s->name), "EDF");
    s->priv = calloc(1, sizeof(EDFPriv));
    s->init = edf_init; s->destroy = edf_destroy;
    s->on_arrive = edf_arrive; s->on_yield = edf_yield;
    s->pick_next = edf_pick; s->on_tick = edf_tick;
    return s;
}
