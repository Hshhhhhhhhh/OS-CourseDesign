#include "fs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static FileSystem g_fs;
static const char *g_image = "disk.img";

static void print_help(void)
{
    printf("\n  命令列表:\n");
    printf("    ls   [path]              列出目录\n");
    printf("    cd   <path>              切换目录\n");
    printf("    pwd                      显示当前路径\n");
    printf("    mkdir <path>             创建目录\n");
    printf("    rmdir <path>             删除空目录\n");
    printf("    touch <path>             创建空文件\n");
    printf("    rm    <path>             删除文件\n");
    printf("    write  <path> <text...>  覆盖写入文本\n");
    printf("    append <path> <text...>  追加文本\n");
    printf("    cat   <path>             显示文件内容\n");
    printf("    cp    <src> <dst>        复制文件\n");
    printf("    mv    <src> <dst>        移动/重命名\n");
    printf("    stat  <path>             显示 inode 信息\n");
    printf("    df                       显示空间使用情况\n");
    printf("    help                     本帮助\n");
    printf("    exit / quit              卸载并退出\n\n");
}

static void join_remaining(char *dst, size_t cap, char *saveptr)
{
    dst[0] = '\0';
    int first = 1;
    char *t;
    while ((t = strtok_r(NULL, " \t", &saveptr))) {
        if (!first) strncat(dst, " ", cap - strlen(dst) - 1);
        strncat(dst, t, cap - strlen(dst) - 1);
        first = 0;
    }
}

static int execute(char *line)
{
    size_t L = strlen(line);
    while (L > 0 && (line[L - 1] == '\n' || line[L - 1] == '\r')) line[--L] = '\0';
    if (L == 0) return 0;

    char *saveptr = NULL;
    char *cmd = strtok_r(line, " \t", &saveptr);
    if (!cmd) return 0;

    if (!strcmp(cmd, "exit") || !strcmp(cmd, "quit")) return 1;

    if (!strcmp(cmd, "help")) { print_help(); return 0; }
    if (!strcmp(cmd, "pwd"))  { fs_pwd(&g_fs); return 0; }
    if (!strcmp(cmd, "df"))   { fs_df(&g_fs);  return 0; }

    char *a = strtok_r(NULL, " \t", &saveptr);

    if (!strcmp(cmd, "ls"))    { fs_ls(&g_fs, a); return 0; }
    if (!strcmp(cmd, "cd"))    { if (!a) { printf("cd <path>\n"); return 0; } fs_cd(&g_fs, a); return 0; }
    if (!strcmp(cmd, "mkdir")) { if (!a) { printf("mkdir <path>\n"); return 0; } fs_mkdir(&g_fs, a); return 0; }
    if (!strcmp(cmd, "rmdir")) { if (!a) { printf("rmdir <path>\n"); return 0; } fs_rmdir(&g_fs, a); return 0; }
    if (!strcmp(cmd, "touch")) { if (!a) { printf("touch <path>\n"); return 0; } fs_touch(&g_fs, a); return 0; }
    if (!strcmp(cmd, "rm"))    { if (!a) { printf("rm <path>\n"); return 0; }    fs_rm   (&g_fs, a); return 0; }
    if (!strcmp(cmd, "stat"))  { if (!a) { printf("stat <path>\n"); return 0; }  fs_stat (&g_fs, a); return 0; }

    if (!strcmp(cmd, "cat")) {
        if (!a) { printf("cat <path>\n"); return 0; }
        static char buf[MAX_FILE_SIZE + 1];
        size_t got = 0;
        if (fs_read(&g_fs, a, buf, sizeof(buf) - 1, &got) >= 0) {
            buf[got] = '\0';
            fwrite(buf, 1, got, stdout);
            if (got > 0 && buf[got - 1] != '\n') putchar('\n');
        }
        return 0;
    }

    if (!strcmp(cmd, "write") || !strcmp(cmd, "append")) {
        if (!a) { printf("%s <path> <text...>\n", cmd); return 0; }
        char text[MAX_FILE_SIZE];
        join_remaining(text, sizeof(text), saveptr);
        bool append = (strcmp(cmd, "append") == 0);
        int n = fs_write(&g_fs, a, text, strlen(text), append);
        if (n >= 0) printf("  写入 %d 字节%s\n", n, append ? " (追加)" : "");
        return 0;
    }

    if (!strcmp(cmd, "cp") || !strcmp(cmd, "mv")) {
        char *b = strtok_r(NULL, " \t", &saveptr);
        if (!a || !b) { printf("%s <src> <dst>\n", cmd); return 0; }
        if (!strcmp(cmd, "cp")) fs_cp(&g_fs, a, b);
        else                    fs_mv(&g_fs, a, b);
        return 0;
    }

    printf("未知命令: %s  (输入 help 查看)\n", cmd);
    return 0;
}

static void run_demo(void)
{
    printf("\n████████████████████████ 文件系统演示 ████████████████████████\n");
    char cmds[][96] = {
        "df",
        "mkdir /home",
        "mkdir /home/student",
        "mkdir /tmp",
        "ls /",
        "cd /home/student",
        "pwd",
        "touch hello.txt",
        "write hello.txt Hello, OS course design!",
        "append hello.txt -- by Huang Shuohan",
        "cat hello.txt",
        "stat hello.txt",
        "cp hello.txt /tmp",
        "ls /tmp",
        "cd /",
        "ls /home/student",
        "mv /tmp/hello.txt /tmp/greeting.txt",
        "ls /tmp",
        "rm /tmp/greeting.txt",
        "rmdir /tmp",
        "ls /",
        "df",
    };
    int n = sizeof(cmds) / sizeof(cmds[0]);
    for (int i = 0; i < n; ++i) {
        printf("\n[%-25s]> %s\n", g_fs.cwd_path, cmds[i]);
        char tmp[96]; strcpy(tmp, cmds[i]);
        if (execute(tmp)) break;
    }
}

int main(int argc, char *argv[])
{
    printf("\n╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║          简易类 Unix 文件系统 (MyFS Shell)                      ║\n");
    printf("║            基础部分 (4) · OS 课程设计                            ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");

    int demo = 0;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--demo"))      demo = 1;
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            printf("用法: %s [<image>] [--demo]\n", argv[0]); return 0;
        } else g_image = argv[i];
    }

    if (fs_mount(&g_fs, g_image) < 0) return 1;

    if (demo) {
        run_demo();
        fs_umount(&g_fs);
        return 0;
    }

    print_help();
    char line[1024];
    while (1) {
        printf("[%s]$ ", g_fs.cwd_path);
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        if (execute(line)) break;
    }
    fs_umount(&g_fs);
    printf("[umount] 已卸载并保存 %s\n", g_image);
    return 0;
}
