#include "scheduler.h"

#include <stdio.h>
#include <string.h>

void result_append_gantt(SchedResult *r, int pid, const char *name, int start, int end)
{
    if (start >= end) return;

    if (r->n_gantt > 0) {
        GanttSegment *last = &r->gantt[r->n_gantt - 1];
        if (last->pid == pid && last->end == start) {
            last->end = end;
            return;
        }
    }

    if (r->n_gantt >= MAX_GANTT_SEGS) return;

    GanttSegment *seg = &r->gantt[r->n_gantt++];
    seg->pid   = pid;
    seg->start = start;
    seg->end   = end;
    if (name) {
        strncpy(seg->name, name, MAX_NAME_LEN - 1);
        seg->name[MAX_NAME_LEN - 1] = '\0';
    } else {
        snprintf(seg->name, MAX_NAME_LEN, "IDLE");
    }
}

void result_finalize(SchedResult *r)
{
    double sum_wt = 0, sum_tat = 0, sum_rt = 0;
    int    busy_time = 0;
    int    earliest_arrival = r->n_processes > 0 ? r->processes[0].arrival_time : 0;
    int    last_completion  = 0;

    for (int i = 0; i < r->n_processes; ++i) {
        Process *p = &r->processes[i];
        p->turnaround_time = p->completion_time - p->arrival_time;
        p->waiting_time    = p->turnaround_time - p->burst_time;
        if (p->start_time >= 0) {
            p->response_time = p->start_time - p->arrival_time;
        } else {
            p->response_time = 0;
        }
        sum_wt  += p->waiting_time;
        sum_tat += p->turnaround_time;
        sum_rt  += p->response_time;

        if (p->arrival_time < earliest_arrival) earliest_arrival = p->arrival_time;
        if (p->completion_time > last_completion) last_completion = p->completion_time;
    }

    for (int i = 0; i < r->n_gantt; ++i) {
        if (r->gantt[i].pid != -1) {
            busy_time += r->gantt[i].end - r->gantt[i].start;
        }
    }

    int n = r->n_processes;
    r->avg_waiting_time    = n > 0 ? sum_wt  / n : 0;
    r->avg_turnaround_time = n > 0 ? sum_tat / n : 0;
    r->avg_response_time   = n > 0 ? sum_rt  / n : 0;

    int total = last_completion - earliest_arrival;
    r->total_time      = total;
    r->cpu_utilization = total > 0 ? (double)busy_time / total : 0;
    r->throughput      = total > 0 ? (double)n / total : 0;

    int cs = 0;
    for (int i = 1; i < r->n_gantt; ++i) {
        if (r->gantt[i].pid != r->gantt[i-1].pid) cs++;
    }
    r->context_switches = cs;
}

static void print_process_table(const SchedResult *r)
{
    printf("\n┌─────┬──────────┬────────┬────────┬──────┬────────┬──────┬──────┬──────┐\n");
    printf("│ PID │ 名称     │ 到达   │ 服务   │ 优先 │ 完成   │ 周转 │ 等待 │ 响应 │\n");
    printf("├─────┼──────────┼────────┼────────┼──────┼────────┼──────┼──────┼──────┤\n");
    for (int i = 0; i < r->n_processes; ++i) {
        const Process *p = &r->processes[i];
        printf("│ %3d │ %-8s │ %6d │ %6d │ %4d │ %6d │ %4d │ %4d │ %4d │\n",
               p->pid, p->name, p->arrival_time, p->burst_time, p->priority,
               p->completion_time, p->turnaround_time, p->waiting_time, p->response_time);
    }
    printf("└─────┴──────────┴────────┴────────┴──────┴────────┴──────┴──────┴──────┘\n");
}

