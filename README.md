# 操作系统课程设计

> **2023 计算机科学与技术 1 班** · 授课教师：杨灿
>
> 作者：**黄烁韩**（单人独立完成）
>
> 提交日期：2026 年 6 月

[![C11](https://img.shields.io/badge/C-11-blue)](https://en.cppreference.com/w/c/11)
[![GCC](https://img.shields.io/badge/GCC-12.3-green)](https://gcc.gnu.org/)
[![License](https://img.shields.io/badge/license-MIT-yellow)](LICENSE)
[![Lines](https://img.shields.io/badge/total-~4000%20lines-orange)](#)

---

## 目录

- [项目简介](#项目简介)
- [项目结构](#项目结构)
- [模块概览](#模块概览)
  - [01 — 处理机调度](#01--处理机调度)
  - [02 — 内存管理](#02--内存管理)
  - [03 — 进程同步与并发控制](#03--进程同步与并发控制)
  - [04 — 文件系统](#04--文件系统)
  - [扩展 — 调度算法改进与性能优化](#扩展--调度算法改进与性能优化)
- [快速开始](#快速开始)
- [构建与运行](#构建与运行)
- [技术栈](#技术栈)
- [实验报告](#实验报告)
- [参考资料](#参考资料)
- [许可](#许可)

---

## 项目简介

本项目为《操作系统》课程设计，严格按照 **"基础必做 (70%) + 自由扩展提升 (30%)"** 两级体系完成。全部代码使用 C 语言在 Linux 环境下编写，**零编译警告**（`-std=c11 -Wall -Wextra -O2`），每个模块均提供可一键运行的演示用例与测试脚本。

### 基础部分（4 个模块，全面超额完成）

| 模块 | 内容 | 实现 |
|------|------|------|
| 处理机调度 | ≥1 种算法 | **6 种**：FCFS / SJF / SRTF / RR / Priority × 2 |
| 内存管理 | 动态分区 + 页面置换 | **7 种**：FF/BF/WF + FIFO/LRU/OPT/Clock |
| 进程同步 | 经典同步问题 | **3 个**：生产者-消费者 / 读者-写者(写者优先) / 哲学家进餐 |
| 文件系统 | 目录管理模块 | **可持久化**类 Unix 文件系统，15 个 shell 命令 |

### 扩展部分（调度算法改进与性能优化）

在基础调度模块之上，实现了 3 种现代调度算法（**MLFQ / CFS / EDF**），构建了系统化的性能评估框架：4 类工作负载 × 5 种调度器 × 8 项指标，使用 Python + matplotlib 进行横向对比与可视化。

### 代码规模

| 模块 | C 源文件 | 头文件 | 代码行数 |
|------|----------|--------|----------|
| 01-scheduling | 6 | 1 | ~750 |
| 02-memory | 3 | 2 | ~700 |
| 03-sync | 5 | 1 | ~550 |
| 04-filesystem | 3 | 1 | ~850 |
| advanced | 8 | 1 | ~1200 |
| **合计** | **21** | **6** | **≈4000** |

---

## 项目结构

```
OS-CourseDesign/
├── basic/                          # 基础必做部分
│   ├── 01-scheduling/              # 处理机调度模拟器
│   │   ├── include/scheduler.h     #   通用结构 (PCB / 甘特图 / 结果)
│   │   ├── src/                    #   6 种算法 + 结果 + 工作负载 + 主程序
│   │   └── Makefile
│   ├── 02-memory/                  # 内存管理模拟器
│   │   ├── include/                #   partition.h / paging.h
│   │   ├── src/                    #   动态分区 + 页面置换 + 主程序
│   │   └── Makefile
│   ├── 03-sync/                    # 进程同步实验
│   │   ├── include/sync_common.h   #   日志 / 时间戳 / 线程工具
│   │   ├── src/                    #   3 大同步问题 + 主程序
│   │   └── Makefile
│   └── 04-filesystem/              # 简易类 Unix 文件系统
│       ├── include/fs.h            #   超级块 / inode / 目录项 / 接口
│       ├── src/                    #   核心 IO + 命令实现 + shell
│       └── Makefile
├── advanced/                       # 自由扩展部分
│   ├── include/sim.h               #   仿真引擎 / 任务模型 / 调度器接口
│   ├── src/                        #   5 种调度器 + sim + 工作负载 + bench
│   ├── plots/plot_results.py       #   matplotlib 绘图脚本
│   └── Makefile
├── report/                         # 课程设计报告
│   └── 实验报告.md
├── Makefile                        # 顶层一键构建
└── README.md
```

每个模块遵循统一约定：
- `include/` 存放头文件，`src/` 存放实现
- 独立的 `Makefile`，提供 `make` / `make clean` / `make demo` / `make test` 四个目标
- 主程序支持 **交互菜单 + 命令行直接运行 + 自动演示** 三种模式
- 统一编译选项 `-std=c11 -Wall -Wextra -O2`

---

## 模块概览

### 01 — 处理机调度

实现了 6 种调度算法，远超任务书"≥1 种"的要求：

| 算法 | 抢占性 | 选择策略 |
|------|--------|----------|
| FCFS | 否 | 按到达时间 |
| SJF (非抢占) | 否 | 已到达中服务时间最短 |
| **SRTF** (抢占 SJF) | 是 | 每 tick 选剩余时间最短 |
| **RR** (时间片轮转) | 是 | FIFO 队列 + 可调时间片 |
| Priority (非抢占) | 否 | 已到达中优先级最高 |
| Priority (抢占) | 是 | 每 tick 选优先级最高 |

**特性**：
- 通用 PCB 结构，统一 SchedResult 输出
- ASCII 甘特图自动缩放与合并
- 多算法横向对比，自动找各项最优
- 支持交互输入、文件加载、演示数据集三种工作模式

```bash
cd basic/01-scheduling && make && ./build/sched --demo
```

### 02 — 内存管理

分为两个独立子模块：

**动态分区管理 — 3 种策略：**

| 策略 | 规则 | 特点 |
|------|------|------|
| First Fit (FF) | 第一个能放下的 | 速度快 |
| Best Fit (BF) | 最小的够用分区 | 利用率高 |
| Worst Fit (WF) | 最大的空闲分区 | 剩余块更大 |

- 释放时**自动合并相邻空闲块**（前后双向）
- ASCII 内存布局图 + 外部碎片度统计

**页面置换 — 4 种算法：**

| 算法 | 思想 | 验证 |
|------|------|------|
| FIFO | 先进先出 | — |
| LRU | 最近最少使用 | — |
| **OPT** | 未来最远使用 | 与 Tanenbaum 教材标准答案完全一致 |
| Clock | 二次机会 | — |

经典 Tanenbaum 引用串（3 页框）：OPT 缺页 9 次 = 教材答案 ✓，排序符合理论 OPT < LRU < Clock < FIFO。

```bash
cd basic/02-memory && make && ./build/mem --demo
```

### 03 — 进程同步与并发控制

使用 POSIX `pthread` + `sem_t` + `mutex` 实现三个经典同步问题：

| 问题 | 核心技术 | 验证方式 |
|------|----------|----------|
| 生产者-消费者 | 经典三信号量 + 毒丸终止 | 生产 12 = 消费 12 ✓ |
| 读者-写者 | **写者优先**方案 | data = 写者数 × 轮数 ✓ |
| 哲学家进餐 | 资源分级法 (Dijkstra) | 持续 3s，无死锁 ✓ |

**工程化特性**：
- 全局日志互斥锁，防止多线程 printf 交错
- 带时间戳与线程标签的日志格式：`[  0.421s][P2] produce item=2005`
- 抖动睡眠制造真实并发交错

```bash
cd basic/03-sync && make && ./build/sync --all
```

### 04 — 文件系统

实现了一个**真实可持久化**的类 Unix 简易文件系统。整个文件系统存放在一个普通磁盘文件 `disk.img` 上，退出后重新挂载，所有内容完整保留。

**磁盘布局（1 MB，2048 块）：**

| 块号 | 内容 | 大小 |
|------|------|------|
| 0 | 超级块 | 512 B |
| 1 | inode 位图 | 512 B |
| 2 | 数据块位图 | 512 B |
| 3..34 | inode 表 (128 个) | 32 块 |
| 35..2047 | 数据区 | 2013 块 |

**支持的命令（15 个）：**

`ls` · `cd` · `pwd` · `mkdir` · `rmdir` · `touch` · `rm` · `write` · `append` · `cat` · `cp` · `mv` · `stat` · `df` · `help` · `exit`

- 支持绝对/相对路径、`.` 与 `..`
- inode 含 12 个直接块指针，单文件最大 6 KB
- 位图管理 inode 与数据块，空间自动回收

```bash
cd basic/04-filesystem && make && ./build/myfs --demo
```

### 扩展 — 调度算法改进与性能优化

构建统一的离散事件仿真引擎，所有调度器实现同一套钩子接口：

```c
typedef struct Scheduler {
    void (*init)      (Scheduler *, Simulator *);
    void (*on_arrive) (Scheduler *, Simulator *, Task *);
    Task*(*pick_next) (Scheduler *, Simulator *);
    void (*on_tick)   (Scheduler *, Simulator *);
} Scheduler;
```

**3 种现代调度算法：**

| 算法 | 来源 | 核心机制 |
|------|------|----------|
| **MLFQ** | OSTEP 教材 | 多级队列 + 时间片倍增 + 定期优先级 boost |
| **CFS** | Linux 内核 | vruntime + 权重 (nice_0_load / 1.25^prio) |
| **EDF** | 实时调度经典 | 绝对截止期最早优先 |

**性能评估框架：**
- **4 类负载**：cpu_heavy / io_heavy / mixed / realtime
- **8 项指标**：周转时间 · 等待时间 · 响应时间 · CPU 利用率 · 吞吐量 · 上下文切换 · **deadline 错过率** · **Jain 公平性指数**
- 同一随机种子保证各调度器跑完全一致的任务集
- Python + matplotlib 自动生成对比图表

```bash
cd advanced && make && ./build/bench
```

---

## 快速开始

### 环境要求

| 组件 | 最低版本 | 说明 |
|------|----------|------|
| GCC | ≥ 9.0 | C11 支持 |
| GNU Make | ≥ 4.0 | — |
| pthread | POSIX | 线程与信号量（系统自带） |
| Python | ≥ 3.6 | 仅扩展部分绘图需要（可选） |
| matplotlib | ≥ 3.0 | `pip3 install matplotlib`（可选） |

### 三步运行

```bash
# 1. 克隆仓库
git clone https://github.com/<username>/OS-CourseDesign.git
cd OS-CourseDesign

# 2. 一键构建全部模块
make all

# 3. 逐个运行演示
cd basic/01-scheduling && make demo    # 处理机调度
cd basic/02-memory     && make demo    # 内存管理
cd basic/03-sync       && make demo    # 进程同步
cd basic/04-filesystem && make demo    # 文件系统
cd advanced            && make demo    # 扩展评估 + 绘图
```

---

## 构建与运行

### 顶层 Makefile

```bash
make          # 构建全部模块
make basic    # 仅构建基础部分
make advanced # 仅构建扩展部分
make test     # 运行全部演示
make clean    # 清理构建产物
```

### 各模块命令

```bash
# 处理机调度 — 交互菜单 / 演示模式 / 从文件加载
cd basic/01-scheduling && make
./build/sched                        # 交互菜单
./build/sched --demo                 # 运行全部算法并对比
./build/sched --file data.txt        # 从文件加载进程
./build/sched --quantum 4 --demo     # 指定 RR 时间片

# 内存管理 — 动态分区 + 页面置换
cd basic/02-memory && make
./build/mem --demo                   # 全部演示
./build/mem --partition              # 仅动态分区
./build/mem --paging                 # 仅页面置换

# 进程同步 — 参数可调的命令行模式
cd basic/03-sync && make
./build/sync --all                   # 顺序跑全部
./build/sync --pc 2 3 12 5           # 2生产者 3消费者 12项 缓冲=5
./build/sync --rw 3 2 3              # 3读者 2写者 每人3轮
./build/sync --dp 5                  # 哲学家持续5秒

# 文件系统 — 交互式 shell / 自动演示
cd basic/04-filesystem && make
./build/myfs                         # 交互式 shell (disk.img)
./build/myfs mydisk.img              # 指定磁盘镜像
./build/myfs --demo                  # 自动演示

# 扩展评估 — 性能基准测试
cd advanced && make
./build/bench                        # 默认参数运行
./build/bench --csv out.csv --seed 42 --n 16
make plot                            # 仅绘图 (需已有 results.csv)
```

### 单独运行每个模块的演示

```bash
make all
cd basic/01-scheduling && make demo    # 调度器对比
cd basic/02-memory     && make demo    # 内存管理演示
cd basic/03-sync       && make demo    # 同步演示
cd basic/04-filesystem && make demo    # 文件系统演示
cd advanced            && make demo    # 性能评估 + 绘图
```

---

## 技术栈

| 类别 | 技术 |
|------|------|
| 语言 | C (C11) |
| 编译器 | GCC 12.3 |
| 构建 | GNU Make |
| 线程 | POSIX pthread + sem_t |
| 脚本 | Python 3 + matplotlib |
| 平台 | TencentOS Server 4.4 (内核 5.4) / 通用 Linux |
| 编译选项 | `-std=c11 -Wall -Wextra -O2` (零警告) |

---

## 实验报告

完整课程设计报告见 [`report/实验报告.md`](report/实验报告.md)，包含：

- 各模块的**详细设计文档**与关键数据结构
- 算法对比数据表与 **ASCII 甘特图**
- 扩展部分的完整实验数据与 6 张对比图表
- 工程实践经验总结与改进方向

---

## 参考资料

1. Abraham Silberschatz et al. *Operating System Concepts*, 10th Edition. Wiley, 2018.
2. Andrew S. Tanenbaum, Herbert Bos. *Modern Operating Systems*, 4th Edition. Pearson, 2014.
3. Remzi H. Arpaci-Dusseau, Andrea C. Arpaci-Dusseau. *Operating Systems: Three Easy Pieces*. [OSTEP](https://pages.cs.wisc.edu/~remzi/OSTEP/)
4. C. L. Liu, J. W. Layland. "Scheduling Algorithms for Multiprogramming in a Hard-Real-Time Environment". *J. ACM*, 1973.
5. Linux Kernel CFS Documentation: [sched-design-CFS.txt](https://www.kernel.org/doc/Documentation/scheduler/sched-design-CFS.txt)

---

## 许可

本项目为**单人独立完成**的课程设计项目，包含全部代码、设计、文档与实验。

代码仓库：[GitHub](https://github.com/<username>/OS-CourseDesign) · 分支：`main`

---

<p align="center">
  <sub>© 2026 黄烁韩 · 操作系统课程设计 · 广东工业大学</sub>
</p>
