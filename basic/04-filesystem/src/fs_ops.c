#include "fs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

extern int  fs_sync(FileSystem *fs);
extern int  inode_read (FileSystem *fs, uint32_t ino, Inode *out);
extern int  inode_write(FileSystem *fs, uint32_t ino, const Inode *in);
extern int  alloc_inode(FileSystem *fs);
extern void free_inode (FileSystem *fs, uint32_t ino);
extern int  alloc_block(FileSystem *fs);
extern void free_block (FileSystem *fs, uint32_t bno);
extern int  dir_lookup     (FileSystem *fs, uint32_t dir_ino, const char *name,
                            uint32_t *blk_idx, int *slot);
extern int  dir_add_entry  (FileSystem *fs, uint32_t dir_ino, const char *name, uint32_t target);
extern int  dir_remove_entry(FileSystem *fs, uint32_t dir_ino, const char *name);
extern int  path_resolve       (FileSystem *fs, const char *path, uint32_t *out_ino);
extern int  path_resolve_parent(FileSystem *fs, const char *path,
                                uint32_t *out_parent, char *out_name, size_t name_cap);

static int read_block_local(FileSystem *fs, uint32_t bno, void *buf)
{
    if (lseek(fs->fd, (off_t)bno * BLOCK_SIZE, SEEK_SET) < 0) return -1;
    return read(fs->fd, buf, BLOCK_SIZE) == BLOCK_SIZE ? 0 : -1;
}
static int write_block_local(FileSystem *fs, uint32_t bno, const void *buf)
{
    if (lseek(fs->fd, (off_t)bno * BLOCK_SIZE, SEEK_SET) < 0) return -1;
    return write(fs->fd, buf, BLOCK_SIZE) == BLOCK_SIZE ? 0 : -1;
}

int fs_mkdir(FileSystem *fs, const char *path)
{
    uint32_t parent;
    char     name[MAX_FILENAME];
    if (path_resolve_parent(fs, path, &parent, name, sizeof(name)) < 0) {
        fprintf(stderr, "mkdir: 路径无效: %s\n", path); return -1;
    }
    uint32_t bi; int slot;
    if (dir_lookup(fs, parent, name, &bi, &slot) >= 0) {
        fprintf(stderr, "mkdir: 已存在: %s\n", path); return -1;
    }

    int new_ino = alloc_inode(fs);
    if (new_ino < 0) { fprintf(stderr, "mkdir: inode 用尽\n"); return -1; }

    Inode ni; memset(&ni, 0, sizeof(ni));
    ni.type = INODE_DIR; ni.link_count = 1;
    ni.size = 0;
    ni.ctime = ni.mtime = (uint32_t)time(NULL);
    if (inode_write(fs, (uint32_t)new_ino, &ni) < 0) return -1;

    if (dir_add_entry(fs, (uint32_t)new_ino, "..", parent) < 0) {
        free_inode(fs, (uint32_t)new_ino); return -1;
    }
    if (dir_add_entry(fs, parent, name, (uint32_t)new_ino) < 0) {
        free_inode(fs, (uint32_t)new_ino); return -1;
    }
    fs_sync(fs);
    return 0;
}

int fs_rmdir(FileSystem *fs, const char *path)
{
    uint32_t parent;
    char     name[MAX_FILENAME];
    if (path_resolve_parent(fs, path, &parent, name, sizeof(name)) < 0) {
        fprintf(stderr, "rmdir: 路径无效\n"); return -1;
    }
    uint32_t bi; int slot;
    int ino = dir_lookup(fs, parent, name, &bi, &slot);
    if (ino < 0) { fprintf(stderr, "rmdir: 不存在\n"); return -1; }

    Inode ti; if (inode_read(fs, (uint32_t)ino, &ti) < 0) return -1;
    if (ti.type != INODE_DIR) { fprintf(stderr, "rmdir: 不是目录\n"); return -1; }

    int   non_empty = 0;
    Inode dir = ti;
    uint32_t total_slots = (dir.size + DIRENT_SIZE - 1) / DIRENT_SIZE;
    for (uint32_t s = 0; s < total_slots; ++s) {
        uint32_t b = s / DIRENTS_PER_BLOCK;
        int      slot_in = (int)(s % DIRENTS_PER_BLOCK);
        if (dir.blocks[b] == 0) continue;
        uint8_t buf[BLOCK_SIZE];
        if (read_block_local(fs, dir.blocks[b], buf) < 0) return -1;
        DirEntry e; memcpy(&e, buf + slot_in * DIRENT_SIZE, DIRENT_SIZE);
        if (e.inode != 0 && strcmp(e.name, "..") != 0) { non_empty = 1; break; }
    }
    if (non_empty) { fprintf(stderr, "rmdir: 目录非空\n"); return -1; }

    for (int i = 0; i < DIRECT_BLOCKS; ++i)
        if (ti.blocks[i]) free_block(fs, ti.blocks[i]);
    free_inode(fs, (uint32_t)ino);
    dir_remove_entry(fs, parent, name);
    fs_sync(fs);
    return 0;
}

