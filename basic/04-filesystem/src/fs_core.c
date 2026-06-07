#include "fs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <time.h>

static inline int bm_get(const uint8_t *bm, int i)  { return (bm[i >> 3] >> (i & 7)) & 1; }
static inline void bm_set(uint8_t *bm, int i)       { bm[i >> 3] |=  (1u << (i & 7)); }
static inline void bm_clr(uint8_t *bm, int i)       { bm[i >> 3] &= ~(1u << (i & 7)); }

static int read_block(FileSystem *fs, uint32_t bno, void *buf)
{
    if (lseek(fs->fd, (off_t)bno * BLOCK_SIZE, SEEK_SET) < 0) return -1;
    ssize_t r = read(fs->fd, buf, BLOCK_SIZE);
    return (r == BLOCK_SIZE) ? 0 : -1;
}

static int write_block(FileSystem *fs, uint32_t bno, const void *buf)
{
    if (lseek(fs->fd, (off_t)bno * BLOCK_SIZE, SEEK_SET) < 0) return -1;
    ssize_t w = write(fs->fd, buf, BLOCK_SIZE);
    return (w == BLOCK_SIZE) ? 0 : -1;
}

int fs_sync(FileSystem *fs)
{
    uint8_t blk[BLOCK_SIZE];
    memset(blk, 0, BLOCK_SIZE);
    memcpy(blk, &fs->sb, sizeof(fs->sb));
    if (write_block(fs, SUPERBLOCK_BLOCK, blk) < 0) return -1;
    if (write_block(fs, INODE_BITMAP_BLOCK, fs->inode_bitmap) < 0) return -1;
    if (write_block(fs, DATA_BITMAP_BLOCK,  fs->data_bitmap)  < 0) return -1;
    fsync(fs->fd);
    return 0;
}

int inode_read(FileSystem *fs, uint32_t ino, Inode *out)
{
    if (ino >= NUM_INODES) return -1;
    uint8_t blk[BLOCK_SIZE];
    uint32_t bno = INODE_TABLE_START + ino / INODES_PER_BLOCK;
    if (read_block(fs, bno, blk) < 0) return -1;
    memcpy(out, blk + (ino % INODES_PER_BLOCK) * sizeof(Inode), sizeof(Inode));
    return 0;
}

int inode_write(FileSystem *fs, uint32_t ino, const Inode *in)
{
    if (ino >= NUM_INODES) return -1;
    uint8_t blk[BLOCK_SIZE];
    uint32_t bno = INODE_TABLE_START + ino / INODES_PER_BLOCK;
    if (read_block(fs, bno, blk) < 0) return -1;
    memcpy(blk + (ino % INODES_PER_BLOCK) * sizeof(Inode), in, sizeof(Inode));
    return write_block(fs, bno, blk);
}

int alloc_inode(FileSystem *fs)
{
    for (uint32_t i = 0; i < fs->sb.total_inodes; ++i) {
        if (!bm_get(fs->inode_bitmap, i)) {
            bm_set(fs->inode_bitmap, i);
            fs->sb.free_inodes--;
            return (int)i;
        }
    }
    return -1;
}

void free_inode(FileSystem *fs, uint32_t ino)
{
    if (ino >= fs->sb.total_inodes) return;
    if (bm_get(fs->inode_bitmap, ino)) {
        bm_clr(fs->inode_bitmap, ino);
        fs->sb.free_inodes++;
    }
}

int alloc_block(FileSystem *fs)
{
    for (uint32_t i = fs->sb.data_block_start; i < fs->sb.total_blocks; ++i) {
        if (!bm_get(fs->data_bitmap, i)) {
            bm_set(fs->data_bitmap, i);
            fs->sb.free_blocks--;
            uint8_t zero[BLOCK_SIZE] = {0};
            write_block(fs, i, zero);
            return (int)i;
        }
    }
    return -1;
}

