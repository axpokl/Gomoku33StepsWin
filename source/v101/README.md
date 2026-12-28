# v101 计算与复核

从项目根目录执行。旧版本的源码、地图和 Rapfi 目录都要保留。使用 MinGW GCC，按 v100 的编译参数编译 search、deep、tail、extra、retry、count、impact、rank 的 .c 文件，程序名加 101.exe。count 包含 apply.c 和 tail_apply.h。20 个线程优先使用本机 16 个性能核逻辑线程。

## 复核保存的结果

在副本中操作，输出会覆盖当前增量和统计。预留 15 GiB 临时空间。

1. 运行 python oldversion/v101/audit.py 核对分片任务和两档 Rapfi 记录。
2. 依次运行 count101、impact101 和 rank101。前者并行回放全部新增杀法，按固定顺序合并、递推手数并去重。后两者分别读回增量，核对所有可达父节点的应手和手数，统计原始待证引用的可达性与独占量。
3. 运行 python oldversion/v101/stats.py save 和 python oldversion/v101/audit.py report。脚本还会对照本次第一遍结果的摘要并检查末手重复记录。

## 重新搜索

按 search101、deep101、tail101、extra101、retry101 的顺序执行，再进行复核。若重新搜索，机器负载和引擎首选会影响结果，audit.py 中对应这次实测的固定数量及 pass1.sha256 仅适用于原始分片。

- search 从 v100 有效图挑选仍含待证路径的分支。Rapfi 的第一档预算为 18,000，第二档按任务使用 145,000、600,000 或 2,400,000 个搜索节点。
- deep 的记录给出证书起止偏移量。先序记录依次写白招、黑招和类型。类型 6 后面递归存放整层白防，其他类型写总手数、耗时、证明树大小和对应证书。回放时按棋盘空点数检查每层完整性，禁止重复白招。
- tail、extra、retry 仅调整现有末手，不增加棋子层数。tail_replace.csv 中 part 为 0 至 19 时使用 tail 分片，20 至 39 使用 extra，40 至 59 使用 retry，分片编号为 part 对 20 取余。以父编号和白招在证书清单中定位。新棋谱的读取顺序可参考 rank.c 中的 load101，须包含 tail_replace.csv 并为新父局面分配子树链接。
