#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

const char *task_kind_name(TaskKind k)
{
    switch (k) {
    case KIND_CPU_BOUND:   return "CPU";
    case KIND_IO_BOUND:    return "IO";
    case KIND_INTERACTIVE: return "INT";
    case KIND_BATCH:       return "BAT";
    case KIND_REALTIME:    return "RT";
    }
    return "?";
}

void sim_init(Simulator *sim, Scheduler *sched)
{
    memset(sim, 0, sizeof(*sim));
    sim->sched = sched;
    if (sched && sched->init) sched->init(sched, sim);
}

void sim_add(Simulator *sim, Task *t)
{
    if (sim->n_tasks >= MAX_TASKS) return;
    sim->tasks[sim->n_tasks++] = t;
}

void sim_reset_tasks(Simulator *sim)
{
    for (int i = 0; i < sim->n_tasks; ++i) {
        Task *t = sim->tasks[i];
        t->state             = TASK_NEW;
        t->cur_burst_idx     = 0;
        t->cur_burst_remain  = t->cpu_burst[0];
        t->io_remain         = 0;
        t->total_cpu_done    = 0;
        t->rt_job_index      = 0;
        t->rt_current_release  = t->arrival_time;
        t->rt_current_deadline = t->arrival_time + (t->kind == KIND_REALTIME ? t->deadline_offset : 0);
        t->rt_jobs_completed = 0;
        t->rt_jobs_missed    = 0;
        t->sched_priv        = NULL;
        t->start_time        = -1;
        t->completion_time   = -1;
        t->ready_enter_time  = -1;
        t->total_wait_time   = 0;
        t->response_time     = -1;
        t->context_switches  = 0;
    }
    sim->cur_time = 0;
    sim->running  = NULL;
    sim->total_idle_ticks = 0;
    sim->total_run_ticks  = 0;
    sim->total_context_switches = 0;
    sim->total_rt_jobs = 0; sim->total_rt_missed = 0;
}

void sim_destroy(Simulator *sim)
{
    if (sim->sched && sim->sched->destroy) sim->sched->destroy(sim->sched);
}

static void to_ready(Simulator *sim, Task *t)
{
    t->state = TASK_READY;
    t->ready_enter_time = sim->cur_time;
    if (sim->sched->on_arrive) sim->sched->on_arrive(sim->sched, sim, t);
}

void sim_run(Simulator *sim, int max_time)
{
    while (1) {
        for (int i = 0; i < sim->n_tasks; ++i) {
            Task *t = sim->tasks[i];
            if (t->state == TASK_NEW && t->arrival_time <= sim->cur_time) {
                to_ready(sim, t);
            }
        }

        for (int i = 0; i < sim->n_tasks; ++i) {
            Task *t = sim->tasks[i];
            if (t->state == TASK_BLOCKED) {
                t->io_remain--;
                if (t->io_remain <= 0) {
                    t->cur_burst_idx++;
                    if (t->cur_burst_idx < t->n_bursts) {
                        t->cur_burst_remain = t->cpu_burst[t->cur_burst_idx];
                        to_ready(sim, t);
                    } else {
                        t->state = TASK_DONE;
                        t->completion_time = sim->cur_time;
                    }
                }
            }
        }

        if (sim->running && sim->running->state == TASK_RUNNING) {
            Task *cand = sim->sched->pick_next(sim->sched, sim);
            if (cand && cand != sim->running) {
                Task *cur = sim->running;
                cur->state = TASK_READY;
                cur->ready_enter_time = sim->cur_time;
                sim->sched->on_arrive(sim->sched, sim, cur);
                cand->state = TASK_RUNNING;
                cand->context_switches++;
                sim->total_context_switches++;
                if (cand->start_time < 0) {
                    cand->start_time    = sim->cur_time;
                    cand->response_time = sim->cur_time - cand->arrival_time;
                    if (cand->response_time < 0) cand->response_time = 0;
                }
                sim->running = cand;
            }
        } else if (!sim->running) {
            Task *cand = sim->sched->pick_next(sim->sched, sim);
            if (cand) {
                cand->state = TASK_RUNNING;
                cand->context_switches++;
                sim->total_context_switches++;
                if (cand->start_time < 0) {
                    cand->start_time    = sim->cur_time;
                    cand->response_time = sim->cur_time - cand->arrival_time;
                    if (cand->response_time < 0) cand->response_time = 0;
                }
                sim->running = cand;
            }
        }

        for (int i = 0; i < sim->n_tasks; ++i) {
            Task *t = sim->tasks[i];
            if (t->state == TASK_READY) t->total_wait_time++;
        }

        if (sim->running) {
            sim->total_run_ticks++;
            sim->running->cur_burst_remain--;
            sim->running->total_cpu_done++;
            if (sim->running->cur_burst_remain == 0) {
                Task *t = sim->running;
                if (t->cur_burst_idx + 1 < t->n_bursts) {
                    t->io_remain = t->io_burst[t->cur_burst_idx];
                    t->state     = TASK_BLOCKED;
                    sim->running = NULL;
                } else {
                    if (t->kind == KIND_REALTIME) {
                        t->rt_jobs_completed++;
                        sim->total_rt_jobs++;
                        if (sim->cur_time + 1 > t->rt_current_deadline) {
                            t->rt_jobs_missed++;
                            sim->total_rt_missed++;
                        }
                        if (t->rt_job_index < t->job_count) {
                            int next_release = t->rt_current_release + t->period;
                            if (next_release <= sim->cur_time + 1) next_release = sim->cur_time + 1;
                            t->state = TASK_NEW;
                            t->arrival_time = next_release;
                            t->rt_current_release  = next_release;
                            t->rt_current_deadline = next_release + t->deadline_offset;
                            t->rt_job_index++;
                            t->cur_burst_idx = 0;
                            t->cur_burst_remain = t->cpu_burst[0];
                        } else {
                            t->state = TASK_DONE;
                            t->completion_time = sim->cur_time + 1;
                        }
                    } else {
                        t->state = TASK_DONE;
                        t->completion_time = sim->cur_time + 1;
                    }
                    sim->running = NULL;
                }
            }
        } else {
            sim->total_idle_ticks++;
        }

        if (sim->sched->on_tick) sim->sched->on_tick(sim->sched, sim);

        sim->cur_time++;

        bool any_alive = false;
        for (int i = 0; i < sim->n_tasks; ++i) {
            if (sim->tasks[i]->state != TASK_DONE) { any_alive = true; break; }
        }
        if (!any_alive) break;
        if (max_time > 0 && sim->cur_time >= max_time) break;
    }
}

