#include "sync_common.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N_PHILS 5

typedef struct {
    int             id;
    pthread_mutex_t *forks;
    int             *eat_count;
    volatile int    *stop;
} PhilArg;

static void *philosopher(void *arg)
{
    PhilArg *a = (PhilArg *)arg;
    int      id = a->id;
    int      left  = id;
    int      right = (id + 1) % N_PHILS;
    int      first  = left  < right ? left  : right;
    int      second = left  < right ? right : left;
    char     tag[16]; snprintf(tag, sizeof(tag), "Phil-%d", id);

    while (!*a->stop) {
        slog(tag, "思考中...");
        sleep_ms_jitter(150);
        if (*a->stop) break;

        slog(tag, "饥饿,尝试拿筷子 #%d", first);
        pthread_mutex_lock(&a->forks[first]);
        slog(tag, "拿到筷子 #%d, 尝试拿筷子 #%d", first, second);
        pthread_mutex_lock(&a->forks[second]);

        slog(tag, "===> 进餐 (筷子 #%d & #%d)", first, second);
        a->eat_count[id]++;
        sleep_ms_jitter(200);

        pthread_mutex_unlock(&a->forks[second]);
        pthread_mutex_unlock(&a->forks[first]);
        slog(tag, "放下筷子,共进餐 %d 次", a->eat_count[id]);
    }
    slog(tag, "结束(共进餐 %d 次)", a->eat_count[id]);
    return NULL;
}

int run_dining_philosophers(int duration_sec)
{
    if (duration_sec <= 0) duration_sec = 5;

    pthread_mutex_t forks[N_PHILS];
    int             eat_count[N_PHILS] = {0};
    volatile int    stop = 0;

    for (int i = 0; i < N_PHILS; ++i) pthread_mutex_init(&forks[i], NULL);

    printf("\n=== 哲学家进餐(资源分级法防死锁): 5 位哲学家, 持续 %d 秒 ===\n", duration_sec);

    pthread_t tids[N_PHILS];
    PhilArg   args[N_PHILS];
    for (int i = 0; i < N_PHILS; ++i) {
        args[i].id        = i;
        args[i].forks     = forks;
        args[i].eat_count = eat_count;
        args[i].stop      = &stop;
        pthread_create(&tids[i], NULL, philosopher, &args[i]);
    }

    sleep_ms(duration_sec * 1000);
    stop = 1;

    for (int i = 0; i < N_PHILS; ++i) pthread_join(tids[i], NULL);

    int min_eat = eat_count[0], max_eat = eat_count[0], total = 0;
    for (int i = 0; i < N_PHILS; ++i) {
        total += eat_count[i];
        if (eat_count[i] < min_eat) min_eat = eat_count[i];
        if (eat_count[i] > max_eat) max_eat = eat_count[i];
    }
    printf("\n[结果] 各哲学家进餐次数:\n");
    for (int i = 0; i < N_PHILS; ++i) printf("  Phil-%d: %d\n", i, eat_count[i]);
    printf("  合计 = %d, 最少 = %d, 最多 = %d, 极差 = %d\n",
           total, min_eat, max_eat, max_eat - min_eat);
    printf("  无死锁(若发生死锁则不会运行至此) ✓\n");

    for (int i = 0; i < N_PHILS; ++i) pthread_mutex_destroy(&forks[i]);
    return 0;
}
