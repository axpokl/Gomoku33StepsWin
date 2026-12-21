# v79 放宽限手、减少节点试验谱

从 v78 R7 独立派生，原文件不变。采用 15 × 15 自由五子棋，黑先 H8，黑白各落一子都算一手。新方案允许局部分支超过旧上限，全局仍须在第 33 手或之前结束。候选优先比较棋谱节点数，同样大小再比较最坏手数。采用有限搜索，不能保证找到了全局最小的棋谱。

[完整对照表](../../map/h8_v79_relaxed33_few_progress.md) · [当前棋谱](../../map/h8_v79_relaxed33_few_merged.proof) · [逐点改招](../../map/h8_v79_relaxed33_few_changed_edges.csv)

## 1. 怎样区分新旧棋谱

本版文件统一以 map/h8_v79_relaxed33_few 开头。各版 summary 标明 RELAXED33_FEW。二进制沿用 v78 R7 的格式，以文件名和配套表区分。按顺序生成的四份谱为 _direct.proof、_compact.proof、.proof、_merged.proof。最后一份是当前版本。中间结果可单独复查。

- changed_edges.csv 比较两个版本中相同父编号、相同白点的原缺口和原下层引用。只列改了黑招、引用、类型或上限的记录。直接按 current_path 摆棋再走 white，old_black 与 new_black 是同一方向的坐标。black_changed 为 1 表示实际改招。GAP 的原黑招只是候选。新增父节点可在 merged_nodes 和 merged_updates 中查找。
- DEEPER_RELAXED33 表示本条证明超过旧边上限。BUDGET_ONLY 表示上限调高、尚未证明。WITHIN_OLD 表示现上限未超过原值。完整证明仍要求所有相关白防都通过。
- raised.csv 列出上调预算的保留父编号。merged_updates.csv 还包含新增、缩短或取得证明的父节点。各阶段的 updates 都对比 v78 R7。各阶段的 moves 只记当次改动，采用内部保存方向，可能与可见路径不同。
- diagnosis.csv 对照原来所有未通过的父节点。DIRECT 为本层缺证明，DESCENDANTS 为只等下层，BOTH 兼有两者。RETIRED 为原编号已退出。原编号留在谱中且通过独立验证才计入原编号新增已证。
- open_parents.csv 和 merged_pending.csv 分别按父局面和实际缺失的白点列出。后者 cap 为该未证白点当前保留的参考上限，DEADLINE 反映旧预算，仍可在 33 手内重搜。未通过不等于白棋能守住。
- 同一父节点的 cap 是预算，proven_total 是从 H8 算起的已证最坏总手数。每个下层引用的上限与目标节点同步。已证父节点取所有白防的最大值。未证父节点只调预算，proven_total 为 0。longest_known 只反映已证部分。

## 2. 怎样计算

1. diagnose 用 Rapfi 对原未证父局面、回退一步的黑招和部分缺口给出建议。ai.csv 中 mode 0 才是原父局面，此时轮到白棋，move 是白棋的候选。mode 1 和 2 分别为上游改招、局部补点。每局预算 28,000 个搜索节点。black_total 为引擎报告的黑胜总手数，0 表示未报出黑胜。该数值只用于搜索提示。
2. direct 重算未证叶和原来连接下一层的应手。compact 回看上游黑招，按独占节点数比较完整子树。旧已证子树只有找到更小的证明才在此阶段替换。compact_choices 是评估记录，某些方案会因更上层的改招而退出。
3. hints 给直接缺口不超过四个的局面追加每局 40,000 节点的 Rapfi 搜索。extend 对小缺口尝试最多四层白黑应手，对其余位置尝试快速算杀。接入所有找到的完整证明，允许本步临时增大。selection 中 added_nodes 计新增树减去被替换的缺口。
4. merge 从下往上比较八种对称方向，逐格核对棋盘。只用已证的等价局面替代，保留原来的真实白点。sync.h 负责回推所有上游手数并清除不再可达的分支。
5. verify 不调用 Rapfi 或搜索程序。从 H8 检查每个合法白点和对应黑招，逐点回放成五、VCF 和 VCT，核对对称映射、引用及手数。未证项保持缺口。report.cjs 另行解码两份棋谱，核对总手数和原缺口去向，恢复示例坐标，生成统计表。表格核对不能代替 VCT 回放。

## 3. 如何复核

在项目根目录运行。只需独立复核当前棋谱时用第一条命令即可。返回 0 表示根已证，1 表示证明仍有缺口。出现校验报错时结果不可用。报告中的回放时间取自生成该阶段统计时的运行。

```powershell
.\verify79.exe map/h8_v79_relaxed33_few_merged.proof
node oldversion/v79/report.cjs
```

重新编译需要 Windows 版 GCC 和项目所引用的旧版源码。下列命令只编译程序。重算会覆盖 v79 的同名结果，保留 v78。需要重算时，从根目录依次运行 diagnose79、direct79、compact79、hints79、extend79、merge79，然后用 verify79 分别接参数 direct、compact、few、merged 更新阶段报告，最后运行上述 Node.js 报表脚本。若要复用原候选可跳过 diagnose79，只有在 compact 结果匹配时才能复用 hints79 的输出。

```powershell
foreach ($name in 'diagnose','direct','compact','hints','extend','merge','verify') {
  gcc -std=gnu11 -O3 "oldversion/v79/$name.c" -o "${name}79.exe"
  if ($LASTEXITCODE) { throw "Build failed $name" }
}
```
