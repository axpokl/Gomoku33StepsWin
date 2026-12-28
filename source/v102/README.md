# v102 复算说明

从项目根目录运行。沿用 v101 的完整图和历史证书，不需要解压其他历史包。以 MinGW GCC 编译 search、deep、tail、count、impact、rank 的 C 文件，程序名加 102.exe。使用 -O3 -march=native -Wl,--large-address-aware -lwinmm。程序按 20 个逻辑处理器分配工作。

## 核对现有结果

建议在副本操作，输出会覆盖本版结果。预留 15 GiB 临时空间。依次执行以下步骤。

1. python oldversion/v102/audit.py 检查分片任务和 Rapfi 记录。
2. count102 回放证书，核对同型入口，并从 H8 递推，最后按完整棋盘合并统计。
3. impact102 从磁盘重新读回增量，检查白防、应手、手数和同型一致性。rank102 再次重建可达图并生成待证分支排名。
4. python oldversion/v102/stats.py save 以及 python oldversion/v102/audit.py report 复核待证子集、分手数变化与每条末手证据。任务数量断言按本次保存的数据设置。

## 重新选招

先运行 search102，然后执行 deep102 和 tail102。三者会覆盖对应分片。Rapfi 首档 9,000 个搜索节点，第二档 350,000 或 1,800,000 个。上游递归最多检查三层真实白防，每个本地算杀候选限时 100 毫秒。计时及搜索调度可能使重算结果不同。搜索结束按前述顺序核对。

tail_replace.csv 中的 part 为 0 至 19 时引用 v102 的 tail 证书。20 至 39、40 至 59、60 至 79 分别引用 v101 的 tail、extra、retry 分片，编号为 part 对 20 取余。按 source 和 source_white 取证书，transform 将目标棋盘变换到证据棋盘。完整加载顺序见 rank.c 中的 load102。