void free_block(FileSystem *fs, uint32_t bno)
{
    if (bno < fs->sb.data_block_start || bno >= fs->sb.total_blocks) return;
    if (bm_get(fs->data_bitmap, bno)) {
        bm_clr(fs->data_bitmap, bno);
        fs->sb.free_blocks++;
    }
}

int fs_mkfs(const char *path)
{
    int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) { perror("open"); return -1; }
    if (ftruncate(fd, (off_t)NUM_BLOCKS * BLOCK_SIZE) < 0) { perror("ftruncate"); close(fd); return -1; }

    uint8_t zero[BLOCK_SIZE] = {0};
    for (uint32_t i = 0; i < NUM_BLOCKS; ++i) {
        if (pwrite(fd, zero, BLOCK_SIZE, (off_t)i * BLOCK_SIZE) != BLOCK_SIZE) {
            perror("pwrite"); close(fd); return -1;
        }
    }

    FileSystem fs;
    memset(&fs, 0, sizeof(fs));
    fs.fd = fd;
    fs.sb.magic              = MAGIC_NUMBER;
    fs.sb.total_blocks       = NUM_BLOCKS;
    fs.sb.total_inodes       = NUM_INODES;
    fs.sb.inode_bitmap_block = INODE_BITMAP_BLOCK;
    fs.sb.data_bitmap_block  = DATA_BITMAP_BLOCK;
    fs.sb.inode_table_start  = INODE_TABLE_START;
    fs.sb.data_block_start   = DATA_BLOCK_START;
    fs.sb.block_size         = BLOCK_SIZE;
    fs.sb.free_blocks        = NUM_BLOCKS - DATA_BLOCK_START;
    fs.sb.free_inodes        = NUM_INODES;
    fs.sb.root_inode         = 0;

    for (uint32_t i = 0; i < DATA_BLOCK_START; ++i) bm_set(fs.data_bitmap, i);

    int root_ino = alloc_inode(&fs);
    if (root_ino != 0) { fprintf(stderr, "根 inode 应为 0\n"); close(fd); return -1; }

    Inode root;
    memset(&root, 0, sizeof(root));
    root.type       = INODE_DIR;
    root.link_count = 1;
    root.size       = 0;
    root.ctime = root.mtime = (uint32_t)time(NULL);
    if (inode_write(&fs, 0, &root) < 0) { close(fd); return -1; }

    if (fs_sync(&fs) < 0) { close(fd); return -1; }
    close(fd);
    printf("[mkfs] 已格式化 %s (%u 块 × %u B = %u KB, %u inodes)\n",
           path, NUM_BLOCKS, BLOCK_SIZE,
           NUM_BLOCKS * BLOCK_SIZE / 1024, NUM_INODES);
    return 0;
}

int fs_mount(FileSystem *fs, const char *path)
{
    if (access(path, F_OK) != 0) {
        if (fs_mkfs(path) < 0) return -1;
    }
    memset(fs, 0, sizeof(*fs));
    fs->fd = open(path, O_RDWR);
    if (fs->fd < 0) { perror("open"); return -1; }

    uint8_t blk[BLOCK_SIZE];
    if (read_block(fs, SUPERBLOCK_BLOCK, blk) < 0) return -1;
    memcpy(&fs->sb, blk, sizeof(fs->sb));
    if (fs->sb.magic != MAGIC_NUMBER) {
        fprintf(stderr, "magic 不匹配,文件已损坏。重新 mkfs ...\n");
        close(fs->fd);
        if (fs_mkfs(path) < 0) return -1;
        fs->fd = open(path, O_RDWR);
        if (read_block(fs, SUPERBLOCK_BLOCK, blk) < 0) return -1;
        memcpy(&fs->sb, blk, sizeof(fs->sb));
    }
    if (read_block(fs, INODE_BITMAP_BLOCK, fs->inode_bitmap) < 0) return -1;
    if (read_block(fs, DATA_BITMAP_BLOCK,  fs->data_bitmap)  < 0) return -1;

    fs->cwd_inode = fs->sb.root_inode;
    strcpy(fs->cwd_path, "/");
    printf("[mount] 已挂载 %s  (free: %u blocks / %u inodes)\n",
           path, fs->sb.free_blocks, fs->sb.free_inodes);
    return 0;
}

