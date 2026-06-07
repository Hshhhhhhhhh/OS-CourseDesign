#include "sync_common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void banner(void)
{
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║          进程同步与并发控制实验                                 ║\n");
    printf("║            基础部分 (3) · OS 课程设计                            ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
}

static void menu(void)
{
    while (1) {
        printf("\n┌────────────── 进程同步实验 ──────────────┐\n");
        printf("│ 1. 生产者-消费者                          │\n");
        printf("│ 2. 读者-写者(写者优先)                    │\n");
        printf("│ 3. 哲学家进餐(资源分级防死锁)             │\n");
        printf("│ 4. 顺序跑全部三个演示                     │\n");
        printf("│ 0. 退出                                   │\n");
        printf("└───────────────────────────────────────────┘\n");
        printf("选择: ");
        int op; if (scanf("%d", &op) != 1) { int c; while ((c = getchar()) != '\n' && c != EOF); continue; }
        switch (op) {
        case 0: return;
        case 1: run_producer_consumer(2, 3, 20, 5); break;
        case 2: run_readers_writers(3, 2, 3);       break;
        case 3: run_dining_philosophers(5);         break;
        case 4:
            run_producer_consumer(2, 3, 20, 5);
            run_readers_writers(3, 2, 3);
            run_dining_philosophers(5);
            break;
        default: printf("无效\n");
        }
    }
}

int main(int argc, char *argv[])
{
    srand((unsigned)time(NULL));
    banner();

    if (argc == 1) { menu(); return 0; }

    if (!strcmp(argv[1], "--pc")) {
        int P = argc > 2 ? atoi(argv[2]) : 2;
        int C = argc > 3 ? atoi(argv[3]) : 3;
        int N = argc > 4 ? atoi(argv[4]) : 20;
        int B = argc > 5 ? atoi(argv[5]) : 5;
        return run_producer_consumer(P, C, N, B);
    }
    if (!strcmp(argv[1], "--rw")) {
        int R = argc > 2 ? atoi(argv[2]) : 3;
        int W = argc > 3 ? atoi(argv[3]) : 2;
        int K = argc > 4 ? atoi(argv[4]) : 3;
        return run_readers_writers(R, W, K);
    }
    if (!strcmp(argv[1], "--dp")) {
        int S = argc > 2 ? atoi(argv[2]) : 5;
        return run_dining_philosophers(S);
    }
    if (!strcmp(argv[1], "--all")) {
        run_producer_consumer(2, 3, 20, 5);
        run_readers_writers(3, 2, 3);
        run_dining_philosophers(3);
        return 0;
    }
    if (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h")) {
        printf("用法:\n");
        printf("  %s                         交互菜单\n", argv[0]);
        printf("  %s --pc [P C N B]          生产者-消费者(默认 2 3 20 5)\n", argv[0]);
        printf("  %s --rw [R W ROUNDS]       读者-写者(默认 3 2 3)\n", argv[0]);
        printf("  %s --dp [SECONDS]          哲学家进餐(默认 5)\n", argv[0]);
        printf("  %s --all                   依次跑全部演示\n", argv[0]);
        return 0;
    }
    fprintf(stderr, "未知参数: %s\n", argv[1]);
    return 1;
}
