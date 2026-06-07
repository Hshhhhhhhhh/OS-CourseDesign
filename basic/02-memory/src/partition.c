#include "partition.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

const char *partition_policy_name(PartitionPolicy p)
{
    switch (p) {
    case PART_FF: return "First Fit (FF)";
    case PART_BF: return "Best Fit (BF)";
    case PART_WF: return "Worst Fit (WF)";
    }
    return "?";
}

void mem_init(MemorySpace *m, int total_size, PartitionPolicy policy)
{
    memset(m, 0, sizeof(*m));
    m->total_size = total_size;
    m->policy     = policy;
    m->n_blocks   = 1;
    m->blocks[0].start = 0;
    m->blocks[0].size  = total_size;
    m->blocks[0].state = BLK_FREE;
}

void mem_set_policy(MemorySpace *m, PartitionPolicy policy) { m->policy = policy; }

static int select_block(const MemorySpace *m, int size)
{
    int chosen = -1;
    switch (m->policy) {
    case PART_FF:
        for (int i = 0; i < m->n_blocks; ++i) {
            if (m->blocks[i].state == BLK_FREE && m->blocks[i].size >= size) {
                chosen = i; break;
            }
        }
        break;
    case PART_BF: {
        int best = INT_MAX;
        for (int i = 0; i < m->n_blocks; ++i) {
            if (m->blocks[i].state == BLK_FREE && m->blocks[i].size >= size) {
                if (m->blocks[i].size < best) { best = m->blocks[i].size; chosen = i; }
            }
        }
        break;
    }
    case PART_WF: {
        int worst = -1;
        for (int i = 0; i < m->n_blocks; ++i) {
            if (m->blocks[i].state == BLK_FREE && m->blocks[i].size >= size) {
                if (m->blocks[i].size > worst) { worst = m->blocks[i].size; chosen = i; }
            }
        }
        break;
    }
    }
    return chosen;
}

static int insert_block(MemorySpace *m, int idx, Block b)
{
    if (m->n_blocks >= MAX_BLOCKS) return -1;
    for (int i = m->n_blocks; i > idx; --i) m->blocks[i] = m->blocks[i-1];
    m->blocks[idx] = b;
    m->n_blocks++;
    return idx;
}

static void remove_block(MemorySpace *m, int idx)
{
    for (int i = idx; i < m->n_blocks - 1; ++i) m->blocks[i] = m->blocks[i+1];
    m->n_blocks--;
}

int mem_alloc(MemorySpace *m, const char *owner, int size)
{
    m->alloc_attempts++;
    if (size <= 0 || size > m->total_size) {
        m->alloc_fail++;
        printf("  [分配] %s 申请 %d KB → 失败 (大小非法)\n", owner, size);
        return -1;
    }

    int idx = select_block(m, size);
    if (idx < 0) {
        m->alloc_fail++;
        printf("  [分配] %s 申请 %d KB → 失败 (无满足要求的空闲分区)\n", owner, size);
        return -1;
    }

    Block *b = &m->blocks[idx];
    int   addr = b->start;

    if (b->size == size) {
        b->state = BLK_USED;
        strncpy(b->owner, owner, MAX_JOB_NAME - 1);
        b->owner[MAX_JOB_NAME - 1] = '\0';
    } else {
        Block used = { .start = b->start, .size = size, .state = BLK_USED };
        strncpy(used.owner, owner, MAX_JOB_NAME - 1);
        used.owner[MAX_JOB_NAME - 1] = '\0';

        b->start += size;
        b->size  -= size;
        insert_block(m, idx, used);
    }
    m->alloc_success++;
    printf("  [分配] %s 申请 %d KB → 成功, 起始地址 0x%X (策略=%s)\n",
           owner, size, addr, partition_policy_name(m->policy));
    return addr;
}

