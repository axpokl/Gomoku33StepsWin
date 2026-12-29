# 手数回溯和复算

在项目根目录用 PowerShell 运行 `source/audit/run.ps1`。用项目同一套 MinGW 编译，读取原始 wl、v87、v90、v94 和 v121，核对白 2 及试算增量。默认检查增量结构、限手、回推和开局表。完整重新搜索需加 `-Search`，会更新试算结果。加 `-Strict` 时，白 2 未满足目标或更深层仍有比旧谱长 2 手以上的记录，脚本报错。任何模式都不会覆盖 game.book。

- trace.cpp 还原真实棋盘，核对链接和 v87 旧限。[回溯表](../../map/audit/openings.csv)中 v94_raised_to 等于 0 表示上调表没有该项。
- white2.cpp 从 224 个白首应向下传递限手，对超限点尝试就地短杀和更改黑招。它输出的 white2.csv 是整棵子树同时满足深层偏好的中间检查，0 代表无法在这次搜索中确认。第一轮回推看 [limits.csv](../../map/v122/limits.csv)，四角扩展后看 [final_limits.csv](../../map/v122/final_limits.csv)。
- apply.cpp 在 v121 底谱上复验新杀法，处理相同白后盘面，写入增量。局面哈希只用于保守地筛除冲突，每个改动仍须在实际棋盘逐点复验。未改动的分支继承指定版本的原证明。计时和机器负载会影响新一轮候选数量。
- routes.cpp 重新读入增量，独立从叶子回推，生成 35 类进度表和示例路径。focus.cpp 单独尝试对 A1、C3、G3 三类的剩余路径提前收尾。corner.cpp 检查 A1 上游替代黑招及再展开一轮的白防。deep.cpp 对四角再尝试一轮。replay.cpp 独立检查新增叶、白防、同型和逐点上限。统一应手表按完整盘面匹配，同一局面从各入口中选择手数最短的有效证明，遇到同分按记录顺序固定选择。ext 表示新增分支的父编号和局部路径，game 表示原增量谱的父编号和白点。transform_to_source 将本行坐标转换到选定证明的坐标系，黑点列采用统一方向。统一后保留各入口原本就能满足的上界。
- `-RebuildOld` 另行重跑旧谱固定黑招和原限手的对照试验。restore.cpp 对每个父局面存储 225 字节的总手数、类型和搜索顺序，形成 verified.dat。类型 0 待查、1 成五、2 VCF、3 VCT、4 子树。merge.cpp 再查可复用的实战子树，reused.csv 的变换方向为旧谱到实战谱。

## 固定输入

1. [v87 原文件](https://github.com/axpokl/Gomoku33StepsWin/blob/3f19ce922084928f8d916af92340c905fe64b87c/map/v87/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi_fill.csv) 保存在 map/audit/v87.csv。脚本校验该文件与 v121/game.book 的 SHA-256。
2. [历史快照](https://github.com/axpokl/Gomoku33StepsWin/tree/6cccf6d10d5ca4be33a5505d7ebb9e8ed3584a0a/map) 中的 v90/variant/wl_v88_reselected_v90_base.csv、v93/parents.csv、v94 下的 ancestors、parents、links、extra 四张表保存在 map/audit，路径分隔符换为下划线。
3. [试算说明](../../map/v122/README.md)中的统计是本次结果。重搜可能改变某些临界用时的判断。
