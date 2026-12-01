# MiniFlow benchmark results

机器：WSL Ubuntu，g++ 15，笔记本 CPU。

编译：

```bash
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -pthread -Iinclude \
    bench/bench_scheduler.cpp src/parser.cpp src/graph.cpp src/scheduler.cpp \
    -o bench/bench_scheduler
```

## 1. 零工作量调度开销

- 任务数：100000
- 任务耗时：`duration_ms=1`
- `options.dry_run = true`
- `SleepFn`：空函数
- 目的：只看调度器本身的开销

| workers | wall_ms | makespan_ms |
|---:|---:|---:|
| 1 | 60.631 | 32 |
| 4 | 102.318 | 82 |
| 8 | 153.030 | 134 |

结论：

- 任务没有实际工作量时，多 worker 不会变快。
- 锁竞争、条件变量唤醒、ready 队列操作占主导。
- 8 worker 反而比 1 worker 慢约 2.5 倍。

## 2. 1ms 真实任务

- 任务数：10000
- 任务耗时：1ms
- `options.dry_run = false`
- `SleepFn`：`sleep_for(milliseconds(ms))`
- 独立任务，无依赖

| workers | wall_ms | makespan_ms | speedup |
|---:|---:|---:|---:|
| 1 | 11105.801 | 11103 | 1.00x |
| 4 | 2791.635 | 2789 | 3.98x |
| 8 | 1404.327 | 1401 | 7.91x |

结论：

- 有实际工作量时，并行扩展接近线性。
- 4 worker 约 3.98 倍，8 worker 约 7.91 倍。
- `wall_ms` 和 `makespan_ms` 很接近，说明调度开销相对 1ms 任务很小。
- 1 worker 比理论 10000ms 多约 11%，主要是 `sleep_for(1ms)` 的 OS 定时器精度和调度开销。

## 3. 解释

`wall_ms` 是真实耗时，包含线程创建、加锁、条件变量、join。

`makespan_ms` 是所有任务 `end_ms` 的最大值，是调度时间线上的总完工时间。

零工作量时：

```text
wall_ms > makespan_ms
```

多出来的部分主要是调度器/线程管理开销。

有 1ms 真实任务时：

```text
wall_ms ≈ makespan_ms
```

说明时间主要花在任务本身，调度开销占比很小。

## 4. 复现

```bash
cd ~/cpp/miniflow

g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -pthread -Iinclude \
    bench/bench_scheduler.cpp src/parser.cpp src/graph.cpp src/scheduler.cpp \
    -o bench/bench_scheduler

./bench/bench_scheduler
```

修改 `bench/bench_scheduler.cpp` 里的：

```cpp
const std::size_t N = 10000;
```

和：

```cpp
options.dry_run = false;
```

即可复现两组实验。

## 5. 注意

- 这是笔记本上的单次测量，不是严格 benchmark，数字会有波动。
- 真实任务用 `sleep_for` 模拟，不是 CPU 计算。
- 如果要测 CPU 密集任务，应把 `SleepFn` 换成固定次数的计算循环。
