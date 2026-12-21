# v80 · 从 v79 继续补证和压缩

[分阶段进度与明细](../../map/h8_v80_relaxed33_few_progress.md)

全部新文件位于 map，统一前缀 h8_v80_relaxed33_few。_best.proof 是体积优先的小谱，_proof.proof 是最后一轮补证谱。_final.proof 是第七步的中间结果。请以进度表中的次序为准。根未通过时不能据此宣称黑棋 33 手必胜。

## 搜索约束

15 × 15 自由五子棋，H8 黑先，黑白各下一子各算一手。所有上限均为从开局算起的总手数。允许更换黑招、放宽旧预算，不能超过 33。每个实际白防只保留一种黑应手。默认走法须针对每个白点检查。遇到轮到白走且仍有未解决的必要防点时，父节点的 proven_total 保持 0。完整父节点取最坏手数，所有指向同一节点的边同步更新。

- 原 850 个有杀法提示的父节点沿用 v79 的报告。diagnose 对另 965 个父节点每局搜索预算 196,000 个节点。_ai.csv 中此时轮到白走，move 是白棋候选，black_total 是引擎给出的总手数。0 代表没有报告黑胜。搜索时间随局面变化。
- direct 复查缺口与通向下层的黑招。share 先试交换白棋落子顺序后能否直接取得已证应手，再试其他黑招能否指向已证局面。哈希仅用于定位，合并前比较完整棋盘。
- hints 读取第二阶段的谱，以每局 72,000 个搜索节点查询部分实际白防。wide 对缺口较大的局面尝试一层。extend 对较小的分支至多试四层，先按新增节点与可覆盖的白防数之比排序。guide 在下层卡住时再以 18,000 个搜索节点查询 Rapfi，只把完成所有防点的方案写回。二者均保留严格回放要求。搜索预算有限，不能据此排除其他杀法。
- reuse 在同一父局面下试用其他白防的杀法。cross 利用相同黑棋布局找候选，每个防点最多比较 28 项。不同白棋布局只用于选招，不能直接共用证明。必须在目标棋盘上重新逐点回放。close 重试早前因节点过多暂缓、现在能补齐父节点最后一防的候选，先在树内尝试复用再比较成本。
- 容量选择是本轮实验参数。wide 以 1,700 万为阶段上限，extend 保持低于 v79，guide 以 1,775 万为上限。最后一次 close 在小谱基础上给出 3% 的额外空间。实际入谱数量及剩余缺口见进度表。

## 单独检查

在项目根目录执行。独立回放不启动引擎，也不依赖候选表。

```powershell
.\verify80.exe map/h8_v80_relaxed33_few_proof.proof
.\verify80.exe map/h8_v80_relaxed33_few_best.proof
```

退出码 0 代表已证明，1 代表现有证明记录合法但整谱仍有缺口。若输出错误则不能使用结果。verify80 会重新检查真实白点、黑招、胜负、VCT 及 VCF 证据、同型方向、所有引用和手数。回放用时不能作为从头搜索单叶的用时。

## 编译和生成顺序

使用项目里的旧版依赖及 MinGW GCC。以编译验证器为例，其他同名程序使用相同命名方式。重算会更新 v80 同名文件。

```powershell
gcc -std=gnu11 -O3 oldversion/v80/verify.c -o verify80.exe
```

依次运行 diagnose80、direct80、share80 compact、hints80、wide80、extend80、share80 merged、guide80、share80 final、reuse80、cross80、share80 best、close80、share80 proof。需要旧版 v79 的 _merged.proof 和 _ai.csv，搜索需要项目内的 Rapfi。程序以本轮基线为输入，换用另一版本应重建任务映射和候选缓存。verify80 分别使用参数 direct、compact、wide、few、merged、guided、final、reuse、cross、best、close、proof 生成对应阶段的统计。最后运行 node oldversion/v80/report.cjs 核对首尾两份二进制的计数、手数和原白防去向，生成汇总。

## 读表

- diagnosis 按 v79 的原未证父编号追踪。PREVIOUS_MATE 和 DEEPER_MATE 分别为此前和加深后报出限手杀法，NO_MATE_BY_33 表示本轮无此报告。RETIRED 表示该编号不再使用，不计入新增通过。DIRECT、DESCENDANTS 和 BOTH 分别表示有直接缺口、等待下层、两者兼有。
- changed_edges 按补证版示例路径的方向列出旧缺口和旧下层引用的变化。DEEPER_RELAXED33 表示已超过该边旧预算并通过，BUDGET_ONLY 表示只提高上限，black_changed 标识实际改招。各阶段 moves 的方向为内部存储方向。raised 表列出相对 v79 提高上限的保留编号。
- open_parents 按父节点列出缺口。_proof_pending 按白防列出当前缺口，black_candidate 是待证建议，cap 是原参考值，可放宽到 33。_selection、_guided_selection 和 _close_selection 记录各次候选选择，不能把不同批次的同一任务重复计入已证。最终以独立回放从 H8 能到达的节点为准。
