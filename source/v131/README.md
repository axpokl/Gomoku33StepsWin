# v131 棋谱和验证程序

[实战谱与结果](../../map/v131/README.md) · [游戏说明](../game/README.md) · [上版基线](../v130/README.md)

## 从现用压缩谱复核

在项目根目录运行 `powershell -ExecutionPolicy Bypass -File source/v131/verify.ps1 -Game`。需要 Windows、64 位 MinGW g++ 和项目中的源文件。复验不调用 Rapfi。报告另存到 `map/v131/check/map/v131`。省略开关只查同型和全谱算杀，`-AgainstWl` 加做原谱比对，`-Game` 还会生成开局表并跑 2,240 局。

1. [还原](current.hpp)从黑 H8 开始。每个空点都要有一个合法黑招，已占用的点不能有分支。同一子页各条路径还原出的双方棋子和总手数必须一致。每个父页的上限等于它最慢的白防上限。
2. [同型检查](equivalence.cpp)先用索引找可能重复的局面，再核对两色棋子和八种方向。白后黑招要相同或在完整局面上对称等价。黑后不能同时是父页和叶子。
3. [全谱回放](replay.cpp)运行一次指定顺序的算杀，独立读取并回放攻防树。同型叶子的每个入口都算一次。黑子已成五的直接验终局。其余从黑落子后算起，后续至多 12 手、5,000 个搜索节点、10 毫秒，且不超过当前总手数上限。计时只包围单次求解，包含系统调度等待。脚本默认给性能核 8 个工作线程，可设置环境变量 GOMOKU_REPLAY_WORKERS 调整。超时会写 timing.csv 并报告失败。
4. [原谱比对](original.cpp)按双方实际棋子匹配 wl。[版本对比](progress.cpp)只对两版共有的局面比较进退。进入和退出显式棋谱分开记。[开局统计](groups.cpp)从 35 类白二出发，还原每类全部白四、旧招、新招和手数。各类可达子树可能共享页面，不能把它们直接相加。
5. [对局检查](playcheck.cpp)逐点试走全部 224 个白二，每点 10 局。游戏本身的 `--smoke` 另查白二屏幕值、筛选与配色、E10 后黑 H7 和后面 214 个白防。可执行 `BuildGame.bat -Check` 重新出图。

## 从 v130 生成改动

- [定位](inspect.cpp)逐点记录旧界面、旧限手及示例路径。[原始分支](original_lines.hpp)读完整 wl，按胜负方、界的方向、手数、分值和黑 H8 筛选。只把符合条件的原始黑后局面作为候选线索。
- [限手搜索](search.cpp)优先处理超过目标的子分支，再尝试原谱黑招和 Rapfi 候选。`extra` 模式提高预算。只要新增父局面还有一个白防没有续招，就不能把这个候选当作已完成。[同型复用](reuse.cpp)从已有棋盘反查能否复用更短的子树。
- [固定黑招](fixed.cpp)把候选黑子实际放在棋盘上再问 Rapfi，检查主变化、黑胜方向、手数奇偶和限手。完全相同的黑后棋盘按最严上限查一次。已经成五的直接验证。缺一条就排除整批。
- [合并](join.cpp)统一同型选招，收紧父节点手数，折叠有短杀证据的分支，去掉不可达页。[打包](pack.cpp)逐点回读压缩结果并核对落子、手数、链接和方向。[复查](audit.cpp)核对最终采用的新增、换招、叶转父入口，缺少匹配证据的再固定黑招复算。
- [默认走法](scan.cpp)先从原有黑招和短杀候选试空着，再逐个放回实际白子，长分支还会核对后续防点。允许多个默认方案。能以别的黑招取胜的候选不自动隐藏。[索引](index.cpp)只保存当前黑招能覆盖的掩码和离线选出的搜索顺序。选顺序时允许多次试算，发布前的回放每个入口只允许一次。

## 重建候选和压缩文件

在单独项目副本运行 [prepare.ps1](prepare.ps1) 取出 wl 和 v130 搜索顺序。将 [候选归档](../../map/v131/candidates.zip) 中的 proposed、extra、reuse 三份 tmp 和同名前缀的 fixed.csv 一起解压到 map/v131。actual.tmp、actualfixed.csv 是合并后复查的存档，留在归档中即可。

用 `g++ -std=c++17 -O3 -march=native -static source/v131/fixed.cpp -lcabinet -lwinmm -o map/v131/fixed.exe` 编译。依次用参数 `proposed`、`extra`、`reuse` 分别运行一次 fixed.exe，生成三份 verified.tmp，再运行 [package.ps1](package.ps1)。该脚本会重建并重查合并后缺证据的黑招，需要项目中的 Rapfi。脚本拒绝混用已有的 actualfixed.csv。重新搜索时要去掉旧批次对应的缓存，编号不能跨批复用。二进制候选采用本项目的 64 位 MinGW 布局。

[离线记录](../../map/v131/training.zip)中的 final_order.csv 和 defaults.csv 可供比对。计时和重新搜索会影响离线选择，复核已发布的结论应直接使用 verify.ps1。

## 继续检查仍偏慢的白二

[targets.cpp](targets.cpp) 从这版实战谱取 10 类有 wl 限手的白二，比较固定黑招和原谱其他分支，另查最耗手数的白四。[blockers.cpp](blockers.cpp) 追踪 H5、G6、H6、H7 下所有仍需 33 手的显式分支，用累计变换把坐标还原到实际对局。同一类开局中的共享子页只展开一次。[refine.cpp](refine.cpp) 使用其中的父页编号，依次不带参数、带 `split`、带 `lower` 运行。结果分别是 refine、sublevel、lower 三组待复核的候选。每个候选都要重新固定黑招并通过整谱回放。