static void print_gantt_chart(const SchedResult *r)
{
    if (r->n_gantt == 0) return;

    printf("\n甘特图:\n");

    printf(" ");
    for (int i = 0; i < r->n_gantt; ++i) {
        int len = r->gantt[i].end - r->gantt[i].start;
        int width = len < 4 ? 4 : len * 2;
        for (int j = 0; j < width; ++j) putchar('-');
        printf(" ");
    }
    putchar('\n');

    printf("|");
    for (int i = 0; i < r->n_gantt; ++i) {
        const GanttSegment *s = &r->gantt[i];
        int len = s->end - s->start;
        int width = len < 4 ? 4 : len * 2;
        const char *label = (s->pid == -1) ? "IDLE" : s->name;
        int pad_total = width - (int)strlen(label);
        if (pad_total < 0) pad_total = 0;
        int left  = pad_total / 2;
        int right = pad_total - left;
        for (int j = 0; j < left;  ++j) putchar(' ');
        printf("%s", label);
        for (int j = 0; j < right; ++j) putchar(' ');
        printf("|");
    }
    putchar('\n');

    printf(" ");
    for (int i = 0; i < r->n_gantt; ++i) {
        int len = r->gantt[i].end - r->gantt[i].start;
        int width = len < 4 ? 4 : len * 2;
        for (int j = 0; j < width; ++j) putchar('-');
        printf(" ");
    }
    putchar('\n');

    printf("%-2d", r->gantt[0].start);
    for (int i = 0; i < r->n_gantt; ++i) {
        int len = r->gantt[i].end - r->gantt[i].start;
        int width = len < 4 ? 4 : len * 2;
        for (int j = 0; j < width - 1; ++j) putchar(' ');
        printf("%-3d", r->gantt[i].end);
    }
    putchar('\n');
}

void result_print(const SchedResult *r)
{
    printf("\n══════════════════════════════════════════════════════════════════════\n");
    printf("  算法: %s\n", r->algorithm_name);
    printf("══════════════════════════════════════════════════════════════════════\n");

    print_process_table(r);
    print_gantt_chart(r);

    printf("\n统计摘要:\n");
    printf("  总耗时         : %d\n",    r->total_time);
    printf("  CPU 利用率     : %.2f%%\n", r->cpu_utilization * 100);
    printf("  吞吐量         : %.4f 进程/单位时间\n", r->throughput);
    printf("  上下文切换次数 : %d\n",    r->context_switches);
    printf("  平均周转时间   : %.2f\n",   r->avg_turnaround_time);
    printf("  平均等待时间   : %.2f\n",   r->avg_waiting_time);
    printf("  平均响应时间   : %.2f\n",   r->avg_response_time);
    printf("══════════════════════════════════════════════════════════════════════\n");
}

void result_compare(const SchedResult *results, int n)
{
    printf("\n╔════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                          多算法性能对比                                    ║\n");
    printf("╚════════════════════════════════════════════════════════════════════════════╝\n");
    printf("┌──────────────────────────┬────────┬────────┬────────┬────────┬────────┬──────┐\n");
    printf("│ 算法                     │ 周转   │ 等待   │ 响应   │ 利用率 │ 吞吐量 │ 切换 │\n");
    printf("├──────────────────────────┼────────┼────────┼────────┼────────┼────────┼──────┤\n");
    for (int i = 0; i < n; ++i) {
        const SchedResult *r = &results[i];
        printf("│ %-24s │ %6.2f │ %6.2f │ %6.2f │ %5.1f%% │ %6.4f │ %4d │\n",
               r->algorithm_name,
               r->avg_turnaround_time,
               r->avg_waiting_time,
               r->avg_response_time,
               r->cpu_utilization * 100,
               r->throughput,
               r->context_switches);
    }
    printf("└──────────────────────────┴────────┴────────┴────────┴────────┴────────┴──────┘\n\n");

    if (n <= 0) return;
    int best_tat = 0, best_wt = 0, best_rt = 0;
    for (int i = 1; i < n; ++i) {
        if (results[i].avg_turnaround_time < results[best_tat].avg_turnaround_time) best_tat = i;
        if (results[i].avg_waiting_time    < results[best_wt ].avg_waiting_time)    best_wt  = i;
        if (results[i].avg_response_time   < results[best_rt ].avg_response_time)   best_rt  = i;
    }
    printf("最优分析:\n");
    printf("  最低平均周转时间 → %s (%.2f)\n",
           results[best_tat].algorithm_name, results[best_tat].avg_turnaround_time);
    printf("  最低平均等待时间 → %s (%.2f)\n",
           results[best_wt].algorithm_name,  results[best_wt].avg_waiting_time);
    printf("  最低平均响应时间 → %s (%.2f)\n\n",
           results[best_rt].algorithm_name,  results[best_rt].avg_response_time);
}
