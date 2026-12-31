# 棋谱主线

**查完整历史表用 [v117](v117/play_00.csv)，当前对战使用 [v132 压缩谱](v132/game.g33p)、[搜索顺序](v132/search.g33h)和[显示索引](v132/view.g33f)。** [本轮报告](v132/README.md)包含固定黑招核验、全谱回放和原谱差距。

|阶段|保留的资料|用途|
|---|---|---|
|原始库|[Rapfi 导出](original/rapfi_raw.zip) → [W/L](original/wl.zip)|最原始数据和胜负筛选|
|v74|[初剪](v74/wl_v74_h8_33_mono_fast_few_sym_same.csv) · [分阶段规模](v74/wl_v74_stages.csv)|2,747 个压缩节点，未全盘补白|
|v86|[修正并定限](v86/README.md)|6,554 个黑后局面，修正招法并核对上限|
|补白与扩展|[历史复盘](../说明与进展/2.v76至v86项目进展与问题.md) · [v116 最后一批超限点](v116/final/limits.csv)|跳过中间的大型棋谱、历史证明和试验分支，仅保留末轮诊断记录|
|v117|[正式主谱](v117/play_00.csv) · [证明和限手](archive/v117/proof.zip) · [报告](v117/README.md)|全白防，逐条证明|
|v120|[基线无损编码](archive/v120/policy.zip) · [索引](archive/v118/tasks.zip) · [分组覆盖](v120/coverage.csv)|先去重，再不限组数，最后统一估值，复用 v117 证明|
|v121|[应手和限手](archive/v121/policy.zip) · [证明](archive/v121/proof.zip) · [索引](archive/v121/tasks.zip)|用短杀替换可折叠子树，重新压缩和全量核验|
|v122|[手数回溯](v122/README.md) · [全部白 2](v122/final_limits.csv) · [未解决的白 4](v122/final_white4.csv)|冻结白 2 旧限，试算分支单独保存，未替换 v121|
|v123|[新增节点复验和默认应手试验](v123/README.md)|仅四角修正及三处共用应手进入对战，其余增量独立复算|
|v124 至 v128|[上一版全量核验](v128/README.md) · [默认杀法试验](v127/README.md)|保留旧版基线和原谱比较数据|
|v129|[实战谱和验证报告](v129/README.md)|剪枝、默认走法、两处超限修复及原谱手数优化，根上限 33 手|
|v130|[实战谱和复验](v130/README.md) · [白二实测](v130/game_compare.csv)|Rapfi 辅助选招，白二 28 点缩短，重新压缩并独立回放全部叶子|
|v131|[实战谱和复验](v131/README.md) · [35 类开局](v131/openings.csv) · [全部白二](v131/game_compare.csv)|缩短 44 个白二，修正 E10 分支，用验证后的默认应手筛选主要防点|
|v132|[当前实战谱和复验](v132/README.md) · [累计变化](v132/opening_history.csv) · [逐点白二](v132/white2_history.csv)|修正 H5、G6、H6 三类开局，较 v131 再缩短 16 个白二|

版本号与源码目录对应。archive 下的 policy 是应手表，proof 是证明流，tasks 是可选的任务索引。v116、v118、v119 目录只保留小型报告及诊断资料，旧压缩棋谱已移除。[归档恢复](archive/README.md) · [基线复验](../verify117.bat) · [折叠谱复验](../verify121.bat)
