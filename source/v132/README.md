# v132 缩短影响白二的长分支

[搜索基线](../v131/README.md) · [验证结果](../../map/v132/README.md) · [对战程序](../game/README.md)

## 复核

在项目根目录用 Windows PowerShell 运行 `powershell -ExecutionPolicy Bypass -File source/v132/verify.ps1 -Game`。需要 64 位 MinGW g++，不需要 Rapfi。检查结果在 `map/v132/check/map/v132`。不加开关检查棋谱结构、八种方向、同型及所有末段证明，`-AgainstWl` 另做原谱比较，`-Game` 再核对 35 类开局、224 个白二以及 2,240 局实战。

[还原](current.hpp)从 H8 逐点核对占位、白防、唯一黑招、子页和累计手数。[同型检查](equivalence.cpp)核对同盘不同路径下的应手和限手。[回放](replay.cpp)对每个入口执行单次短杀及独立攻防树检查。每个黑叶按当前总手数再限 12 手、5,000 个节点、10 毫秒。任一失败、重试或超限都会报错。计时针对单次求解，包含系统调度等待。运行脚本时默认使用 8 个性能核线程，可用 GOMOKU_REPLAY_WORKERS 调整。

## 从 v131 生成

1. [找出最慢线路](../v131/blockers.cpp)，用 [refine.cpp](../v131/refine.cpp) 对不同深度分别搜索。先沿现有子树缩短，深层难以解决时可单独尝试上游换招。预算用尽仍缺白防就放弃这一提案。搜索报告中的父页编号指 v131。
2. [固定黑招](fixed.cpp)在实盘上放好候选黑子，已成五的直接验终局，其余由 Rapfi 在白方走棋时查黑杀。完全相同的棋盘按最紧的限手核对。只保留整批都通过的候选。
3. [合谱](join.cpp)统一同型选择，自底向上更新最慢手数，重算实际可达分支。[回读](pack.cpp)核对每个白防的落点、限手、链接和变换。[审查](audit.cpp)复查采用的新增黑招、换招和叶转父，缺少对应证据的再固定黑招检查。
4. [默认走法](scan.cpp)试空着，再检查放回每个白子的真实盘面，考虑多种黑招和后续变化。[显示索引](index.cpp)只隐藏能沿用当前黑招的已核验默认点。客户端还会核对即时黑招和手数。离线允许尝试不同搜索顺序，发布复核每个入口只用一个顺序。
5. [比对原谱](original.cpp)按黑白两色的实际棋盘匹配，[版本对比](progress.cpp)按共同局面统计手数变化，[分组](groups.cpp)列出 35 类开局的白四和后继规模。跨类别的共用子树不能直接相加。

## 重建

在项目副本中运行 [prepare.ps1](prepare.ps1)。从 [候选存档](../../map/v132/candidates.zip) 仅取出 refine、sublevel、lower 三份 tmp 和对应的 fixed.csv 到 map/v132。候选与验证缓存需要按原批次配套，不能把新搜索的候选与旧编号混用。程序使用项目的 64 位 MinGW 数据布局。

用 `g++ -std=c++17 -O3 -march=native -static source/v132/fixed.cpp -lcabinet -lwinmm -o map/v132/fixed.exe` 编译。分别给 fixed.exe 传入 `refine`、`sublevel`、`lower` 来还原三份 verified.tmp。运行 [package.ps1](package.ps1) 重建全谱。合并后缺证据的实际入口将重新调用 Rapfi，所以保留归档中的 actualfixed.csv 供对照即可。[离线索引记录](../../map/v132/training.zip)可供比较。要核验发布版本，直接运行 verify.ps1。
