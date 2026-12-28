# 当前棋谱和保留主线

**当前完整棋谱是 [v117/play_00.csv](v117/play_00.csv) 加上 [archive/v117/proof.zip](archive/v117/proof.zip)。** 应手表可直接查阅。证明包里有逐点限手和全部战术证明。原表 53.50 MB。也可以用下面的压缩表代替它。

|阶段|保留的资料|用途|
|---|---|---|
|原始库|[Rapfi 导出](original/rapfi_raw.zip) → [W/L](original/wl.zip)|最原始数据和胜负筛选|
|v74|[初剪](v74/wl_v74_h8_33_mono_fast_few_sym_same.csv) · [分阶段规模](v74/wl_v74_stages.csv)|2,747 个压缩节点，未全盘补白|
|v86|[修正并定限](v86/README.md)|6,554 个黑后局面，修正招法并核对上限|
|补白与扩展|[历史复盘](../说明与进展/2.v76至v86项目进展与问题.md) · [v116 最后一批超限点](v116/final/limits.csv)|跳过中间的大型棋谱、历史证明和试验分支，仅保留末轮诊断记录|
|v117|[正式主谱](v117/play_00.csv) · [证明和限手](archive/v117/proof.zip) · [报告](v117/README.md)|全白防，逐条证明|
|v118|[早期多模型对照](archive/v118/policy.zip) · [可选的去重索引](archive/v118/tasks.zip) · [报告](v118/README.md)|同一策略。压缩主谱配原证明包约 40.35 MB。去重索引只供独立任务调度使用|
|v119|[当前单一估值压缩表](archive/v119/policy.zip) · [报告](v119/README.md) · [H8 逐点](v119/H8.csv)|配套 v117 原证明约 38.38 MB。前六个高频组优先，其余使用统一估值和不限数量的应手组。|

从项目根目录运行 [verify117.bat](../verify117.bat) 即可解码并回放。脚本用到 [旧版源码](../oldversion/)，无需恢复历史棋谱。历史程序重建旧版本所需的中间数据已清理，若需复现可查 GitHub 中清理前的版本 5805677。


