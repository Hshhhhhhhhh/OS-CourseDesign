#ifndef FS_H
#define FS_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#define BLOCK_SIZE        512
#define NUM_BLOCKS        2048
#define NUM_INODES        128
#define INODES_PER_BLOCK  4
#define INODE_TABLE_BLOCKS (NUM_INODES / INODES_PER_BLOCK)

#define SUPERBLOCK_BLOCK    0
#define INODE_BITMAP_BLOCK  1
#define DATA_BITMAP_BLOCK   2
#define INODE_TABLE_START   3
#define DATA_BLOCK_START    (INODE_TABLE_START + INODE_TABLE_BLOCKS)

#define DIRECT_BLOCKS       12
#define MAX_FILE_SIZE       (DIRECT_BLOCKS * BLOCK_SIZE)

#define MAX_FILENAME        28
#define DIRENT_SIZE         32
#define DIRENTS_PER_BLOCK   (BLOCK_SIZE / DIRENT_SIZE)

#define INODE_FREE          0
#define INODE_FILE          1
#define INODE_DIR           2

#define MAGIC_NUMBER        0x46535F4F

#pragma pack(push, 1)

typedef struct {
    uint32_t magic;
    uint32_t total_blocks;
    uint32_t total_inodes;
    uint32_t inode_bitmap_block;
    uint32_t data_bitmap_block;
    uint32_t inode_table_start;
    uint32_t data_block_start;
    uint32_t block_size;
    uint32_t free_blocks;
    uint32_t free_inodes;
    uint32_t root_inode;
    uint8_t  pad[BLOCK_SIZE - 11 * sizeof(uint32_t)];
} Superblock;

typedef struct {
    uint16_t type;
    uint16_t link_count;
    uint32_t size;
    uint32_t blocks[DIRECT_BLOCKS];
    uint32_t ctime;
    uint32_t mtime;
    uint8_t  pad[128 - (4 + 4 + DIRECT_BLOCKS * 4 + 4 + 4)];
} Inode;

typedef struct {
    char     name[MAX_FILENAME];
    uint32_t inode;
} DirEntry;

#pragma pack(pop)

typedef struct {
    int        fd;
    Superblock sb;
    uint8_t    inode_bitmap[BLOCK_SIZE];
    uint8_t    data_bitmap [BLOCK_SIZE];
    uint32_t   cwd_inode;
    char       cwd_path[256];
} FileSystem;

int  fs_mkfs(const char *path);
int  fs_mount(FileSystem *fs, const char *path);
int  fs_umount(FileSystem *fs);

int  fs_mkdir (FileSystem *fs, const char *path);
int  fs_rmdir (FileSystem *fs, const char *path);
int  fs_touch (FileSystem *fs, const char *path);
int  fs_rm    (FileSystem *fs, const char *path);
int  fs_write (FileSystem *fs, const char *path, const void *data, size_t size, bool append);
int  fs_read  (FileSystem *fs, const char *path, void *buf, size_t bufsize, size_t *out_size);
int  fs_cd    (FileSystem *fs, const char *path);
int  fs_ls    (FileSystem *fs, const char *path);
int  fs_stat  (FileSystem *fs, const char *path);
int  fs_cp    (FileSystem *fs, const char *src, const char *dst);
int  fs_mv    (FileSystem *fs, const char *src, const char *dst);
void fs_pwd   (FileSystem *fs);
void fs_df    (FileSystem *fs);

#endif
