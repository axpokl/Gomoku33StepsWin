# 归档与恢复

[棋谱主线](../README.md) · [包校验表](archives.csv) · [成员校验表](entries.csv)

正常使用运行根目录的 Play.bat、verify117.bat 或 verify121.bat。脚本只解开当前用到的包，在项目内完成解码、校验与编译，退出时删除本次临时目录。

手动恢复原始成员可用 `powershell -ExecutionPolicy Bypass -File map/archive/records.ps1 -Restore v121`。可选 wl、raw、original、v117、v118、v120、v121、all。v118 只保留 v117 的独立任务索引。v120 与 v121 的 group_eval.dat 需要通过 [run.ps1](../../source/v120/run.ps1) 中的 layout 和 codec 解码为 CSV。手动恢复的大文件无需提交。

需要单独查看折叠谱时，运行 `verify121.bat -ExportBook` 即可核对并导出 `map/v121/play_00.csv`。不会覆盖内容不同的本地文件。
