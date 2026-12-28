# v100 复算

从项目根目录操作。使用 MinGW GCC，依次将 search、deep、count、impact、rank 的 .c 文件编译为同名加 100.exe，参数为 -O3 -march=native "-Wl,--large-address-aware" -lwinmm。count 包含 apply.c。依赖旧版本源码以及 AI/Rapfi。按当前机器的 16 个性能核逻辑线程和 4 个能效核逻辑线程配置。

## 已有结果的核对

请在副本中重算，避免覆盖正式结果。使用 Python 3 运行 audit.py 核对任务，再执行 count100、impact100、stats.py save、audit.py report、rank100。两个 Python 脚本在 oldversion/v100 中。磁盘预留 15 GiB 临时空间。完整回放需要旧版本增量，对照表的预期数量对应本次已保存的数据。

count100 读取已保存的候选并回放证书，生成换招、父节点、链接、同步表和去重结果。impact100 读回正式增量，检查白防、链接、手数和改动涉及的同型应手。rank100 从 v100 的有效图计算剩余待证分支的独占量。按 exclusive 数值降序排列 upstream.csv 即可恢复报告顺序。

## 重新搜索

先运行 search100 再运行 deep100。重新搜索会覆盖本轮日志和证书，且受 CPU 调度、引擎选招和时限影响，实际数量可能改变。每个任务结束都会刷新记录。Rapfi 第一档 5,000 个搜索节点，第二档 64,000 或 210,000 个节点，按下游待证路径数选择。两次推荐允许相同，推荐顺序只影响候选优先级。应用时重新检查各新增叶子的证明。旧版计算器及棋谱仍用对应 oldversion 源码和 archive 中的恢复说明。
