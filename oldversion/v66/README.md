# Rapfi 补验工具 v66

本工具补充 v65 的叶子算杀结果。原棋谱、`*_vct.csv` 和 `wl_vct_summary.csv` 都只读。使用项目内的 Rapfi 自由规则引擎，15×15，允许长连，无禁手。采信明确的杀棋分数，普通评估值只保存作参考。没有把 Rapfi 的杀法标成 VCT 或 VCF。

## 输出

- `map/v65-v68/wl_rapfi.csv` 按 `source_index` 去重保存实际调用 Rapfi 的局面。落点方向与 `map/original/wl.csv` 一致。`board_tag` 用于续算时检查棋子是否变化。
- `map/v65-v68/wl_h8_blackleaf_fast_few_sym_same_rapfi.csv` 包含最小棋谱的全部叶子。按 `id` 与该谱关联，`move` 已转换为该谱的坐标。轮白时给出白方推荐应手。已由 v65 在 33 手内解决的叶子不重复调用引擎。
- `map/v65-v68/wl_h8_blackleaf_fast_few_rapfi_pending.csv` 列出压缩前尚未确认 33 手达标的路径。`id` 对应 `_few`，`same_id` 对应 `_sym_same`。`white_move` 已转回 `path` 中的实际方向。
- `map/v65-v68/wl_rapfi_summary.csv` 汇总七份棋谱。各谱可共享同一局面，行间不能累加。`new_black_wins` 只计新增黑胜，`new_within_33` 也包括原先超过 33 手而本次缩短到达标的局面。`black_over_33` 是已有黑胜结果中暂未达到总手数要求的数量。`not_checked` 记录尚未送入引擎的目标数。`unresolved` 包括没有明确胜负的局面。`conflict` 记录与本地明确结论相反的情况。

## 判定

优先验证未通过的叶子，包括有直接反例的记录。同时复查已经找到黑胜、但上界超过 33 且当前少于 33 手的叶子。按同一 `source_index` 复用补验结果。黑棋多一子时轮白走，棋子数相同时轮黑走。BOARD 中 1 表示行棋方，2 表示对手。

取 Rapfi 本轮最终评估 `ev`。正 M 表示行棋方胜，负 M 表示行棋方负。杀棋手数含双方落子，`total` 为已有手数与剩余手数之和。`?` 表示本次未报杀，`NA` 表示没有得到评分。遇到多次搜索，保留明确胜负及较短的胜法。`node_limit` 为所保留结果的请求节点预算，非实际搜索节点数。普通分数和超限杀法不能用来否定存在更短胜法。

合并时优先使用已找到的最小黑胜总上界。只有黑胜且总上界不超过 33 才标记 `within_33=1`。最小谱筛选 `result=BLACK_OVER_33` 可查看待缩短局面。本次只核对既有叶子，不增加谱外白招，也不改变黑方剪枝。结论依赖对 Rapfi 杀棋判断的信任。

## 运行

从项目根目录用 MinGW GCC 编译，在同一目录运行。无需联网。勿同时运行两个主批次。结果表由程序生成，重新运行前请关闭正在编辑这些输出的表格软件。

```powershell
gcc -std=gnu11 -O3 -Wall -Wextra oldversion/v66/supplement.c -o supplement.exe
.\supplement.exe report
```

`report` 仅读取已有搜索记录并重新生成汇总、最小谱明细与待查路径。在全新结果目录复算时，可按以下顺序分轮运行。耗时取决于硬件。多进程动态分配、置换表缓存与时间限制会造成结果差异。

```powershell
.\supplement.exe 14 0 40000 3 6000
.\supplement.exe 16 0 380000 3 40000 6 800
.\supplement.exe 2 focus 2000000
.\supplement.exe 2 focus 10000000
.\supplement.exe 2 hard 90000000
.\supplement.exe 4 focus 25000000
.\supplement.exe 4 fast 500000
.\supplement.exe 3 fast 12000000
.\supplement.exe 14 7 16000 7 250000
```

第一个参数是进程数（1–20）。数字模式后续参数每两项一组，依次为阶段和请求节点预算。阶段 0–6 按汇总表顺序从最小谱到原始 wl，覆盖该阶段及之前的待查局面。阶段 7 只重试无评分记录。首次试跑的部分最小谱叶子在 35,000 节点预算下已达标，后续沿用该结果。大谱使用较低预算广查，普通评估值仍需后续加深。

`focus` 仅加深最小谱未达 33 手目标的叶子，`hard` 只重查最小谱未报杀的叶子，`fast` 只重查至 _fast 阶段仍未报杀的叶子。三种模式将结果暂存于 `map/v65-v68/wl_rapfi_deep.tmp`，下次使用数字阶段参数时自动合并。常规搜索每进程一个引擎线程，单局时间参数 120 秒。`hard` 每进程两个引擎线程，时间参数 600 秒。常驻进程发送 STOP 与 ABOUT，收到确认后再加载下一局。

