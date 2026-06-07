#ifndef SYNC_COMMON_H
#define SYNC_COMMON_H

#include <pthread.h>
#include <stdio.h>

extern pthread_mutex_t g_log_mutex;

void slog(const char *tag, const char *fmt, ...);
void sleep_ms(int ms);
void sleep_ms_jitter(int ms_avg);

int  run_producer_consumer(int n_producers, int n_consumers, int n_items, int buffer_size);
int  run_readers_writers (int n_readers,   int n_writers,   int rounds);
int  run_dining_philosophers(int duration_sec);

#endif
