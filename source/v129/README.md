# v129 工具

日常复核用 [verify.ps1](verify.ps1)。请在 Windows 项目根目录执行。只依赖已发布文件和 64 位 MinGW，验证阶段不启动 Rapfi。

|运行方式|检查内容|
|---|---|
|`powershell -ExecutionPolicy Bypass -File source/v129/verify.ps1`|从压缩谱还原白防、黑招、限手和旋转链接，查同型冲突，逐个叶子求解并回放|
|再加 `-AgainstWl`|读取原库，比较新旧手数，导出仍有差距的路径|
|再加 `-Game`|包含原库比较，并用游戏落子逻辑从 224 个白二各跑 10 局|

脚本将输出放在 map/v129/check/map/v129。replay.csv 记录各层汇总，timing.csv 记录单次超限和失败。任何失败或预算超限都会导致脚本报错。单次限制为 12 手、5,000 个搜索节点、10 毫秒。次数和手数确定，墙钟时间随系统负载变化。

## 程序之间的关系

|环节|入口文件|作用|
|---|---|---|
|初剪|[prune.cpp](prune.cpp)|按 v128 的同型明细合并旧实战谱，在子树上尝试直接短杀|
|研究默认走法|[scan.cpp](scan.cpp)|从深层向上求解。参数 pruned 用于初次训练，参数 final 用于核对修正谱和生成显示掩码。初次未过的页须先修正|
|原谱差距|[search.cpp](search.cpp)、[rapfi.cpp](rapfi.cpp)、[merge.cpp](merge.cpp)|按差距搜索和固定黑招复查，合并已通过的修改|
|深层候选|[probe.cpp](probe.cpp)、[worst.cpp](worst.cpp)、[deeper.cpp](deeper.cpp)、[branch.cpp](branch.cpp)、[branchcheck.cpp](branchcheck.cpp)|按原限手试攻，逐点补白，递归展开仍不能直接短杀的分支。试算返回 3 表示有候选未通过|
|整合|[diag.cpp](diag.cpp)、[integrate.cpp](integrate.cpp)|诊断方向对搜索量的影响。本版整合顺序为 1 3 4 2，同源第二种黑招不再采用。恢复两处超限折叠，统一跨子树的同型应手|
|打包|[pack.cpp](pack.cpp)、[index.cpp](index.cpp)|编码、解码并逐项核对。pack 生成参数文件 release.hpp，随后重新编译 index 和复验程序。index 读取 final 扫描生成的搜索顺序与掩码|
|验证|[equivalence.cpp](equivalence.cpp)、[replay.cpp](replay.cpp)|前者按完整双色盘面重新查重，后者独立求解每个入口并逐层回推|
|对照|[original.cpp](original.cpp)、[progress.cpp](progress.cpp)、[playcheck.cpp](playcheck.cpp)|原谱手数、共同局面变化、可复盘路径及游戏测试|
|共享试验|[paired.cpp](paired.cpp)|对第 133135 页尝试同时增加两枚白子，仅作诊断|

[发布记录](../../map/v129/README.md)中所有总手数包含黑棋 H8 这一手。CSV 的 page 是稀疏页号，white、black 多为页内坐标。slower_paths.csv 的 path 和 reply 已还原到实战方向。pruned 开头的记录来自训练阶段，final、replay 和 equivalence 对应发布版本。

训练工具针对本轮输入，写入 map/v129。试验新策略时请在单独的项目副本中运行。若改变了候选顺序、旧谱或折叠规则，需要重新确认分支编号、诊断入口和同型关系。[训练记录包](../../map/v129/training.zip)内有折叠表、初筛和最终的选点顺序，以及每个父页的主默认方案。选点顺序只作为提示，独立复验无需解开它。