void sim_metrics(const Simulator *sim, Metrics *m)
{
    memset(m, 0, sizeof(*m));
    int n = sim->n_tasks;
    m->n_tasks    = n;
    m->total_time = sim->cur_time;

    double sum_tat = 0, sum_wait = 0, sum_resp = 0;
    int    counted = 0;
    double sum_cpu = 0, sum_cpu_sq = 0;
    for (int i = 0; i < n; ++i) {
        const Task *t = sim->tasks[i];
        if (t->kind == KIND_REALTIME) {
            sum_cpu    += t->total_cpu_done;
            sum_cpu_sq += (double)t->total_cpu_done * t->total_cpu_done;
            continue;
        }
        if (t->completion_time < 0) continue;
        sum_tat  += t->completion_time - t->arrival_time;
        sum_wait += t->total_wait_time;
        sum_resp += t->response_time >= 0 ? t->response_time : 0;
        sum_cpu  += t->total_cpu_done;
        sum_cpu_sq += (double)t->total_cpu_done * t->total_cpu_done;
        counted++;
    }
    m->avg_turnaround = counted > 0 ? sum_tat  / counted : 0;
    m->avg_wait       = counted > 0 ? sum_wait / counted : 0;
    m->avg_response   = counted > 0 ? sum_resp / counted : 0;
    m->cpu_util       = sim->cur_time > 0
                       ? (double)sim->total_run_ticks / sim->cur_time : 0;
    m->throughput     = sim->cur_time > 0
                       ? (double)counted / sim->cur_time : 0;
    m->context_switches = sim->total_context_switches;

    m->rt_jobs   = sim->total_rt_jobs;
    m->rt_missed = sim->total_rt_missed;
    m->miss_rate = m->rt_jobs > 0 ? (double)m->rt_missed / m->rt_jobs : 0;

    int contrib = n;
    m->jain_fairness = (sum_cpu_sq > 0 && contrib > 0)
        ? (sum_cpu * sum_cpu) / (contrib * sum_cpu_sq) : 0;
}

void metrics_print(const Metrics *m)
{
    printf("  [%-12s | %-10s] tasks=%d t=%d  TAT=%.2f W=%.2f R=%.2f util=%.1f%% "
           "thr=%.4f cs=%d  rtmiss=%d/%d (%.1f%%)  J=%.3f\n",
           m->algo, m->workload, m->n_tasks, m->total_time,
           m->avg_turnaround, m->avg_wait, m->avg_response,
           m->cpu_util * 100, m->throughput, m->context_switches,
           m->rt_missed, m->rt_jobs, m->miss_rate * 100, m->jain_fairness);
}

void metrics_csv_header(FILE *fp)
{
    fprintf(fp, "algo,workload,n_tasks,total_time,avg_turnaround,avg_wait,avg_response,"
                "cpu_util,throughput,context_switches,rt_jobs,rt_missed,miss_rate,jain\n");
}

void metrics_csv_row(FILE *fp, const Metrics *m)
{
    fprintf(fp, "%s,%s,%d,%d,%.4f,%.4f,%.4f,%.4f,%.6f,%d,%d,%d,%.4f,%.4f\n",
            m->algo, m->workload, m->n_tasks, m->total_time,
            m->avg_turnaround, m->avg_wait, m->avg_response,
            m->cpu_util, m->throughput, m->context_switches,
            m->rt_jobs, m->rt_missed, m->miss_rate, m->jain_fairness);
}