bool mem_free(MemorySpace *m, const char *owner)
{
    int idx = -1;
    for (int i = 0; i < m->n_blocks; ++i) {
        if (m->blocks[i].state == BLK_USED && strcmp(m->blocks[i].owner, owner) == 0) {
            idx = i; break;
        }
    }
    if (idx < 0) {
        printf("  [回收] 找不到 %s 占用的分区\n", owner);
        return false;
    }

    int addr = m->blocks[idx].start;
    int size = m->blocks[idx].size;
    m->blocks[idx].state = BLK_FREE;
    m->blocks[idx].owner[0] = '\0';

    if (idx + 1 < m->n_blocks && m->blocks[idx + 1].state == BLK_FREE) {
        m->blocks[idx].size += m->blocks[idx + 1].size;
        remove_block(m, idx + 1);
    }
    if (idx - 1 >= 0 && m->blocks[idx - 1].state == BLK_FREE) {
        m->blocks[idx - 1].size += m->blocks[idx].size;
        remove_block(m, idx);
    }

    printf("  [回收] %s 释放 %d KB @ 0x%X (已合并相邻空闲)\n", owner, size, addr);
    return true;
}

void mem_dump(const MemorySpace *m)
{
    printf("\n  分区表 (策略=%s, 总大小=%d KB):\n", partition_policy_name(m->policy), m->total_size);
    printf("  ┌─────┬──────────┬────────┬────────┬──────────┐\n");
    printf("  │ No. │ 起始     │ 大小   │ 状态   │ 占用者   │\n");
    printf("  ├─────┼──────────┼────────┼────────┼──────────┤\n");
    for (int i = 0; i < m->n_blocks; ++i) {
        const Block *b = &m->blocks[i];
        printf("  │ %3d │ 0x%-6X │ %6d │ %-6s │ %-8s │\n",
               i, b->start, b->size,
               b->state == BLK_FREE ? "FREE" : "USED",
               b->state == BLK_USED ? b->owner : "-");
    }
    printf("  └─────┴──────────┴────────┴────────┴──────────┘\n");
}

void mem_visualize(const MemorySpace *m)
{
    if (m->total_size <= 0) return;

    const int width = 60;
    printf("\n  内存布局图 (总 %d KB, 1 字符 ≈ %.1f KB):\n",
           m->total_size, (double)m->total_size / width);

    printf("  |");
    for (int i = 0; i < m->n_blocks; ++i) {
        const Block *b = &m->blocks[i];
        int w = (int)((double)b->size / m->total_size * width);
        if (w < 1) w = 1;
        char fill = (b->state == BLK_FREE) ? '.' : '#';
        for (int j = 0; j < w; ++j) putchar(fill);
        putchar('|');
    }
    putchar('\n');

    printf("  |");
    for (int i = 0; i < m->n_blocks; ++i) {
        const Block *b = &m->blocks[i];
        int w = (int)((double)b->size / m->total_size * width);
        if (w < 1) w = 1;
        const char *label = (b->state == BLK_FREE) ? "FREE" : b->owner;
        int pad_total = w - (int)strlen(label);
        if (pad_total < 0) pad_total = 0;
        int left  = pad_total / 2;
        int right = pad_total - left;
        for (int j = 0; j < left; ++j) putchar(' ');
        for (size_t j = 0; j < strlen(label) && (int)j < w; ++j) putchar(label[j]);
        for (int j = 0; j < right; ++j) putchar(' ');
        putchar('|');
    }
    putchar('\n');
    printf("  ('#' = 已分配, '.' = 空闲)\n");
}

void mem_print_stats(const MemorySpace *m)
{
    int free_total = 0, used_total = 0, free_count = 0, used_count = 0;
    int largest_free = 0;
    for (int i = 0; i < m->n_blocks; ++i) {
        if (m->blocks[i].state == BLK_FREE) {
            free_total += m->blocks[i].size;
            free_count++;
            if (m->blocks[i].size > largest_free) largest_free = m->blocks[i].size;
        } else {
            used_total += m->blocks[i].size;
            used_count++;
        }
    }
    double frag = free_total > 0 ? 1.0 - (double)largest_free / free_total : 0.0;

    printf("\n  统计:\n");
    printf("    分配尝试 = %d, 成功 = %d, 失败 = %d\n",
           m->alloc_attempts, m->alloc_success, m->alloc_fail);
    printf("    已用空间 = %d KB (%d 块), 空闲空间 = %d KB (%d 块)\n",
           used_total, used_count, free_total, free_count);
    printf("    最大空闲块 = %d KB, 外部碎片度 = %.2f%%\n",
           largest_free, frag * 100);
}
