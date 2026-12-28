# v90 第二轮扩展与验证

本轮程序使用 MinGW GCC 与 Node.js。输入固定为 v88 换招谱和 v89 限时结果，生成的数据位于 map/v90。坐标与变换沿用前版。源码放在 oldversion/v90，程序在项目根目录运行。

## CPU 分配

graph.h 和 repair_graph.h 调用 Windows 的 CPU Set 信息辨识性能核心和能效核心。所有持续计算的本地工作线程固定到允许使用的逻辑处理器。本机检测到 16 个性能核心逻辑处理器和 4 个能效核心逻辑处理器。低节点预算 Rapfi 使用 52 个工作进程，其中 48 个分配至大核、4 个分配至小核，避免引擎协议等待期间大核长期空闲。高预算阶段逐渐减少并发。后续大批量计算应保留这一分配方法，并依据实际内存及 CPU 利用率调整工作数。

## 已保存结果的复核

在根目录执行。各程序每次可以从当前证据重新重建任务编号。以下程序保留的证据包括完整 v89 文件、current 分片、local/deep/Rapfi 证书、Rapfi 搜索日志以及试算和最后一处换招的记录。先生成中间报告再生成最终拼接棋谱和统计。

```powershell
foreach ($name in 'check','patch','variant_report','variant_count','routes','positions') {
    gcc -O3 -march=native -fno-strict-aliasing -std=gnu11 "oldversion/v90/$name.c" -lwinmm -o "${name}90.exe"
    if ($LASTEXITCODE) { throw $name }
}
.\check90.exe
if ($LASTEXITCODE) { throw 'check' }
.\patch90.exe
if ($LASTEXITCODE) { throw 'patch' }
.\variant_report90.exe
if ($LASTEXITCODE) { throw 'variant_report' }
.\variant_count90.exe fresh
if ($LASTEXITCODE) { throw 'variant_count' }
.\routes90.exe
if ($LASTEXITCODE) { throw 'routes' }
node --max-old-space-size=4096 oldversion/v90/join.cjs
if ($LASTEXITCODE) { throw 'join' }
.\positions90.exe
if ($LASTEXITCODE) { throw 'positions' }
node --max-old-space-size=4096 oldversion/v90/integrity.cjs
node oldversion/v90/fresh_stats.cjs
```

check.c 回放所有正常证书以及 Rapfi 日志，检查白杀冲突。patch.c 对另选黑招的 VCT 证书和 Rapfi 日志再次校验。最后一处上游换招的两个候选及其全白防来自 branchfix.c，运行时已执行证书和日志复核，选中的结果使用 branchfix.csv 与 upstream_replacements.csv。

variant_count.c 按完整棋盘重新去重，用最严限手归并叶子，并从实际局面进行 100ms 搜索。fresh 参数含独立证书回放；无 fresh 参数只生成已保存证据的分类统计及结构回推。运行 fresh 时的工作桶文件会在处理完后删除。routes.c 生成真实父子挂接，positions.c 生成实际棋盘索引，integrity.cjs 从已拼接的三层棋谱独立检查全白防、黑招、方向变换、手数及 H8 可达性。

## 搜索实现与中间数据

- local.c 先用默认走法证书回放及低预算实盘 VCF/VCT。deep.c 再对缺口提高本地计算量，但仍按 100ms 阈值处理。local 与 deep 的结果分片属于可重建的中间检查点。
- ai.c 根据未验证任务批量调用 Rapfi，并尝试在 Rapfi 找出的黑招之后用本地程序再验证。current 分片为锁定黑招搜索的最终检查点，另选招的结果保存在 trial_results.csv。
- 正常搜索顺序使用 750、4,700、25,500、132,000、660,000 搜索节点，free.c 对未锁定的最后缺口增加到 3,200,000。orient.c 与 orient_high.c 以不同旋转方向复查 1,400,000 和 5,000,000 节点。prior.c 对复用的 1,765 项旧证据逐条重新执行 Rapfi。
- trial.c 和 trial_last.c 分别用 85,000、660,000 及 6,000,000 节点试算锁定黑招的替代着法。patch.c 只采纳符合全部路径限手且不会改动原 v86 已有子树的安全候选。可调整第一轮扩展链接，并通过可达性分析删除失效局面。
- upstream.c、upfind.c 与 branchfix.c 用于最后一处需在上游换招的局面。它们仅用于本轮保存的编号和候选。运行时以当时的缺口清单、已保存的上游候选和邻近棋谱为依据。从头计算的局面编号和超时名单可能变化，不能将不同轮次的结果混用。
- variant_report.c 生成切换分支前的第二轮扩展中间谱及逐父节点进度。最终有效的 wl_v88_reselected_v90_second_XX.csv 由 join.cjs 在过滤不可达局面后生成，并纳入 branchfix_active.csv。

已采用 Rapfi 的确认一般要求黑招落子后轮白走，最后深度的 −M 分数、主线第一着与引擎实际返回一致，且总手数符合最严上限。只有黑棋实际成五才直接视为终局。默认杀法始终在真实白子落下的盘面验证。

所有编译器生成的中间程序可由这些源码重新建立。最终棋谱和验证结果见 [v90 换招版](../../map/v90/variant/README.md)。
