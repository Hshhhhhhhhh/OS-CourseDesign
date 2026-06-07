#include "paging.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

const char *page_policy_name(PagePolicy p)
{
    switch (p) {
    case PAGE_FIFO:  return "FIFO";
    case PAGE_LRU:   return "LRU";
    case PAGE_OPT:   return "OPT";
    case PAGE_CLOCK: return "Clock";
    }
    return "?";
}

static void snapshot(PageResult *r, int step, int page,
                     const int *frames, int n_frames,
                     bool is_fault, int victim)
{
    PageStep *s = &r->steps[r->n_steps++];
    s->step     = step;
    s->page     = page;
    s->n_frames = n_frames;
    s->is_fault = is_fault;
    s->victim   = victim;
    memcpy(s->frames, frames, sizeof(int) * n_frames);
}

static int find_in(const int *frames, int n, int page)
{
    for (int i = 0; i < n; ++i) if (frames[i] == page) return i;
    return -1;
}

static void run_fifo(int n_frames, const int *ref, int n_ref, PageResult *r)
{
    int frames[MAX_FRAMES];
    int next_slot = 0;
    int filled    = 0;
    for (int i = 0; i < n_frames; ++i) frames[i] = -1;

    for (int i = 0; i < n_ref; ++i) {
        int page = ref[i];
        bool fault = false;
        int  victim = -1;

        if (find_in(frames, n_frames, page) < 0) {
            fault = true;
            if (filled < n_frames) {
                frames[filled++] = page;
            } else {
                victim = frames[next_slot];
                frames[next_slot] = page;
                next_slot = (next_slot + 1) % n_frames;
            }
        }
        snapshot(r, i + 1, page, frames, n_frames, fault, victim);
        if (fault) r->fault_count++; else r->hit_count++;
    }
}

static void run_lru(int n_frames, const int *ref, int n_ref, PageResult *r)
{
    int frames[MAX_FRAMES];
    int last_used[MAX_FRAMES];
    int filled = 0;
    for (int i = 0; i < n_frames; ++i) { frames[i] = -1; last_used[i] = -1; }

    for (int i = 0; i < n_ref; ++i) {
        int page = ref[i];
        bool fault = false;
        int  victim = -1;
        int  pos = find_in(frames, n_frames, page);

        if (pos >= 0) {
            last_used[pos] = i;
        } else {
            fault = true;
            if (filled < n_frames) {
                frames[filled] = page;
                last_used[filled] = i;
                filled++;
            } else {
                int oldest = 0;
                for (int j = 1; j < n_frames; ++j) {
                    if (last_used[j] < last_used[oldest]) oldest = j;
                }
                victim = frames[oldest];
                frames[oldest] = page;
                last_used[oldest] = i;
            }
        }
        snapshot(r, i + 1, page, frames, n_frames, fault, victim);
        if (fault) r->fault_count++; else r->hit_count++;
    }
}

static void run_opt(int n_frames, const int *ref, int n_ref, PageResult *r)
{
    int frames[MAX_FRAMES];
    int filled = 0;
    for (int i = 0; i < n_frames; ++i) frames[i] = -1;

    for (int i = 0; i < n_ref; ++i) {
        int page = ref[i];
        bool fault = false;
        int  victim = -1;

        if (find_in(frames, n_frames, page) < 0) {
            fault = true;
            if (filled < n_frames) {
                frames[filled++] = page;
            } else {
                int victim_idx = 0;
                int farthest   = -1;
                for (int j = 0; j < n_frames; ++j) {
                    int next_use = -1;
                    for (int k = i + 1; k < n_ref; ++k) {
                        if (ref[k] == frames[j]) { next_use = k; break; }
                    }
                    if (next_use == -1) { victim_idx = j; break; }
                    if (next_use > farthest) { farthest = next_use; victim_idx = j; }
                }
                victim = frames[victim_idx];
                frames[victim_idx] = page;
            }
        }
        snapshot(r, i + 1, page, frames, n_frames, fault, victim);
        if (fault) r->fault_count++; else r->hit_count++;
    }
}

