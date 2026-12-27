# v74 从原始数据库重建原始优化剪枝谱

本版独立于 v73 及扩展棋谱。原始优化剪枝谱是 map/v74/wl_v74_h8_33_mono_fast_few_sym_same.csv 和同名 .tree。只检查原库已收录的着点。本次不运行 VCT 或 Rapfi。v73 的叶子 ID 和验证统计不能直接沿用。

## 重建与复查

在项目根目录用 Windows PowerShell 和 MinGW GCC 执行。第二行会重建 map 下的 v74 输出。第三行重读原库，比对单手图、每一版策略树及明细表。最后一行可选，使用 Node.js 和旧 wl.csv、wl_h8.csv 独立复核来源、手数、全部保留及排除的白防和黑棋最短选择。

```powershell
gcc -std=gnu11 -O3 oldversion/v74/prune.c -o prune74.exe
.\oldversion\v74\run.ps1
.\oldversion\v74\run.ps1 -Check
node oldversion/v74/check.cjs
```

C 程序依赖 oldversion/v65 内的 board.h、graph.h、plan.h、check.h。run.ps1 把 map/original/rapfi_raw.zip 中 history/00_rapfi_raw.csv 的原始字节送到 prune74.exe 的标准输入，不写出解压副本。完整性检查固定了此版输入的 3,265,798 行和 H8 胜负值记录 1,219,272 行。

## 判定方法

1. 只取黑棋已经落在 H8 的局面。轮白须 label=w 且 value 小于 -10000，轮黑须 label=l 且 value 大于 10000。正负 10000 都没有手数，不能作为连接点或叶子。按《说明/目标.txt》的有限 W/L 规则，手数取 ply + 30000 - abs(value)，不用 depth。检查总手数为奇数、不早于当前局面且最多 33。除了 exact，轮白的 upper 和轮黑的 lower 方向也给出有限黑胜手数上限。最终 2747 个黑棋节点中 1858 个为 exact，889 个为有限上限，不能把上限解释成已证明的最短杀。
2. 真实落下一子后再做八对称变换并核对黑白棋子集合。单步必须满足父总手数 ≥ 白招后总手数 ≥ 黑招后总手数。不得调整源数据手数。仅保留能接上合规黑着的白防。所有排除项单列，不视为已经解决。
3. 黑棋选择原库有限黑胜子局面中标注总手数最短的一步。并列时按后续展开叶路径数最少选择，再并列按规范方向坐标序号。计数基于满足筛选条件的子图。数据库之外可能还有更好的应手。
4. 输出前缀为 wl_v74。_h8_33_mono_fast 是逐手图，保留并列最快黑着。_few 选择单一黑着并展开全部路径。_sym 合并旋转和镜像。_same 合并同型局面。后三个 CSV 的每行是黑棋走完的局面，每条边包含白黑各一手。原始行号用 source_index 关联。总手数在 total_hint。边格式和变换规则沿用 v65。TREE 与 CSV 配套，不能直接用旧程序的默认文件名读取新谱。

## 结果与缺口

- wl_v74_stages.csv 按阶段统计。PASS 仅表示已保留分支满足结构和标注条件。压缩后 2747 个节点，2275 个叶子，3216 组应手。还原为 16121 个节点和 13508 条叶路径。
- wl_v74_moves.csv 逐组列出父、白、黑三个源编号与总手数，带一条实际路径和 exact 标志。白防等于父预算 625 组，短于父预算 2591 组。保留的单步没有超父预算的情况。
- wl_v74_white_increases.csv 是最终选中父局面下被剔除的 24 个手数上升白点，分布于 15 个父局面。parent_path 从 h8 开始，接着下 white_move 即可复盘。_white_increases_paths.csv 给出展开后的全部 144 次出现。_white_increases_all.csv 包含从 H8 原始胜负图可达、父节点合规的全部 80 条此类候选边，含黑棋未选择的路线。该表使用规范方向坐标，optimized_parent_id 为 -1 表示父局面不在最终谱。
- wl_v74_excluded.csv 是 722 个未纳入的防点，含上面的 24 个。_excluded_paths.csv 列出路径出现次数。NO_TOTAL 表示白招无手数，WHITE_OVER_33 表示白招超 33，WHITE_INCREASE 表示白招未超 33 但超父预算，NO_NUMERIC_BLACK 表示没有合规方向且有手数的黑应手，BLACK_TOO_LATE 表示原库有手数的最快黑着仍超白招预算。原因按第一处不符合的规则列出。best_black_total 为 -1 代表无有限黑胜应手记录。raw_black_children 只统计原 H8 胜负图中的子边。
- wl_v74_audit.csv 汇总缺口。_few_limits.csv 只有表头说明保留的叶子均有手数且不超 33。仍需另行处理未覆盖白防并验证叶子的真实杀法，才能评估完整必胜证明。
