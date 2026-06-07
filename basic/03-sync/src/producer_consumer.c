#include "sync_common.h"

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BUFFER 32

typedef struct {
    int  data[MAX_BUFFER];
    int  size;
    int  in;
    int  out;

    sem_t           empty;
    sem_t           full;
    pthread_mutex_t mutex;

    int             total_to_produce;
    int             produced;
    int             consumed;
    pthread_mutex_t stat_mutex;
} PCBuffer;

typedef struct {
    int       id;
    int       n_to_produce;
    PCBuffer *buf;
} ProducerArg;

typedef struct {
    int       id;
    PCBuffer *buf;
} ConsumerArg;

static void *producer_thread(void *arg)
{
    ProducerArg *a   = (ProducerArg *)arg;
    PCBuffer    *buf = a->buf;
    char         tag[16]; snprintf(tag, sizeof(tag), "P%d", a->id);

    for (int i = 0; i < a->n_to_produce; ++i) {
        int item = a->id * 1000 + i;
        sleep_ms_jitter(80);

        sem_wait(&buf->empty);
        pthread_mutex_lock(&buf->mutex);
            buf->data[buf->in] = item;
            buf->in = (buf->in + 1) % buf->size;
            slog(tag, "produce item=%d  → 缓冲区使用=%d/%d",
                 item, (buf->in - buf->out + buf->size) % buf->size, buf->size);
        pthread_mutex_unlock(&buf->mutex);
        sem_post(&buf->full);

        pthread_mutex_lock(&buf->stat_mutex);
        buf->produced++;
        pthread_mutex_unlock(&buf->stat_mutex);
    }
    slog(tag, "退出 (共生产 %d 项)", a->n_to_produce);
    return NULL;
}

static void *consumer_thread(void *arg)
{
    ConsumerArg *a   = (ConsumerArg *)arg;
    PCBuffer    *buf = a->buf;
    char         tag[16]; snprintf(tag, sizeof(tag), "C%d", a->id);
    int  consumed_local = 0;

    while (1) {
        sem_wait(&buf->full);
        pthread_mutex_lock(&buf->mutex);
            int item = buf->data[buf->out];
            buf->out = (buf->out + 1) % buf->size;
        pthread_mutex_unlock(&buf->mutex);
        sem_post(&buf->empty);

        if (item == -1) {
            slog(tag, "收到结束信号,退出 (共消费 %d 项)", consumed_local);
            return NULL;
        }
        consumed_local++;
        pthread_mutex_lock(&buf->stat_mutex);
        buf->consumed++;
        pthread_mutex_unlock(&buf->stat_mutex);

        slog(tag, "consume item=%d", item);
        sleep_ms_jitter(120);
    }
}

int run_producer_consumer(int n_producers, int n_consumers, int n_items, int buffer_size)
{
    if (n_producers <= 0 || n_consumers <= 0 || n_items <= 0 ||
        buffer_size <= 0 || buffer_size > MAX_BUFFER) {
        fprintf(stderr, "参数非法\n"); return 1;
    }

    PCBuffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.size = buffer_size;
    buf.total_to_produce = n_items;
    sem_init(&buf.empty, 0, buffer_size);
    sem_init(&buf.full,  0, 0);
    pthread_mutex_init(&buf.mutex,      NULL);
    pthread_mutex_init(&buf.stat_mutex, NULL);

    printf("\n=== 生产者-消费者: %d 生产者, %d 消费者, 共 %d 项, 缓冲区=%d ===\n",
           n_producers, n_consumers, n_items, buffer_size);

    pthread_t  *p_tids = calloc(n_producers, sizeof(pthread_t));
    pthread_t  *c_tids = calloc(n_consumers, sizeof(pthread_t));
    ProducerArg *p_args = calloc(n_producers, sizeof(ProducerArg));
    ConsumerArg *c_args = calloc(n_consumers, sizeof(ConsumerArg));

    int base = n_items / n_producers, rem = n_items % n_producers;
    for (int i = 0; i < n_producers; ++i) {
        p_args[i].id  = i + 1;
        p_args[i].buf = &buf;
        p_args[i].n_to_produce = base + (i < rem ? 1 : 0);
        pthread_create(&p_tids[i], NULL, producer_thread, &p_args[i]);
    }
    for (int i = 0; i < n_consumers; ++i) {
        c_args[i].id  = i + 1;
        c_args[i].buf = &buf;
        pthread_create(&c_tids[i], NULL, consumer_thread, &c_args[i]);
    }

    for (int i = 0; i < n_producers; ++i) pthread_join(p_tids[i], NULL);

    while (1) {
        pthread_mutex_lock(&buf.stat_mutex);
        int done = (buf.consumed >= buf.produced);
        pthread_mutex_unlock(&buf.stat_mutex);
        if (done) break;
        sleep_ms(20);
    }
    for (int i = 0; i < n_consumers; ++i) {
        sem_wait(&buf.empty);
        pthread_mutex_lock(&buf.mutex);
            buf.data[buf.in] = -1;
            buf.in = (buf.in + 1) % buf.size;
        pthread_mutex_unlock(&buf.mutex);
        sem_post(&buf.full);
    }
    for (int i = 0; i < n_consumers; ++i) pthread_join(c_tids[i], NULL);

    printf("\n[结果] 生产 %d 项, 消费 %d 项 → %s\n",
           buf.produced, buf.consumed,
           buf.produced == buf.consumed ? "一致 ✓" : "不一致 ✗");

    sem_destroy(&buf.empty); sem_destroy(&buf.full);
    pthread_mutex_destroy(&buf.mutex); pthread_mutex_destroy(&buf.stat_mutex);
    free(p_tids); free(c_tids); free(p_args); free(c_args);
    return 0;
}
