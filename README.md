# MiniFlow

MiniFlow 是一个 C++17 写的依赖感知任务调度器，用来练习 C++ 系统编程：解析、图、拓扑排序、线程池、并发调度、失败传播和性能测试。

它不是生产级调度器，不执行真实 shell 命令；任务用 `duration_ms` 模拟耗时。

## 功能

- 解析 `id duration_ms deps` 格式的任务文件
- 建 DAG，检测重复 id、未知依赖和环
- 单 worker / 多 worker 调度
- 依赖满足后才把任务放入 ready 队列
- 任务失败时把后继标记为 `skipped`
- 全局 `timeout_ms`，超时任务标记为 `timeout`
- `--priority`：短作业优先（不改变 makespan）
- `--dry-run`：只跑依赖图，不真正 sleep
- `--json`：输出 JSON
- 人类可读时间线输出

## 构建

```bash
cmake -S . -B build
cmake --build build -j
```

## 使用

```bash
./build/miniflow check data/jobs_small.txt
./build/miniflow run data/jobs_small.txt --workers 4
./build/miniflow run data/jobs_small.txt --workers 4 --dry-run
./build/miniflow run data/jobs_priority.txt --workers 1 --priority
./build/miniflow run data/jobs_timeout.txt --workers 2 --timeout 50
./build/miniflow run data/jobs_priority.txt --workers 1 --json
```

参数：

```text
miniflow check <file>
miniflow run <file> [--workers N] [--dry-run] [--priority] [--json] [--timeout MS]
```

退出码：

- `0`：全部成功
- `1`：输入/参数/建图错误
- `2`：有 failed / skipped / timeout 任务

## 测试

```bash
ctest --test-dir build --output-on-failure
```

当前 11 个测试：

- parser / parse_int
- graph / topo
- scheduler 顺序、并行、依赖、失败、timeout、priority
- CLI 回归

## 基准

详细数据见 [`bench/results.md`](bench/results.md)。

### 零工作量 dry-run

10 万个独立任务，`duration_ms=1`，不真正 sleep：

| workers | wall_ms | makespan_ms |
|---:|---:|---:|
| 1 | 60.6 | 32 |
| 4 | 102.3 | 82 |
| 8 | 153.0 | 134 |

任务太小时，锁和条件变量开销占主导，多 worker 反而更慢。

### 1ms 真实任务

1 万个独立任务，每个真正 sleep 1ms：

| workers | wall_ms | makespan_ms | speedup |
|---:|---:|---:|---:|
| 1 | 11105.8 | 11103 | 1.00x |
| 4 | 2791.6 | 2789 | 3.98x |
| 8 | 1404.3 | 1401 | 7.91x |

任务有实际工作量时，8 worker 接近 8 倍加速。

## 设计

```text
parser.cpp  文本 -> JobSpec
graph.cpp   JobSpec -> DAG + 拓扑排序
scheduler   依赖计数 + ready 队列 + worker 线程
main.cpp    CLI / 输出
```

调度器核心：

- `pending[i]`：任务 i 还有多少个依赖没完成
- `state[i]`：pending / running / ok / failed / skipped / timeout
- `ready`：依赖已满足、可以执行的任务
- worker 从 `ready` 取任务，sleep 不持锁
- 任务完成后递减后继的 `pending`，到 0 就入 ready

## 限制

- 不执行真实命令，只模拟耗时
- timeout 不是抢占式：任务会跑完，再根据结束时间标记 timeout
- JSON 没有做字符串转义，当前 id 只包含安全字符
- 没有持久化、重试、资源配额、优先级抢占
- 主要目标是练习，不是生产调度器

## 目录

```text
include/miniflow/   public headers
src/                parser / graph / scheduler / main
tests/              unit tests + CLI regression
bench/              scheduler benchmarks
data/               sample job files
```
