# fast_erff

相对 CORE-MATH `cr_erff` 的配对加速。最近偶数舍入，每轮每项交替测试 21 对。Ryzen 取首批六轮严格构建的中位数，Arm 取原生 Linux 同机的一轮。[Ryzen 原始记录](evidence/free/windows.log) · [Arm 原始记录](evidence/free/arm64.log)

| 输入分布 | 指标 | Ryzen 9 9950X | Arm Neoverse-N2 |
|---|---|---:|---:|
| 均匀 `[-4, 4)` | 依赖链延迟 | 1.161× | 1.306× |
| 均匀 `[-4, 4)` | 独立调用吞吐 | 1.166× | 1.675× |
| 全部 255 个有限指数字段 | 依赖链延迟 | 2.128× | 1.671× |
| 全部 255 个有限指数字段 | 独立调用吞吐 | 2.871× | 1.716× |

上游 `perf.sh erff` 在 Arm 上测得延迟 **1.177×**、吞吐 **1.353×**。Windows 的逐轮门槛要求四项配对中位数均 ≥ 1.05× 且 p10 均 > 1.00×。首批严格构建通过 **2/6** 轮，原编译选项通过 **0/12** 轮。穷举结束后的严格构建复测通过 **4/6** 轮。 [Arm 上游测速](evidence/free/arm64.log) · [Windows 逐轮成绩](evidence/free/windows.log) · [复测](evidence/free/repeat.log)

Windows 和原生 Arm 均完成四种舍入模式 × 2³² 个位型的基线直拍，返回位差异均为 **0**。Windows 异常标志差异为 **0**。Arm 的 `errno` 差异为 **0**，有 **2** 个向外舍入的输入使基线额外置下溢位，候选符合上游舍入后检测下溢的规则。Windows 上游原版 MPFR 穷举开启 `errno` 和 `inexact`，四种模式均为 **all ok**。静态系数表 **1,728 B**。[Windows 全域计数](evidence/free/windows.log) · [Arm 边界记录](evidence/free/arm64.log) · [上游 MPFR 穷举](evidence/free/upstream-exhaustive.log)