int fs_umount(FileSystem *fs)
{
    if (fs->fd >= 0) {
        fs_sync(fs);
        close(fs->fd);
        fs->fd = -1;
    }
    return 0;
}

static int dir_read_block(FileSystem *fs, const Inode *dir, int slot_in_block, uint32_t blk_idx, DirEntry *e)
{
    if (blk_idx >= DIRECT_BLOCKS || dir->blocks[blk_idx] == 0) return -1;
    uint8_t buf[BLOCK_SIZE];
    if (read_block(fs, dir->blocks[blk_idx], buf) < 0) return -1;
    memcpy(e, buf + slot_in_block * DIRENT_SIZE, DIRENT_SIZE);
    return 0;
}

static int dir_write_entry(FileSystem *fs, Inode *dir, uint32_t dir_ino,
                           uint32_t blk_idx, int slot, const DirEntry *e)
{
    uint8_t buf[BLOCK_SIZE];
    if (dir->blocks[blk_idx] == 0) {
        int b = alloc_block(fs);
        if (b < 0) return -1;
        dir->blocks[blk_idx] = (uint32_t)b;
        memset(buf, 0, BLOCK_SIZE);
    } else {
        if (read_block(fs, dir->blocks[blk_idx], buf) < 0) return -1;
    }
    memcpy(buf + slot * DIRENT_SIZE, e, DIRENT_SIZE);
    if (write_block(fs, dir->blocks[blk_idx], buf) < 0) return -1;
    return inode_write(fs, dir_ino, dir);
}

int dir_lookup(FileSystem *fs, uint32_t dir_ino, const char *name,
               uint32_t *out_blk_idx, int *out_slot)
{
    Inode dir;
    if (inode_read(fs, dir_ino, &dir) < 0 || dir.type != INODE_DIR) return -1;

    uint32_t total_slots = (dir.size + DIRENT_SIZE - 1) / DIRENT_SIZE;
    for (uint32_t s = 0; s < total_slots; ++s) {
        uint32_t b = s / DIRENTS_PER_BLOCK;
        int      slot_in = (int)(s % DIRENTS_PER_BLOCK);
        DirEntry e;
        if (dir_read_block(fs, &dir, slot_in, b, &e) < 0) continue;
        if (e.inode != 0 && strncmp(e.name, name, MAX_FILENAME) == 0) {
            if (out_blk_idx) *out_blk_idx = b;
            if (out_slot)    *out_slot    = slot_in;
            return (int)e.inode;
        }
    }
    return -1;
}

int dir_add_entry(FileSystem *fs, uint32_t dir_ino, const char *name, uint32_t target_ino)
{
    Inode dir;
    if (inode_read(fs, dir_ino, &dir) < 0 || dir.type != INODE_DIR) return -1;

    uint32_t total_slots = (dir.size + DIRENT_SIZE - 1) / DIRENT_SIZE;
    for (uint32_t s = 0; s < total_slots; ++s) {
        uint32_t b = s / DIRENTS_PER_BLOCK;
        int      slot_in = (int)(s % DIRENTS_PER_BLOCK);
        DirEntry e;
        if (dir_read_block(fs, &dir, slot_in, b, &e) == 0 && e.inode == 0) {
            DirEntry ne;
            memset(&ne, 0, sizeof(ne));
            strncpy(ne.name, name, MAX_FILENAME - 1);
            ne.inode = target_ino;
            return dir_write_entry(fs, &dir, dir_ino, b, slot_in, &ne);
        }
    }

    uint32_t new_slot = total_slots;
    uint32_t b = new_slot / DIRENTS_PER_BLOCK;
    int      slot_in = (int)(new_slot % DIRENTS_PER_BLOCK);
    if (b >= DIRECT_BLOCKS) { fprintf(stderr, "目录已满\n"); return -1; }

    DirEntry ne; memset(&ne, 0, sizeof(ne));
    strncpy(ne.name, name, MAX_FILENAME - 1);
    ne.inode = target_ino;

    dir.size  = (new_slot + 1) * DIRENT_SIZE;
    dir.mtime = (uint32_t)time(NULL);
    return dir_write_entry(fs, &dir, dir_ino, b, slot_in, &ne);
}

