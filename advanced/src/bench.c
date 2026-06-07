#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern int workload_gen(Simulator *sim, const char *name, int n_tasks);

typedef Scheduler *(*SchedFactory)(void);
static Scheduler *make_rr_q4(void)  { return make_rr(4); }
static Scheduler *make_mlfq_default(void) { return make_mlfq(4, 50); }

static const struct { const char *name; SchedFactory make; } SCHEDS[] = {
    {"FCFS", make_fcfs},
    {"RR",   make_rr_q4},
    {"MLFQ", make_mlfq_default},
    {"CFS",  make_cfs},
    {"EDF",  make_edf},
};
static const int N_SCHEDS = sizeof(SCHEDS) / sizeof(SCHEDS[0]);

static const char *WORKLOADS[] = { "cpu_heavy", "io_heavy", "mixed", "realtime" };
static const int   N_WORKLOADS = 4;

static void free_tasks(Simulator *sim)
{
    for (int i = 0; i < sim->n_tasks; ++i) {
        Task *t = sim->tasks[i];
        if (t->sched_priv) { free(t->sched_priv); t->sched_priv = NULL; }
        free(t);
        sim->tasks[i] = NULL;
    }
    sim->n_tasks = 0;
}

static void copy_tasks(Task **dst, int *n_dst, Task **src, int n_src)
{
    *n_dst = n_src;
    for (int i = 0; i < n_src; ++i) {
        Task *t = (Task *)malloc(sizeof(Task));
        memcpy(t, src[i], sizeof(Task));
        t->sched_priv = NULL;
        dst[i] = t;
    }
}

int main(int argc, char *argv[])
{
    const char *csv_path = "results/results.csv";
    int   seed = 42;
    int   n_tasks = 16;
    int   max_time = 0;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--csv") && i + 1 < argc)  csv_path = argv[++i];
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--n") && i + 1 < argc) n_tasks = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--maxtime") && i + 1 < argc) max_time = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--help")) {
            printf("用法: %s [--csv PATH] [--seed N] [--n TASKS] [--maxtime T]\n", argv[0]);
            return 0;
        }
    }
    srand((unsigned)seed);

    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║       调度算法性能评估框架 (扩展部分)                            ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf("  随机种子=%d, 每负载任务数=%d\n", seed, n_tasks);

    FILE *fp = fopen(csv_path, "w");
    if (!fp) { perror(csv_path); return 1; }
    metrics_csv_header(fp);

    for (int w = 0; w < N_WORKLOADS; ++w) {
        printf("\n──── 负载: %s ────\n", WORKLOADS[w]);
        Simulator tmp;
        Scheduler *dummy = make_fcfs();
        sim_init(&tmp, dummy);
        srand((unsigned)seed);
        int n = workload_gen(&tmp, WORKLOADS[w], n_tasks);
        Task *templ[MAX_TASKS]; int tn;
        copy_tasks(templ, &tn, tmp.tasks, n);
        free_tasks(&tmp); sim_destroy(&tmp);

        for (int s = 0; s < N_SCHEDS; ++s) {
            Simulator sim;
            Scheduler *sched = SCHEDS[s].make();
            sim_init(&sim, sched);
            Task *copies[MAX_TASKS]; int cn;
            copy_tasks(copies, &cn, templ, tn);
            for (int i = 0; i < cn; ++i) sim_add(&sim, copies[i]);

            int safety_max = max_time > 0 ? max_time : 100000;
            sim_run(&sim, safety_max);

            Metrics m;
            sim_metrics(&sim, &m);
            snprintf(m.algo, sizeof(m.algo), "%s", SCHEDS[s].name);
            snprintf(m.workload, sizeof(m.workload), "%s", WORKLOADS[w]);
            metrics_print(&m);
            metrics_csv_row(fp, &m);

            free_tasks(&sim);
            sim_destroy(&sim);
        }
        for (int i = 0; i < tn; ++i) free(templ[i]);
    }

    fclose(fp);
    printf("\n[OK] 结果已保存到 %s\n", csv_path);
    printf("    可执行: python3 plots/plot_results.py %s\n", csv_path);
    return 0;
}