int fs_touch(FileSystem *fs, const char *path)
{
    uint32_t parent;
    char     name[MAX_FILENAME];
    if (path_resolve_parent(fs, path, &parent, name, sizeof(name)) < 0) {
        fprintf(stderr, "touch: 路径无效\n"); return -1;
    }
    uint32_t bi; int slot;
    if (dir_lookup(fs, parent, name, &bi, &slot) >= 0) {
        int ino = dir_lookup(fs, parent, name, &bi, &slot);
        Inode i; inode_read(fs, ino, &i);
        i.mtime = (uint32_t)time(NULL);
        inode_write(fs, ino, &i);
        return 0;
    }
    int ino = alloc_inode(fs);
    if (ino < 0) { fprintf(stderr, "touch: inode 用尽\n"); return -1; }
    Inode ni; memset(&ni, 0, sizeof(ni));
    ni.type = INODE_FILE; ni.link_count = 1; ni.size = 0;
    ni.ctime = ni.mtime = (uint32_t)time(NULL);
    inode_write(fs, ino, &ni);
    if (dir_add_entry(fs, parent, name, (uint32_t)ino) < 0) {
        free_inode(fs, ino); return -1;
    }
    fs_sync(fs);
    return 0;
}

int fs_rm(FileSystem *fs, const char *path)
{
    uint32_t parent; char name[MAX_FILENAME];
    if (path_resolve_parent(fs, path, &parent, name, sizeof(name)) < 0) return -1;
    uint32_t bi; int slot;
    int ino = dir_lookup(fs, parent, name, &bi, &slot);
    if (ino < 0) { fprintf(stderr, "rm: 不存在\n"); return -1; }

    Inode i; if (inode_read(fs, (uint32_t)ino, &i) < 0) return -1;
    if (i.type != INODE_FILE) { fprintf(stderr, "rm: 不是普通文件\n"); return -1; }
    for (int k = 0; k < DIRECT_BLOCKS; ++k)
        if (i.blocks[k]) free_block(fs, i.blocks[k]);
    free_inode(fs, (uint32_t)ino);
    dir_remove_entry(fs, parent, name);
    fs_sync(fs);
    return 0;
}

int fs_write(FileSystem *fs, const char *path, const void *data, size_t size, bool append)
{
    if (size > MAX_FILE_SIZE) {
        fprintf(stderr, "write: 文件超过最大大小 %u\n", (unsigned)MAX_FILE_SIZE);
        return -1;
    }
    uint32_t ino;
    if (path_resolve(fs, path, &ino) < 0) {
        if (fs_touch(fs, path) < 0) return -1;
        if (path_resolve(fs, path, &ino) < 0) return -1;
    }
    Inode i; if (inode_read(fs, ino, &i) < 0) return -1;
    if (i.type != INODE_FILE) { fprintf(stderr, "write: 不是文件\n"); return -1; }

    size_t   start = append ? i.size : 0;
    size_t   total = start + size;
    if (total > MAX_FILE_SIZE) {
        fprintf(stderr, "write: 写入将超过最大文件大小\n"); return -1;
    }

    if (!append) {
        for (int k = 0; k < DIRECT_BLOCKS; ++k) {
            if (i.blocks[k]) { free_block(fs, i.blocks[k]); i.blocks[k] = 0; }
        }
    }

    const uint8_t *src = (const uint8_t *)data;
    size_t  written = 0;
    while (written < size) {
        size_t pos     = start + written;
        int    blk_idx = (int)(pos / BLOCK_SIZE);
        size_t off     = pos % BLOCK_SIZE;
        size_t to_w    = BLOCK_SIZE - off;
        if (to_w > size - written) to_w = size - written;

        if (i.blocks[blk_idx] == 0) {
            int b = alloc_block(fs);
            if (b < 0) { fprintf(stderr, "write: 数据块用尽\n"); return -1; }
            i.blocks[blk_idx] = (uint32_t)b;
        }
        uint8_t buf[BLOCK_SIZE];
        if (read_block_local(fs, i.blocks[blk_idx], buf) < 0) return -1;
        memcpy(buf + off, src + written, to_w);
        if (write_block_local(fs, i.blocks[blk_idx], buf) < 0) return -1;
        written += to_w;
    }
    i.size  = (uint32_t)total;
    i.mtime = (uint32_t)time(NULL);
    inode_write(fs, ino, &i);
    fs_sync(fs);
    return (int)written;
}

