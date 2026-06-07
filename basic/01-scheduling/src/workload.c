#include "scheduler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int load_demo_workload(Process *procs, int max_n)
{
    static const struct {
        int pid; const char *name; int arrival; int burst; int priority;
    } demo[] = {
        {1, "P1", 0,  7, 3},
        {2, "P2", 2,  4, 1},
        {3, "P3", 4,  1, 4},
        {4, "P4", 5,  4, 2},
        {5, "P5", 6,  3, 5},
    };
    int n = (int)(sizeof(demo) / sizeof(demo[0]));
    if (n > max_n) n = max_n;

    for (int i = 0; i < n; ++i) {
        Process *p = &procs[i];
        memset(p, 0, sizeof(*p));
        p->pid = demo[i].pid;
        strncpy(p->name, demo[i].name, MAX_NAME_LEN - 1);
        p->arrival_time   = demo[i].arrival;
        p->burst_time     = demo[i].burst;
        p->priority       = demo[i].priority;
        p->remaining_time = demo[i].burst;
        p->start_time     = -1;
    }
    return n;
}

int load_workload_interactive(Process *procs, int max_n)
{
    int n = 0;
    printf("请输入进程数(1~%d): ", max_n);
    if (scanf("%d", &n) != 1 || n <= 0 || n > max_n) {
        fprintf(stderr, "进程数无效\n");
        return 0;
    }

    printf("请按格式输入每个进程的信息: <名称> <到达时间> <服务时间> <优先级>\n");
    printf("(优先级数值越小优先级越高)\n");

    for (int i = 0; i < n; ++i) {
        Process *p = &procs[i];
        memset(p, 0, sizeof(*p));
        p->pid = i + 1;
        printf("进程 %d: ", i + 1);
        if (scanf("%15s %d %d %d",
                  p->name, &p->arrival_time, &p->burst_time, &p->priority) != 4) {
            fprintf(stderr, "输入格式错误\n");
            return 0;
        }
        if (p->burst_time <= 0) {
            fprintf(stderr, "服务时间必须为正\n");
            return 0;
        }
        p->remaining_time = p->burst_time;
        p->start_time     = -1;
    }
    return n;
}

int load_workload_from_file(const char *path, Process *procs, int max_n)
{
    FILE *fp = fopen(path, "r");
    if (!fp) {
        perror(path);
        return 0;
    }
    char line[256];
    int  n = 0;
    while (fgets(line, sizeof(line), fp) && n < max_n) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\0') continue;

        Process *p = &procs[n];
        memset(p, 0, sizeof(*p));
        if (sscanf(line, "%d %15s %d %d %d",
                   &p->pid, p->name,
                   &p->arrival_time, &p->burst_time, &p->priority) != 5) {
            continue;
        }
        p->remaining_time = p->burst_time;
        p->start_time     = -1;
        n++;
    }
    fclose(fp);
    return n;
}
