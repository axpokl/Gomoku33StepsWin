# 归档和恢复

当前只保留原始导出、W/L、v117 全谱证明、v118 无损应手表、可选的去重任务索引与 v119 统一估值压缩表，共 6 个 ZIP，26 个成员。用 [archives.csv](archives.csv) 核对包哈希，用 [entries.csv](entries.csv) 核对成员。文件布局见[主线说明](../README.md)。

在项目根目录运行 verify117.bat 会临时解包并回放。手动提取可在 PowerShell 运行 `.\map\archive\records.ps1 -Restore v117`，也可指定 v119、v118、wl、raw、original 或 all。raw 恢复为 map/history/00_rapfi_raw.csv。手工解出的数据包含超过 100 MB 的文件，保留相应 ZIP 即可。