static void run_clock(int n_frames, const int *ref, int n_ref, PageResult *r)
{
    int frames[MAX_FRAMES];
    int ref_bit[MAX_FRAMES];
    int hand   = 0;
    int filled = 0;
    for (int i = 0; i < n_frames; ++i) { frames[i] = -1; ref_bit[i] = 0; }

    for (int i = 0; i < n_ref; ++i) {
        int page = ref[i];
        bool fault = false;
        int  victim = -1;
        int  pos = find_in(frames, n_frames, page);

        if (pos >= 0) {
            ref_bit[pos] = 1;
        } else {
            fault = true;
            if (filled < n_frames) {
                frames[filled]  = page;
                ref_bit[filled] = 1;
                filled++;
            } else {
                while (1) {
                    if (ref_bit[hand] == 0) {
                        victim = frames[hand];
                        frames[hand]  = page;
                        ref_bit[hand] = 1;
                        hand = (hand + 1) % n_frames;
                        break;
                    } else {
                        ref_bit[hand] = 0;
                        hand = (hand + 1) % n_frames;
                    }
                }
            }
        }
        snapshot(r, i + 1, page, frames, n_frames, fault, victim);
        if (fault) r->fault_count++; else r->hit_count++;
    }
}

void page_run(PagePolicy policy, int n_frames,
              const int *ref, int n_ref, PageResult *result)
{
    memset(result, 0, sizeof(*result));
    result->policy   = policy;
    result->n_frames = n_frames;
    result->n_ref    = n_ref;
    snprintf(result->algorithm_name, sizeof(result->algorithm_name),
             "%s", page_policy_name(policy));
    memcpy(result->ref, ref, sizeof(int) * n_ref);

    switch (policy) {
    case PAGE_FIFO:  run_fifo (n_frames, ref, n_ref, result); break;
    case PAGE_LRU:   run_lru  (n_frames, ref, n_ref, result); break;
    case PAGE_OPT:   run_opt  (n_frames, ref, n_ref, result); break;
    case PAGE_CLOCK: run_clock(n_frames, ref, n_ref, result); break;
    }

    result->fault_rate = n_ref > 0 ? (double)result->fault_count / n_ref : 0;
}

void page_print(const PageResult *r)
{
    printf("\n══════════════════════════════════════════════════════════════════════\n");
    printf("  页面置换算法: %s   (页框数=%d, 引用串长度=%d)\n",
           r->algorithm_name, r->n_frames, r->n_ref);
    printf("══════════════════════════════════════════════════════════════════════\n");

    printf("  引用串: ");
    for (int i = 0; i < r->n_ref; ++i) printf("%d ", r->ref[i]);
    putchar('\n');

    printf("\n  步 | 引用 |");
    for (int j = 0; j < r->n_frames; ++j) printf(" 页框%-2d|", j);
    printf(" 状态 | 换出 |\n");
    printf("  ---+------+");
    for (int j = 0; j < r->n_frames; ++j) printf("-------+");
    printf("------+------+\n");

    for (int i = 0; i < r->n_steps; ++i) {
        const PageStep *s = &r->steps[i];
        printf("  %2d | %4d |", s->step, s->page);
        for (int j = 0; j < s->n_frames; ++j) {
            if (s->frames[j] == -1) printf("   -   |");
            else                    printf(" %5d |", s->frames[j]);
        }
        printf(" %-4s |", s->is_fault ? "F" : "H");
        if (s->victim >= 0) printf(" %4d |\n", s->victim);
        else                printf("  -   |\n");
    }

    printf("\n  统计:\n");
    printf("    缺页次数   : %d\n", r->fault_count);
    printf("    命中次数   : %d\n", r->hit_count);
    printf("    缺页率     : %.2f%% (%d/%d)\n",
           r->fault_rate * 100, r->fault_count, r->n_ref);
    printf("══════════════════════════════════════════════════════════════════════\n");
}

void page_compare(const PageResult *results, int n)
{
    printf("\n╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║                  页面置换算法性能对比                              ║\n");
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
    printf("┌──────────┬────────┬────────┬─────────┬──────────┐\n");
    printf("│ 算法     │ 缺页数 │ 命中数 │ 缺页率  │ 命中率   │\n");
    printf("├──────────┼────────┼────────┼─────────┼──────────┤\n");
    for (int i = 0; i < n; ++i) {
        const PageResult *r = &results[i];
        double hit_rate = r->n_ref > 0 ? (double)r->hit_count / r->n_ref : 0;
        printf("│ %-8s │ %6d │ %6d │ %6.2f%% │ %7.2f%% │\n",
               r->algorithm_name, r->fault_count, r->hit_count,
               r->fault_rate * 100, hit_rate * 100);
    }
    printf("└──────────┴────────┴────────┴─────────┴──────────┘\n");

    if (n <= 0) return;
    int best = 0;
    for (int i = 1; i < n; ++i) {
        if (results[i].fault_count < results[best].fault_count) best = i;
    }
    printf("最优: %s (缺页 %d 次, 缺页率 %.2f%%)\n\n",
           results[best].algorithm_name, results[best].fault_count,
           results[best].fault_rate * 100);
}
