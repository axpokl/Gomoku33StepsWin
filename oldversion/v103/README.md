# v103 复算说明

在仓库根目录运行。原环境为 Windows、MinGW GCC、20 个逻辑处理器。临时分桶及快照建议预留 16 GB。正式输出按版本保存在 map/v103，原始证书、搜索记录和 Rapfi 日志存放在 map/archive/v103。

## 核对已保存的结果

请在项目副本复算。程序会覆盖同名的临时表及部分报告。原始数据恢复后无需重新调用 Rapfi。旧版棋谱未改动部分继续使用原证据。

1. 用 PowerShell 执行 ./map/archive/records.ps1 -Restore v103，恢复 940 份原始记录。先用 ./map/check.ps1 -CheckArchives 核对压缩包。
2. 用 prep103 重建白后局面归并索引。old103 读取 v102 并输出原图快照和同型入口。两者都使用 base.h 中的 v102 读入逻辑。
3. 依次运行以下命令，每一步退出码应为 0。verify103 独立重放本轮本地证书，检查胜负方向、Rapfi 的终局手数、落子及主变化首招。total103 写回合并后的棋谱，read103 重新读入分片，stats.py 再从棋谱构建每个待证黑后局面。

    ./verify103.exe local 20 more 20 ai10 48 ai11 48 ai20 40 ai21 40 ai30 12 ai31 12
    ./total103.exe
    ./read103.exe
    python oldversion/v103/stats.py

graph_ok=1 表示图、白防、应手与限手关系复核通过。尚有仅由 Rapfi 确认的局面时，不能据此宣布 33 手证明完成。重放证书不等于在新机器上重测耗时。

## 编译与重新搜索

对 search、prep、old、local、more、ai、verify、total、read 分别编译，下面以 read 为例。finish.c 是 total 和 read 复用的合并逻辑。search.c 沿用 v92 搜索器。prep 和 old 从 v102 读回全谱。编译选项中的 large-address-aware 用于原 32 位编译器。

    gcc -O3 -march=native oldversion/v103/read.c '-Wl,--large-address-aware' -lwinmm -o read103.exe

这次先运行 search103 1 0 99726 20 复查全部原叶，直接成功数为零。若复算中出现直接通过，应另行保留其证书，当前这份成谱程序固定按全部原叶都需要展开处理。接着运行 prep103、old103、local103 和 more103。AI 阶段按第五轮编号奇偶分两批，两组各自依次执行。以下给出偶数组，奇数组把第一个参数 0 换成 1，同时将 ai10、ai20 替换为 ai11、ai21。

    ./ai103.exe 0 1 48 3
    ./ai103.exe 0 2 40 5 ai10 48
    ./ai103.exe 0 3 12 6 ai10 48 ai20 40

第一档从 900 个搜索节点开始，补算最高达到 3,200,000。旧招在严格限手下未成功时，最后一档允许重新选招。成谱前要求 unresolved.csv 只有表头。并行顺序和计时可能改变复算结果，本版数量断言和证书归档对应本次原始数据。

## 文件关系

- schema.h 定义原始记录。dat 以小端方式保存 Hit，每条 20 字节。job 为第五轮编号乘 225 加白点，点号从 A1 为 0 起按行排列。白后同型合并按最严手数选代表。
- 证书与各自的 dat 按顺序取用，只有类型 2 和 3 需要读取 proof。AI 日志里的任务编号为 job 乘 8 加方向。类型 4 必须在黑落子之后得到限手内的负向杀棋分数，并且首着与主变化一致。
- align.csv 同步旧入口，reused.csv 记录复用证据，links.csv 记录新引用，bounds.csv 记录向上回推的手数。旧根证书在 v92/root_0_17.proof，原局面来自 v91/pending_unique.csv。
- archive.py 用于重新生成这次的证书归档及两份校验清单。只有全部 940 个成员都存在时才可运行。当前计算产生的 scratch_*.bin 是本地临时文件，可在完成复核后清除。
