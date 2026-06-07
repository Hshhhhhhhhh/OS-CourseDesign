#include "scheduler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_quantum = 2;

static void print_banner(void)
{
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║          处理机调度算法模拟器 (Scheduling Simulator)            ║\n");
    printf("║            基础部分 (1) · OS 课程设计                            ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
}

static void print_processes(const Process *procs, int n)
{
    printf("\n当前进程集 (%d 个):\n", n);
    printf("  PID  名称   到达  服务  优先级\n");
    for (int i = 0; i < n; ++i) {
        printf("  %3d  %-5s  %4d  %4d  %4d\n",
               procs[i].pid, procs[i].name,
               procs[i].arrival_time, procs[i].burst_time, procs[i].priority);
    }
}

static void run_all_and_compare(const Process *procs, int n)
{
    SchedResult results[6];
    int idx = 0;

    sched_fcfs(procs, n, &results[idx++]);
    result_print(&results[idx - 1]);

    sched_sjf_nonpreemptive(procs, n, &results[idx++]);
    result_print(&results[idx - 1]);

    sched_sjf_preemptive(procs, n, &results[idx++]);
    result_print(&results[idx - 1]);

    sched_rr(procs, n, g_quantum, &results[idx++]);
    result_print(&results[idx - 1]);

    sched_priority_nonpreemptive(procs, n, &results[idx++]);
    result_print(&results[idx - 1]);

    sched_priority_preemptive(procs, n, &results[idx++]);
    result_print(&results[idx - 1]);

    result_compare(results, idx);
}

static void interactive_menu(Process *procs, int *pn)
{
    int n = *pn;
    while (1) {
        printf("\n┌──────────────── 主菜单 ─────────────────┐\n");
        printf("│  1. 加载演示数据集                       │\n");
        printf("│  2. 手动输入进程数据                     │\n");
        printf("│  3. 显示当前进程集                       │\n");
        printf("│  4. 设置 RR 时间片(当前 q=%-2d)           │\n", g_quantum);
        printf("│  5. 运行 FCFS                            │\n");
        printf("│  6. 运行 SJF (非抢占)                    │\n");
        printf("│  7. 运行 SRTF (抢占式 SJF)               │\n");
        printf("│  8. 运行 RR                              │\n");
        printf("│  9. 运行 Priority (非抢占)               │\n");
        printf("│ 10. 运行 Priority (抢占)                 │\n");
        printf("│ 11. 运行所有算法并对比                   │\n");
        printf("│  0. 退出                                 │\n");
        printf("└──────────────────────────────────────────┘\n");
        printf("选择: ");

        int choice;
        if (scanf("%d", &choice) != 1) {
            int c; while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }

        SchedResult result;
        switch (choice) {
        case 0: *pn = n; return;
        case 1:
            n = load_demo_workload(procs, MAX_PROCESSES);
            printf("已加载演示数据 (%d 个进程)\n", n);
            break;
        case 2:
            n = load_workload_interactive(procs, MAX_PROCESSES);
            break;
        case 3:
            if (n > 0) print_processes(procs, n);
            else       printf("当前没有进程数据\n");
            break;
        case 4:
            printf("输入新的时间片(>=1): ");
            { int q; if (scanf("%d", &q) == 1 && q >= 1) g_quantum = q; }
            break;
        case 5:
            if (n == 0) { printf("请先加载进程\n"); break; }
            sched_fcfs(procs, n, &result); result_print(&result); break;
        case 6:
            if (n == 0) { printf("请先加载进程\n"); break; }
            sched_sjf_nonpreemptive(procs, n, &result); result_print(&result); break;
        case 7:
            if (n == 0) { printf("请先加载进程\n"); break; }
            sched_sjf_preemptive(procs, n, &result); result_print(&result); break;
        case 8:
            if (n == 0) { printf("请先加载进程\n"); break; }
            sched_rr(procs, n, g_quantum, &result); result_print(&result); break;
        case 9:
            if (n == 0) { printf("请先加载进程\n"); break; }
            sched_priority_nonpreemptive(procs, n, &result); result_print(&result); break;
        case 10:
            if (n == 0) { printf("请先加载进程\n"); break; }
            sched_priority_preemptive(procs, n, &result); result_print(&result); break;
        case 11:
            if (n == 0) { printf("请先加载进程\n"); break; }
            run_all_and_compare(procs, n); break;
        default:
            printf("无效选项\n");
        }
    }
}

static void usage(const char *prog)
{
    printf("用法:\n");
    printf("  %s              交互菜单(默认)\n", prog);
    printf("  %s --demo       使用内置演示数据集,自动跑所有算法并对比\n", prog);
    printf("  %s --file F     从文件 F 读取进程数据,自动跑所有算法并对比\n", prog);
    printf("  %s --quantum Q  设置 RR 时间片(默认 2),与 --demo / --file 配合使用\n", prog);
    printf("  %s --help       显示本帮助\n", prog);
    printf("\n文件格式: 每行 'pid name arrival burst priority',# 开头为注释\n");
}

int main(int argc, char *argv[])
{
    Process procs[MAX_PROCESSES];
    int     n = 0;

    print_banner();

    int do_demo = 0;
    const char *file = NULL;
    for (int i = 1; i < argc; ++i) {
        if      (!strcmp(argv[i], "--demo"))                      do_demo = 1;
        else if (!strcmp(argv[i], "--file") && i + 1 < argc)      file = argv[++i];
        else if (!strcmp(argv[i], "--quantum") && i + 1 < argc)   g_quantum = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            usage(argv[0]); return 0;
        }
        else { fprintf(stderr, "未知参数: %s\n", argv[i]); usage(argv[0]); return 1; }
    }

    if (do_demo) {
        n = load_demo_workload(procs, MAX_PROCESSES);
        printf("[已加载演示数据集: %d 个进程]\n", n);
        print_processes(procs, n);
        run_all_and_compare(procs, n);
        return 0;
    }
    if (file) {
        n = load_workload_from_file(file, procs, MAX_PROCESSES);
        if (n == 0) { fprintf(stderr, "未读取到任何进程\n"); return 1; }
        printf("[从 %s 加载: %d 个进程]\n", file, n);
        print_processes(procs, n);
        run_all_and_compare(procs, n);
        return 0;
    }

    interactive_menu(procs, &n);
    return 0;
}
