#include "sync_common.h"

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int             read_count;
    int             write_count;
    pthread_mutex_t mutex_rc;
    pthread_mutex_t mutex_wc;
    sem_t           sem_read;
    sem_t           sem_resource;

    int data;
    int rounds;
} RWState;

typedef struct {
    int      id;
    RWState *st;
} RWArg;

static void *reader_thread(void *arg)
{
    RWArg   *a  = (RWArg *)arg;
    RWState *s  = a->st;
    char     tag[16]; snprintf(tag, sizeof(tag), "R%d", a->id);

    for (int r = 0; r < s->rounds; ++r) {
        sleep_ms_jitter(80);
        slog(tag, "请求读");

        sem_wait(&s->sem_read);
        pthread_mutex_lock(&s->mutex_rc);
            s->read_count++;
            if (s->read_count == 1) sem_wait(&s->sem_resource);
        pthread_mutex_unlock(&s->mutex_rc);
        sem_post(&s->sem_read);

        slog(tag, "开始读 data=%d  (并发读者=%d)", s->data, s->read_count);
        sleep_ms_jitter(150);
        slog(tag, "结束读");

        pthread_mutex_lock(&s->mutex_rc);
            s->read_count--;
            if (s->read_count == 0) sem_post(&s->sem_resource);
        pthread_mutex_unlock(&s->mutex_rc);
    }
    return NULL;
}

static void *writer_thread(void *arg)
{
    RWArg   *a = (RWArg *)arg;
    RWState *s = a->st;
    char     tag[16]; snprintf(tag, sizeof(tag), "W%d", a->id);

    for (int r = 0; r < s->rounds; ++r) {
        sleep_ms_jitter(120);
        slog(tag, "请求写");

        pthread_mutex_lock(&s->mutex_wc);
            s->write_count++;
            if (s->write_count == 1) sem_wait(&s->sem_read);
        pthread_mutex_unlock(&s->mutex_wc);

        sem_wait(&s->sem_resource);
        s->data += 1;
        slog(tag, "正在写 → data=%d  (waiting writers=%d)", s->data, s->write_count);
        sleep_ms_jitter(180);
        slog(tag, "写完");
        sem_post(&s->sem_resource);

        pthread_mutex_lock(&s->mutex_wc);
            s->write_count--;
            if (s->write_count == 0) sem_post(&s->sem_read);
        pthread_mutex_unlock(&s->mutex_wc);
    }
    return NULL;
}

int run_readers_writers(int n_readers, int n_writers, int rounds)
{
    if (n_readers <= 0 || n_writers <= 0 || rounds <= 0) {
        fprintf(stderr, "参数非法\n"); return 1;
    }

    RWState st;
    memset(&st, 0, sizeof(st));
    st.rounds = rounds;
    pthread_mutex_init(&st.mutex_rc, NULL);
    pthread_mutex_init(&st.mutex_wc, NULL);
    sem_init(&st.sem_read,     0, 1);
    sem_init(&st.sem_resource, 0, 1);

    printf("\n=== 读者-写者(写者优先): %d 读者, %d 写者, 每人 %d 轮 ===\n",
           n_readers, n_writers, rounds);

    pthread_t *r_tids = calloc(n_readers, sizeof(pthread_t));
    pthread_t *w_tids = calloc(n_writers, sizeof(pthread_t));
    RWArg     *r_args = calloc(n_readers, sizeof(RWArg));
    RWArg     *w_args = calloc(n_writers, sizeof(RWArg));

    for (int i = 0; i < n_readers; ++i) {
        r_args[i].id = i + 1; r_args[i].st = &st;
        pthread_create(&r_tids[i], NULL, reader_thread, &r_args[i]);
    }
    for (int i = 0; i < n_writers; ++i) {
        w_args[i].id = i + 1; w_args[i].st = &st;
        pthread_create(&w_tids[i], NULL, writer_thread, &w_args[i]);
    }
    for (int i = 0; i < n_readers; ++i) pthread_join(r_tids[i], NULL);
    for (int i = 0; i < n_writers; ++i) pthread_join(w_tids[i], NULL);

    printf("\n[结果] 最终 data = %d (期望 = %d × %d = %d) → %s\n",
           st.data, n_writers, rounds, n_writers * rounds,
           st.data == n_writers * rounds ? "一致 ✓" : "不一致 ✗");

    sem_destroy(&st.sem_read); sem_destroy(&st.sem_resource);
    pthread_mutex_destroy(&st.mutex_rc); pthread_mutex_destroy(&st.mutex_wc);
    free(r_tids); free(w_tids); free(r_args); free(w_args);
    return 0;
}
