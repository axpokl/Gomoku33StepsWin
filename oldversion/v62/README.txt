# Gomoku33StepsWin v62

目标为 15×15 自由五子棋，黑 H8 开局，黑白共 33 手以内取胜。当前完整结论仍为 UNKNOWN。

## 三个程序

所有命令均在项目根目录运行。双击运行需要查看日志时可在终端使用以下命令。

    make.bat
    prune.exe
    pack.exe
    pack.exe check
    vct.exe search 256 4096 10
    vct.exe audit
    vct.exe gaps 20000 200000 10
    vct.exe probe 5043 h7 20000 200000

make.bat 使用 MinGW GCC 编译三个程序并自测。run.bat 执行编译、两阶段构建、全量搜索、审计和重点加算，覆盖同名产物。
prune 只读取原库，输出 01_prune。pack 只读取第一阶段 TREE 生成 02_pack，check 重新读取两棵树逐个白点验证压缩往返。
vct 的 probe 只需第一阶段 TREE，按原始节点 ID 和白点（或 all）检查。search、gaps 需要两棵树和映射表，前者全量，后者仅对已记录但没有直接应手的点加算。两个预算分别限制单个防守位置的 VCF、VCT 黑棋递归次数，第三个数字为线程数。两轮结果各自保留，不把加算成功自动当作全树通过。
search 返回 0 表示根通过，3 表示尚未证明或已反驳。gaps 的返回值仅针对子集。audit 返回 0 表示树、CSV、路径、默认表、搜索结果和汇总的一致性检查通过。单独改变前序文件后应按顺序重建后续文件。

## 原始数据与两个阶段

rapfi_with_depth.csv 是这份 3,265,798 条记录的原始快照。沿用原名，派生文件省略公共前缀。
历史路径为原库 → h8（含黑 H8）→ wl（含 W/L 等标记）→ wl33（按估计总手数筛选并展开对称）→ wl33p（黑胜方向）→ wl33w（旧程序删除 L 叶后建树）。v62 不从已筛选的表开始。

01_prune/h8_33.tree 是第一阶段实际路径树。黑棋刚下完为一个节点，一条边保存白、黑各一手。不同路径没有合并，不使用默认招。查询数据库时允许八种对称。
以当前 ply + 30000 - abs(value) 计算总手数估计。只在合格 W/L 记录中按总手数选择最快黑招，同分按规范方向坐标顺序选一招。对没有直接应手的白点保留任务。原库的 value、bound 只作为参考，不能充当独立算杀。L*、超预算和未标注的白棋防守都保留标记。
同前缀 csv 为节点表。_paths 为路径，_edges 为已选边，_defenses 为合格白棋防守与候选数，_frontier 为所有待算点。_leaves 区分原始 W 叶 W_RAW 与过滤后 W 叶 W_CUT。_gaps 区分原始 L 叶 L_RAW、过滤后 L 叶 L_CUT、L_STAR、OVER_33 和 OTHER。待算点和白棋落点集用 a 到 o 开始的坐标连续表示。
_bridges 保存反查建议。把一个黑子从合格 W 棋盘去掉，查找能与缺少合格 L 的白棋局面相接的坐标，再检查完整棋盘相等。每个落点仅列最快候选之一，未自动采纳为证明。_gaps_search 为全量搜索的对应子集，_gaps_deep 为加算结果。用 parent 和 white 与 _gaps 对照。
示例 5043 为 H8 G7 I7 H9 I8。白 H7 对应原库 index 96353，value 29965，bound lower，总手数估计 41。黑 I9 后可转入原库 index 183257，value -29990，bound exact，估计 17。两行的 bound 不同，不能只依据白棋记录删掉该防守，也不能把黑棋候选直接算成必胜。

02_pack/h8_33_pack.tree 从第一阶段树独立构建。_rules 为按黑招分组的适用范围，_edges 中星号取父节点 default_black，只覆盖列出的白点。每条白棋分支仍单独保留子树和变换。_map 将未压缩 ID 转成代表 ID。以 a1 为原点，变换编号按位依次执行，1 交换 x/y，2 翻转 x，4 翻转 y。to_child 在父坐标系落两手后执行，to_rep 从未压缩局面直接变到代表方向。逆映射反向执行。TREE 使用本版 MinGW 小端结构 G33V62BK 和 G33V62PK，含白点分类位图。
_search_moves 记录每个代表局面的每个待算点、搜索方法、第一手和深度。_search.csv 为状态，_search.txt 为总结果。搜索枚举连续冲四和部分活三攻击，白棋只有面临立即成五才简化强制响应，其他入选威胁逐点检查。黑方选择性搜索可能漏杀。LIMIT 表示用尽预算，UNKNOWN 表示未证明，二者都不能推断白必胜。

## 怎样读条件验证

01_prune/h8_33_audit.txt 分三列。any 在固定的合格数据库图上遍历黑棋全部备选，fastest 只考虑最快的全部同分招，selected 从磁盘重新读取实际剪枝树。白棋取所有防守的交集，黑棋取可选招的并集。只在相同假设下对比三列。
- eligible_W_leaves_only 只信筛选后的 W 叶。存在无合格黑棋应手的 L 叶时，不能通过。
- eligible_W_and_L_leaves 同时信任筛选后的 W 叶和 L 叶，仅对有合格记录的边验证。这项 PASS 依赖假设，包含筛选新产生的叶子。
- all_recorded_white 对筛选外的已记录白点也要求有证明，缺少已接入的证据则报告 UNPROVEN。
- all_legal_white_assume_W_leaves 对内部节点检查全部合法白点，假设 W 叶成立。未知应手不视作胜利。
- eligible_WL_nonincreasing_total 额外要求每一手的估计总步数不增加。
- raw_true_leaves_only 仅信原库中没有后续记录的合格叶节点，对只有筛选外后续的分支不作成功假设。
以上三列均以合格 W/L 为候选边，不是对全部可能棋局的穷举。UNPROVEN 表示这套证据不充分。只有将缺失白点、筛选边界、叶节点分别证明之后才能宣称 33 手必胜。

## 历史资料

history/pre61.zip 完整保留当时归档的旧文件。h8.csv、wl.csv、wl33.csv、wl33w.tree、proof.tree、wl33ws.csv 和两个旧程序在 history 内可直接访问。旧 verify_carpet 和 proof_unique 的对应源码在 oldversion/v47、oldversion/v60。history/v61 是上一版成果，history/v61_backup 是先前保留的测试副本。新版程序不使用这些备份。history/version_names.csv 是 63 个旧版本目录的改名前后对照。
oldversion/v62 仅存 C 代码、头文件与说明。对话与目标保留原文。
