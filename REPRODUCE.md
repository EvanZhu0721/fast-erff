# 复现

当前可移植 C 内核的上游补丁生成、Arm 原生复测及两处下溢差异见 [CORE-MATH 移植记录](UPSTREAM.md)。Windows 的 `final` 和 `stock` 命令亦适用于当前分支。

## erff-refined 历史版本

原始测试环境为 AMD Ryzen 9 9950X、Windows x64、MSYS2 UCRT64 GCC 16.1.0 和 MPFR 4.2.2。完整克隆本仓库，以便审计脚本能读取历史标签。从仓库根目录运行以下命令。构建使用位于 `C:/msys64/ucrt64/bin` 的 GCC、G++ 和 binutils，以及 UCRT64 的 MPFR 和 GMP。系数复算另外需要 Python 和 mpmath。

### 验真与测速

```powershell
python erff-audit/run.py final
python erff-audit/run.py stock
```

`final` 以 `-O3 -fno-fast-math -mfma -frounding-math` 构建验证器和两个内核，随后依次运行独立真值穷举、两个 DLL 的全域逐位直拍、浮点异常穷举和六轮配对测速。`stock` 使用原锁定选项 `-O3 -fno-fast-math -mfma` 构建验证器与内核，执行相同检查及十二轮测速。命令、反汇编和每轮输出保存在脚本打印的 `build/erff-check/` 子目录中。每批保留全部测速轮次，只要有一轮未通过便返回非零。

验证器对同一幅值的正负输入实际调用两个内核，覆盖 ±0、次正规数、±∞ 和所有 NaN 位型。binary64 误差区间无法确定舍入时，验证器用至少 200 位 MPFR 分别计算上下界，必要时加倍精度。每次全域穷举有 188 个正幅值进入 MPFR。直拍另行逐位比较，并逐输入清除和读取五项标准异常标志。[独立验证器](verify_erff.cpp) · [返回位直拍](erff-audit/pair.cpp) · [异常标志检查](erff-audit/flags.c)

两种内核分别编译为 DLL，测速循环通过同一间接调用点执行。计时线程固定在逻辑 CPU 4，关闭 FTZ 和 DAZ。每组 4,080 个输入，循环 32 遍。延迟用前一次返回值生成下一次的输入，吞吐从数组独立读取输入。每轮分别统计两侧各自的周期中位数和逐对计算的加速比中位数。README 对六轮的这三个统计量分别取中位数。[逐轮原始输出](erff-audit/refinement/performance.log)

### 系数与机器码

```powershell
python erff-audit/refinement/coefficients.py
python erff-audit/refinement/cold.py
```

第一条命令从插值公式复算 192 个主表项和 24 个尾部表项（含填充），逐项与源码的 binary64 系数比较。第二条命令枚举 `2 ≤ |x| < 4` 中触发细化的全部输入，并对上个版本和本版做配对测速。

| 严格构建，字节 | CORE-MATH | fast_erff |
|---|---:|---:|
| 静态数值表 | 3,648 | 1,728 |
| 内核目标文件数值 `.rdata`（含字面量与对齐） | 3,776 | 1,856 |
| 内核目标文件 `.text` | 416 | 496 |

确认批次的目标文件节表和反汇编均已存档。[CORE-MATH 节表](evidence/strict/coremath.sections) · [fast_erff 节表](evidence/strict/candidate.sections) · [CORE-MATH 反汇编](evidence/strict/coremath.asm) · [fast_erff 反汇编](evidence/strict/candidate.asm)

### 来源与版本

基线为 Alexei Sibidanov 的 CORE-MATH `cr_erff`，固定于上游提交 `b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f`。源码文件头保留了作者和许可声明。`fast_erff` 的设计参考过 CORE-MATH 的区间处理，主表和尾部细化多项式独立构造，系数可按上面的命令复算。[上游基线](https://gitlab.inria.fr/core-math/core-math/-/blob/b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f/src/binary32/erf/erff.c) · [归档基线](baseline/erff.c)

| 原实验记录中的版本 | 本仓库标签 | 内容 |
|---|---|---|
| `f9b7c3e` | `erff-verifier-v1` | 官方基线、验证器、构建脚本与首次全域自测日志 |
| `e88fb79` | `erff-initial` | 第一版通过全域验真的候选内核 |
| `d18a0a7` | `erff-paired-fma` | 使用配对 FMA 的前一版内核 |
| `620d7a6` | `erff-refined` | 使用 1,728 字节静态表的本版内核 |

归档中的两个 Python 驱动通过本仓库标签读取历史实现。要核对四个锁定文件，可运行以下命令。

```powershell
git diff --exit-code erff-verifier-v1 -- verify_erff.cpp baseline/erff.c build.ps1 erff-baseline.log
```
