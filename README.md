# fast_erff

可移植 C 内核相对 CORE-MATH `cr_erff` 的配对中位加速如下。最近偶数舍入，每项 21 对交替测量。AMD 列取六轮严格构建结果的中位数，Arm 列取原生 Linux 运行器的一轮结果。[AMD 原始记录](evidence/portable/windows.log) · [Arm 原始记录](evidence/portable/arm64.log)

| 输入分布 | 指标 | Ryzen 9 9950X | Arm Neoverse-N2 |
|---|---|---:|---:|
| 均匀 `[-4, 4)` | 依赖链延迟 | 1.137× | 1.251× |
| 均匀 `[-4, 4)` | 独立调用吞吐 | 1.051× | 1.664× |
| 全部 255 个有限指数字段 | 依赖链延迟 | 2.122× | 1.634× |
| 全部 255 个有限指数字段 | 独立调用吞吐 | 2.878× | 1.505× |

上游 `perf.sh erff` 在原生 Arm 的 `[-4.16, 4.16]` 分布上测得延迟 **1.143×**、吞吐 **1.339×**。Windows 旧验收门槛要求每项中位加速 ≥ 1.05× 且 p10 > 1.00×。本版严格构建通过 **3/6** 轮，原编译选项通过 **9/12** 轮。[上游测速输出](evidence/portable/arm64.log) · [逐轮成绩](evidence/portable/windows.log)

四模式各穷举全部 2³² 个 FP32 位型，Windows 与原生 Arm 对基线均为 **0 返回位差异**。Windows 上游原版 MPFR 穷举检查器同时开启 `errno` 和 `inexact`，四种模式均返回 **all ok**。Arm 全域 `errno` 差异为 **0**。异常标志有 **2 处**差异，均为基线在向外舍入时多置下溢。候选符合上游的舍入后下溢规则。静态数值表占 **1,728 B**。[上游穷举输出](evidence/portable/upstream-exhaustive.log) · [Arm 边界输出](evidence/portable/arm64.log) · [Windows 全域计数](evidence/portable/windows.log)
