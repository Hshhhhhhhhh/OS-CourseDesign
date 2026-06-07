#ifndef PAGING_H
#define PAGING_H

#include <stdbool.h>

#define MAX_FRAMES   64
#define MAX_REFS     1024

typedef enum {
    PAGE_FIFO,
    PAGE_LRU,
    PAGE_OPT,
    PAGE_CLOCK,
} PagePolicy;

typedef struct {
    int  step;
    int  page;
    int  frames[MAX_FRAMES];
    int  n_frames;
    bool is_fault;
    int  victim;
} PageStep;

typedef struct {
    char       algorithm_name[32];
    PagePolicy policy;
    int        n_frames;
    int        ref[MAX_REFS];
    int        n_ref;

    PageStep steps[MAX_REFS];
    int      n_steps;

    int    fault_count;
    int    hit_count;
    double fault_rate;
} PageResult;

void page_run(PagePolicy policy, int n_frames,
              const int *ref, int n_ref, PageResult *result);
void page_print(const PageResult *r);
void page_compare(const PageResult *results, int n);
const char *page_policy_name(PagePolicy p);

#endif
