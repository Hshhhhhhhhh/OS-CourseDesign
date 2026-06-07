#include "sync_common.h"

#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>

pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;

static struct timeval g_start;
static int            g_start_inited = 0;

static double now_seconds(void)
{
    if (!g_start_inited) {
        gettimeofday(&g_start, NULL);
        g_start_inited = 1;
    }
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec - g_start.tv_sec) + (tv.tv_usec - g_start.tv_usec) / 1e6;
}

void slog(const char *tag, const char *fmt, ...)
{
    pthread_mutex_lock(&g_log_mutex);
    fprintf(stdout, "[%7.3fs][%-12s] ", now_seconds(), tag);
    va_list ap; va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
    pthread_mutex_unlock(&g_log_mutex);
}

void sleep_ms(int ms)
{
    struct timespec ts;
    ts.tv_sec  = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {}
}

void sleep_ms_jitter(int ms_avg)
{
    if (ms_avg <= 0) return;
    int low  = ms_avg / 2;
    int high = ms_avg + ms_avg / 2;
    int span = high - low + 1;
    int ms = low + (rand() % span);
    sleep_ms(ms);
}
