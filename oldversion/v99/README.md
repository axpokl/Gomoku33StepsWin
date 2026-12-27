# v99 计算与恢复

在项目根目录运行，编译方式同 v98。完整复算依次运行 search99、deep99、count99、impact99，最后 python oldversion/v99/stats.py save 比较两版并整理表格。复算会覆盖本版数据，请在副本操作。

仅在初筛完整、深搜中断时，停止计算后运行 python oldversion/v99/recover.py 检查。加 save 会先保留中断文件，再按完整任务和证书边界截断并去重。然后运行 resume99 补算，每项都刷新文件。确认各线程 R 记录编号无重复且恰好等于初筛未通过编号，再执行 count99 和 impact99。恢复脚本中的 39871 为本次初筛未通过任务数，重跑初筛后需核实。

count99 包含 apply.c，按手数自上而下选择可达的同型引用，再反向递推手数。impact99 独立读回增量。计算前请预留约 15 GiB 临时空间。