int fs_read(FileSystem *fs, const char *path, void *buf, size_t bufsize, size_t *out_size)
{
    uint32_t ino;
    if (path_resolve(fs, path, &ino) < 0) { fprintf(stderr, "read: 不存在\n"); return -1; }
    Inode i; if (inode_read(fs, ino, &i) < 0) return -1;
    if (i.type != INODE_FILE) { fprintf(stderr, "read: 不是文件\n"); return -1; }

    size_t need = i.size < bufsize ? i.size : bufsize;
    size_t done = 0;
    uint8_t *dst = (uint8_t *)buf;
    while (done < need) {
        int    blk_idx = (int)(done / BLOCK_SIZE);
        size_t off     = done % BLOCK_SIZE;
        size_t to_r    = BLOCK_SIZE - off;
        if (to_r > need - done) to_r = need - done;
        uint8_t blk[BLOCK_SIZE];
        if (read_block_local(fs, i.blocks[blk_idx], blk) < 0) return -1;
        memcpy(dst + done, blk + off, to_r);
        done += to_r;
    }
    if (out_size) *out_size = need;
    return (int)done;
}

int fs_cd(FileSystem *fs, const char *path)
{
    uint32_t ino;
    if (path_resolve(fs, path, &ino) < 0) { fprintf(stderr, "cd: 不存在: %s\n", path); return -1; }
    Inode i; if (inode_read(fs, ino, &i) < 0) return -1;
    if (i.type != INODE_DIR) { fprintf(stderr, "cd: 不是目录\n"); return -1; }
    fs->cwd_inode = ino;

    char new_path[768];
    if (path[0] == '/') {
        strncpy(new_path, path, sizeof(new_path) - 1);
        new_path[sizeof(new_path) - 1] = '\0';
    } else {
        snprintf(new_path, sizeof(new_path), "%s%s%s",
                 fs->cwd_path,
                 (strcmp(fs->cwd_path, "/") == 0) ? "" : "/",
                 path);
    }

    char  out[256] = "/";
    char *parts[64]; int np = 0;
    char *saveptr = NULL;
    char  buf[256]; strncpy(buf, new_path, sizeof(buf) - 1); buf[sizeof(buf)-1]=0;
    char *tok = strtok_r(buf, "/", &saveptr);
    while (tok) {
        if (strcmp(tok, ".") == 0) {}
        else if (strcmp(tok, "..") == 0) { if (np > 0) np--; }
        else parts[np++] = tok;
        tok = strtok_r(NULL, "/", &saveptr);
    }
    out[1] = '\0';
    for (int k = 0; k < np; ++k) {
        if (k > 0) strcat(out, "/");
        else if (out[strlen(out) - 1] != '/') strcat(out, "/");
        strncat(out, parts[k], sizeof(out) - strlen(out) - 1);
    }
    if (out[0] == '\0') strcpy(out, "/");
    strcpy(fs->cwd_path, out);
    return 0;
}

void fs_pwd(FileSystem *fs) { printf("%s\n", fs->cwd_path); }

static const char *type_str(uint16_t t) { return t == INODE_DIR ? "DIR " : t == INODE_FILE ? "FILE" : "?   "; }

