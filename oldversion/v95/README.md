# v94 和 v95 复算

程序从项目根目录执行。编译各目录下的 C 文件使用 MinGW GCC，选项 -O3 -march=native -lwinmm，可执行文件名为源文件名加版本号。例如 oldversion/v95/verify.c 编译为 verify95.exe。搜索和证书回放使用 C，导出和独立挂接检查使用 Python 3。当前并行程序按本机 20 个逻辑处理器设置。

## 复核现有结果

1. python oldversion/v95/audit.py 直接检查棋盘转换、入口、手数及剩余清单。无需运行搜索。
2. search94.exe prepare 生成 map/v94/tasks.bin。check94.exe 和 check95.exe 分别回放两版第三轮候选并与历史谱核对。verify95.exe 回放第四轮两批证书。三者都会刷新各自的候选筛选表。
3. python oldversion/v95/export.py 生成累计增量表并回推入边。若要复算 v94 中间版，先使用 oldversion/v94/export.py。
4. 在每次全局归并前单独运行 retain92.exe，随后按版本执行 merge94.exe 或 merge95.exe。完成后运行对应的 export.py compare。归并会消耗上一步的临时桶，建议预留 15 GiB。tasks.bin 是可再生缓存，复算后可移除。

## 重搜

重搜会覆盖证书，限时结果可能不同。请在副本中依次执行 search94.exe（无参数）、check94.exe、v94 导出及全局合并，再运行 focus95.exe、check95.exe、leaf95.exe、end95.exe、verify95.exe、v95 导出及全局合并。v94 与 v95 均使用 v93 和更早版本的正式谱；v95 读取 v94 的编号与证书。最终执行 audit.py。
