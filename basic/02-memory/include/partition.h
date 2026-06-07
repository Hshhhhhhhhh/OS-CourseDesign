#ifndef PARTITION_H
#define PARTITION_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_BLOCKS    256
#define MAX_JOB_NAME  16

typedef enum {
    BLK_FREE = 0,
    BLK_USED = 1,
} BlockState;

typedef struct {
    int        start;
    int        size;
    BlockState state;
    char       owner[MAX_JOB_NAME];
} Block;

typedef enum {
    PART_FF,
    PART_BF,
    PART_WF,
} PartitionPolicy;

typedef struct {
    int             total_size;
    Block           blocks[MAX_BLOCKS];
    int             n_blocks;
    PartitionPolicy policy;

    int alloc_attempts;
    int alloc_success;
    int alloc_fail;
    int internal_frags;
} MemorySpace;

void  mem_init(MemorySpace *m, int total_size, PartitionPolicy policy);
void  mem_set_policy(MemorySpace *m, PartitionPolicy policy);
int   mem_alloc(MemorySpace *m, const char *owner, int size);
bool  mem_free(MemorySpace *m, const char *owner);
void  mem_dump(const MemorySpace *m);
void  mem_visualize(const MemorySpace *m);
void  mem_print_stats(const MemorySpace *m);
const char *partition_policy_name(PartitionPolicy p);

#endif