int fs_ls(FileSystem *fs, const char *path)
{
    uint32_t dir_ino;
    if (path == NULL || path[0] == '\0') dir_ino = fs->cwd_inode;
    else if (path_resolve(fs, path, &dir_ino) < 0) {
        fprintf(stderr, "ls: 路径不存在\n"); return -1;
    }

    Inode dir; if (inode_read(fs, dir_ino, &dir) < 0) return -1;
    if (dir.type != INODE_DIR) {
        printf("  %-4s %5u  %s\n", type_str(dir.type), dir.size, path);
        return 0;
    }

    printf("  类型 大小   修改时间             名称\n");
    printf("  ---- ------ -------------------- --------\n");

    uint32_t total_slots = (dir.size + DIRENT_SIZE - 1) / DIRENT_SIZE;
    for (uint32_t s = 0; s < total_slots; ++s) {
        uint32_t b = s / DIRENTS_PER_BLOCK;
        int      slot_in = (int)(s % DIRENTS_PER_BLOCK);
        if (dir.blocks[b] == 0) continue;
        uint8_t buf[BLOCK_SIZE];
        if (read_block_local(fs, dir.blocks[b], buf) < 0) continue;
        DirEntry e; memcpy(&e, buf + slot_in * DIRENT_SIZE, DIRENT_SIZE);
        if (e.inode == 0) continue;
        if (strcmp(e.name, "..") == 0) continue;
        Inode ti; if (inode_read(fs, e.inode, &ti) < 0) continue;
        time_t t = ti.mtime;
        struct tm *lt = localtime(&t);
        char tbuf[32];
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", lt);
        printf("  %s %6u %s %s%s\n",
               type_str(ti.type), ti.size, tbuf, e.name,
               ti.type == INODE_DIR ? "/" : "");
    }
    return 0;
}

int fs_stat(FileSystem *fs, const char *path)
{
    uint32_t ino;
    if (path_resolve(fs, path, &ino) < 0) { fprintf(stderr, "stat: 不存在\n"); return -1; }
    Inode i; if (inode_read(fs, ino, &i) < 0) return -1;
    time_t ct = i.ctime, mt = i.mtime;
    char cb[32], mb[32];
    strftime(cb, sizeof(cb), "%Y-%m-%d %H:%M:%S", localtime(&ct));
    strftime(mb, sizeof(mb), "%Y-%m-%d %H:%M:%S", localtime(&mt));
    int n_blocks = 0;
    for (int k = 0; k < DIRECT_BLOCKS; ++k) if (i.blocks[k]) n_blocks++;
    printf("  路径   : %s\n", path);
    printf("  inode  : %u\n", ino);
    printf("  类型   : %s\n", type_str(i.type));
    printf("  大小   : %u 字节\n", i.size);
    printf("  数据块 : %d 块 [", n_blocks);
    for (int k = 0; k < DIRECT_BLOCKS; ++k) if (i.blocks[k]) printf(" %u", i.blocks[k]);
    printf(" ]\n");
    printf("  创建于 : %s\n", cb);
    printf("  修改于 : %s\n", mb);
    return 0;
}

void fs_df(FileSystem *fs)
{
    uint32_t total_data = fs->sb.total_blocks - fs->sb.data_block_start;
    uint32_t used_data  = total_data - fs->sb.free_blocks;
    uint32_t used_inode = fs->sb.total_inodes - fs->sb.free_inodes;
    printf("  数据块 : 共 %u, 已用 %u, 空闲 %u  (%.1f%% 使用)\n",
           total_data, used_data, fs->sb.free_blocks,
           100.0 * used_data / total_data);
    printf("  inode  : 共 %u, 已用 %u, 空闲 %u  (%.1f%% 使用)\n",
           fs->sb.total_inodes, used_inode, fs->sb.free_inodes,
           100.0 * used_inode / fs->sb.total_inodes);
    printf("  容量   : %u KB (块大小 %u B)\n",
           fs->sb.total_blocks * fs->sb.block_size / 1024, fs->sb.block_size);
}

int fs_cp(FileSystem *fs, const char *src, const char *dst)
{
    uint32_t sino;
    if (path_resolve(fs, src, &sino) < 0) { fprintf(stderr, "cp: src 不存在\n"); return -1; }
    Inode si; inode_read(fs, sino, &si);
    if (si.type != INODE_FILE) { fprintf(stderr, "cp: 仅支持文件\n"); return -1; }

    static uint8_t buf[MAX_FILE_SIZE];
    size_t got = 0;
    if (fs_read(fs, src, buf, sizeof(buf), &got) < 0) return -1;

    char real_dst[256];
    uint32_t dino;
    if (path_resolve(fs, dst, &dino) == 0) {
        Inode di; inode_read(fs, dino, &di);
        if (di.type == INODE_DIR) {
            const char *base = strrchr(src, '/'); base = base ? base + 1 : src;
            snprintf(real_dst, sizeof(real_dst), "%s/%s", dst, base);
            dst = real_dst;
        }
    }

    if (fs_touch(fs, dst) < 0) return -1;
    if (fs_write(fs, dst, buf, got, false) < 0) return -1;
    return (int)got;
}

int fs_mv(FileSystem *fs, const char *src, const char *dst)
{
    if (fs_cp(fs, src, dst) < 0) return -1;
    return fs_rm(fs, src);
}
