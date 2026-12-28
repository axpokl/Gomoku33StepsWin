# v105 复算说明

本版与 v104 共用 v103 底谱和 v104 证据池。v105 的 change、new、removed、adopt、origin 等表是相对 v103 的累计修改，直接选用 v105 这一组。不要把 v104 和 v105 的修改表连用。表的含义见 [v104 说明](../v104/README.md)。

在项目副本的根目录复算，环境和临时空间要求同 v104。执行以下步骤时逐项检查退出码。程序会重写统计和棋谱输出。

1. 用 ./map/archive/records.ps1 -Restore v104 和 ./map/archive/records.ps1 -Restore v105 分别恢复两批原始记录。按 v104 说明运行 base104、jobs104、cert104 生成三个临时文件。
2. 按下面命令编译。policy、count 和 paths 是 build.py 从 v104 源码生成的本版实现，已随附。extra.h 负责读入和回放本版全防证书。无需再调用 Rapfi。

    foreach ($n in 'policy','count','paths') {
        gcc -O3 -march=native "oldversion/v105/$n.c" '-Wl,--large-address-aware' -lwinmm -o "${n}105.exe"
        if ($LASTEXITCODE) { throw $n }
    }

3. 依次运行 ./policy105.exe、./count105.exe、python oldversion/v105/stats.py、./paths105.exe 和 python oldversion/v105/trace.py。预期 graph_ok=1、H8=33、pending=14178。trace 按保存路径追溯 v86，直接读取两个原始 ZIP，并完整比对第 13 手待证棋盘。
4. 若需重新搜索，tasks.py 从 v104 路径建立任务。用同样选项编译 hunt.c 和 outer.c，执行 ./hunt105.exe 0 42 及 ./outer105.exe 42 225。两批独立搜索，第二批按指定参数标记文件，跳过第一批常规候选。线程调度和限时会改变结果。复核归档请保留原始任务表和对应证书。
5. origin 表中 hunt 来源的 part 0 至 19 对应 cert0，20 至 39 对应 cert42 的分片号减去 20。archive.py 打包并核对 80 份原始记录。候选证据含未选用的结果。完整棋谱及结论见 [v105 报告](../../map/v105/README.md)。

