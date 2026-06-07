#include "partition.h"
#include "paging.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void demo_partition(void)
{
    printf("\n████████████████████████ 动态分区管理演示 ████████████████████████\n");

    PartitionPolicy policies[] = { PART_FF, PART_BF, PART_WF };
    const char     *names[]    = { "First Fit", "Best Fit", "Worst Fit" };

    for (int p = 0; p < 3; ++p) {
        printf("\n━━━━━━━━━━━━━━━━━━━━ 策略: %s ━━━━━━━━━━━━━━━━━━━━\n", names[p]);

        MemorySpace m;
        mem_init(&m, 640, policies[p]);

        printf("初始状态:");
        mem_dump(&m);

        printf("\n操作序列:\n");
        mem_alloc(&m, "J1", 130);
        mem_alloc(&m, "J2", 60);
        mem_alloc(&m, "J3", 100);
        mem_alloc(&m, "J4", 200);
        mem_dump(&m);
        mem_visualize(&m);

        printf("\n释放 J3 与 J1:\n");
        mem_free(&m, "J3");
        mem_free(&m, "J1");
        mem_dump(&m);
        mem_visualize(&m);

        printf("\n继续分配:\n");
        mem_alloc(&m, "J5", 70);
        mem_alloc(&m, "J6", 80);
        mem_alloc(&m, "J7", 50);
        mem_dump(&m);
        mem_visualize(&m);
        mem_print_stats(&m);
    }
}

static void demo_paging(void)
{
    printf("\n████████████████████████ 页面置换算法演示 ████████████████████████\n");

    int ref[] = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    int n_ref = sizeof(ref) / sizeof(ref[0]);
    int n_frames = 3;

    PagePolicy ps[] = { PAGE_FIFO, PAGE_LRU, PAGE_OPT, PAGE_CLOCK };
    PageResult results[4];

    for (int i = 0; i < 4; ++i) {
        page_run(ps[i], n_frames, ref, n_ref, &results[i]);
        page_print(&results[i]);
    }
    page_compare(results, 4);
}

static void interactive_partition(void)
{
    int total;
    printf("输入内存总大小 (KB): ");
    if (scanf("%d", &total) != 1 || total <= 0) { printf("非法输入\n"); return; }

    int p;
    printf("选择策略: 0=FF, 1=BF, 2=WF: ");
    if (scanf("%d", &p) != 1 || p < 0 || p > 2) { printf("非法输入\n"); return; }

    MemorySpace m;
    mem_init(&m, total, (PartitionPolicy)p);

    while (1) {
        printf("\n[分区操作] 1=分配  2=回收  3=显示  4=切换策略  0=返回: ");
        int op; if (scanf("%d", &op) != 1) break;
        if (op == 0) break;
        if (op == 1) {
            char name[MAX_JOB_NAME]; int size;
            printf("作业名: "); scanf("%15s", name);
            printf("大小  : "); scanf("%d", &size);
            mem_alloc(&m, name, size);
        } else if (op == 2) {
            char name[MAX_JOB_NAME];
            printf("作业名: "); scanf("%15s", name);
            mem_free(&m, name);
        } else if (op == 3) {
            mem_dump(&m); mem_visualize(&m); mem_print_stats(&m);
        } else if (op == 4) {
            int q; printf("0=FF, 1=BF, 2=WF: "); scanf("%d", &q);
            if (q >= 0 && q <= 2) mem_set_policy(&m, (PartitionPolicy)q);
        }
    }
}

static void interactive_paging(void)
{
    int n_frames, n_ref;
    printf("页框数: ");
    if (scanf("%d", &n_frames) != 1 || n_frames <= 0 || n_frames > MAX_FRAMES) { printf("非法\n"); return; }
    printf("引用串长度: ");
    if (scanf("%d", &n_ref) != 1 || n_ref <= 0 || n_ref > MAX_REFS) { printf("非法\n"); return; }

    int ref[MAX_REFS];
    printf("依次输入 %d 个页号: ", n_ref);
    for (int i = 0; i < n_ref; ++i) {
        if (scanf("%d", &ref[i]) != 1) { printf("非法\n"); return; }
    }

    PagePolicy ps[] = { PAGE_FIFO, PAGE_LRU, PAGE_OPT, PAGE_CLOCK };
    PageResult results[4];
    for (int i = 0; i < 4; ++i) {
        page_run(ps[i], n_frames, ref, n_ref, &results[i]);
        page_print(&results[i]);
    }
    page_compare(results, 4);
}

static void main_menu(void)
{
    while (1) {
        printf("\n┌────────────── 内存管理模拟器 ──────────────┐\n");
        printf("│ 1. 动态分区演示 (FF/BF/WF)                  │\n");
        printf("│ 2. 页面置换演示 (FIFO/LRU/OPT/Clock)        │\n");
        printf("│ 3. 动态分区 - 交互模式                      │\n");
        printf("│ 4. 页面置换 - 交互模式                      │\n");
        printf("│ 0. 退出                                     │\n");
        printf("└─────────────────────────────────────────────┘\n");
        printf("选择: ");
        int op;
        if (scanf("%d", &op) != 1) { int c; while ((c = getchar()) != '\n' && c != EOF); continue; }
        switch (op) {
        case 0: return;
        case 1: demo_partition();      break;
        case 2: demo_paging();         break;
        case 3: interactive_partition(); break;
        case 4: interactive_paging();    break;
        default: printf("无效\n");
        }
    }
}

int main(int argc, char *argv[])
{
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║          内存管理模拟器 (Memory Management Simulator)           ║\n");
    printf("║            基础部分 (2) · OS 课程设计                            ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");

    if (argc > 1) {
        if      (!strcmp(argv[1], "--demo"))      { demo_partition(); demo_paging(); return 0; }
        else if (!strcmp(argv[1], "--partition")) { demo_partition(); return 0; }
        else if (!strcmp(argv[1], "--paging"))    { demo_paging();    return 0; }
        else if (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h")) {
            printf("用法: %s [--demo | --partition | --paging]\n", argv[0]);
            return 0;
        } else {
            fprintf(stderr, "未知参数: %s\n", argv[1]); return 1;
        }
    }
    main_menu();
    return 0;
}