int dir_remove_entry(FileSystem *fs, uint32_t dir_ino, const char *name)
{
    uint32_t blk_idx; int slot;
    int ino = dir_lookup(fs, dir_ino, name, &blk_idx, &slot);
    if (ino < 0) return -1;

    Inode dir;
    if (inode_read(fs, dir_ino, &dir) < 0) return -1;
    DirEntry e; memset(&e, 0, sizeof(e));
    if (dir_write_entry(fs, &dir, dir_ino, blk_idx, slot, &e) < 0) return -1;
    return ino;
}

typedef bool (*dir_walk_cb)(const DirEntry *e, void *opaque);
void dir_walk(FileSystem *fs, uint32_t dir_ino, dir_walk_cb cb, void *opaque)
{
    Inode dir;
    if (inode_read(fs, dir_ino, &dir) < 0 || dir.type != INODE_DIR) return;
    uint32_t total_slots = (dir.size + DIRENT_SIZE - 1) / DIRENT_SIZE;
    for (uint32_t s = 0; s < total_slots; ++s) {
        uint32_t b = s / DIRENTS_PER_BLOCK;
        int      slot_in = (int)(s % DIRENTS_PER_BLOCK);
        DirEntry e;
        if (dir_read_block(fs, &dir, slot_in, b, &e) == 0 && e.inode != 0) {
            if (!cb(&e, opaque)) return;
        }
    }
}

int path_resolve(FileSystem *fs, const char *path, uint32_t *out_ino);

int path_resolve_parent(FileSystem *fs, const char *path,
                        uint32_t *out_parent, char *out_name, size_t name_cap)
{
    if (path == NULL || path[0] == '\0') return -1;

    const char *slash = strrchr(path, '/');
    char        parent_buf[256];
    const char *name;
    if (slash == NULL) {
        strcpy(parent_buf, ".");
        name = path;
    } else if (slash == path) {
        strcpy(parent_buf, "/");
        name = slash + 1;
    } else {
        size_t plen = (size_t)(slash - path);
        if (plen >= sizeof(parent_buf)) return -1;
        memcpy(parent_buf, path, plen);
        parent_buf[plen] = '\0';
        name = slash + 1;
    }
    if (name[0] == '\0' || strlen(name) >= name_cap) return -1;

    if (path_resolve(fs, parent_buf, out_parent) < 0) return -1;
    strncpy(out_name, name, name_cap - 1);
    out_name[name_cap - 1] = '\0';
    return 0;
}

int path_resolve(FileSystem *fs, const char *path, uint32_t *out_ino)
{
    uint32_t cur;
    if (path[0] == '/') { cur = fs->sb.root_inode; path++; }
    else                  cur = fs->cwd_inode;

    char buf[256];
    strncpy(buf, path, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char *saveptr = NULL;
    char *tok = strtok_r(buf, "/", &saveptr);
    while (tok) {
        if (strcmp(tok, ".") == 0) {
            /* skip */
        } else if (strcmp(tok, "..") == 0) {
            uint32_t blk_idx; int slot;
            int p = dir_lookup(fs, cur, "..", &blk_idx, &slot);
            if (p < 0) {
                if (cur == fs->sb.root_inode) { /* root stays */ }
                else return -1;
            } else cur = (uint32_t)p;
        } else {
            uint32_t blk_idx; int slot;
            int next = dir_lookup(fs, cur, tok, &blk_idx, &slot);
            if (next < 0) return -1;
            cur = (uint32_t)next;
        }
        tok = strtok_r(NULL, "/", &saveptr);
    }
    *out_ino = cur;
    return 0;
}
