# v108 复核和搜索说明

## 一、复核这次修改

工作目录为项目根目录。建议在干净的副本里运行，预留 20 GB，使用 64 位 Windows、MinGW GCC、Python 3.10 和 PowerShell。搜索程序沿用本机 20 线程亲和性设置。任一步退出码非零都应停止。复核使用保存的证书，不需要运行 Rapfi 搜索。

1. 运行 ./map/check.ps1 -CheckArchives，再运行 ./map/archive/records.ps1 -Restore v108。恢复的 new.csv 和原始分片属于临时文件，上传保留归档即可。
2. 运行 python oldversion/v108/restore.py。它在 map/v108/scratch 中复制旧谱并按摘要恢复 v104 至 v106 的分片，调用下列旧程序生成 map/v108/scratch_graph.bin。运行前应确保这两个临时路径不存在。旧程序若不存在，可根据 v104 至 v107 的说明编译，文件名依次为 base104、jobs104、cert104、prepare106、verify106、mode106、snapshot107。
3. 编译并运行下面的命令。merge.c 是已生成的源码，build.py 从 v107 的 policy、sweep 和 extended 模板重建它，并生成 stats.py、check.py。reader.h 定义本次证书读回规则。

    foreach ($n in 'merge','audit') {
        gcc -O3 -march=native "oldversion/v108/$n.c" '-Wl,--large-address-aware' -lwinmm -o "${n}108.exe"
        if ($LASTEXITCODE) { throw $n }
    }
    ./merge108.exe 13
    if ($LASTEXITCODE) { throw 'merge' }
    ./audit108.exe
    if ($LASTEXITCODE) { throw 'audit' }
    foreach ($n in 'stats','check','focus','stages') {
        python "oldversion/v108/$n.py"
        if ($LASTEXITCODE) { throw $n }
    }

4. 先看 merge 的最后一批证书数、graph_ok、checked、H8、pending、ai 和 conflicts，再看 audit 的 table_ok。focus.csv 按原父局面编号对照两个防点。H8_path 使用从天元走过来的方向，其他坐标使用 black 和 white 两列的局部方向。kind 为 1 表示直接成五，2 为 VCF，3 为 VCT，8 为转入子树。subtree_local 还要求子树没有依赖引擎的叶子。
5. 本次复核继承 v107 已通过的部分。要审核 v107 的历史证书，请另按 [v107 复算说明](../v107/README.md) 和前序说明逐版回放。audit 只读完整应手表，核对可达性、白防、黑招、方向、链接手数和所有白后同型局面的选招一致性。它无法单靠应手表验证叶子杀法。

## 二、记录如何对应

input.h 按 v107/extended/ranked.csv 的顺序，先取第 13 手有两个直接防点的父局面，再取其余父局面。各条 defenses 从左到右编号，任务号从零开始。trials.csv 的 part 除以 20 取商为批次，余数为文件号。第 0 批使用 result 和 local 文件，后续为 deep 加批次编号。offset 和 end 为证书字节范围。第 13 批允许多线程尝试同一任务，只写入首份成功结果。并发进度行可能交错，统计以分片为准。

基于 v107/extended 的完整图应用 removed、change、new、bounds 和 parents。新父局面编号从 1454727 起。origin 对应原始子树，adopt 指明同型合并后的引用。change 与 adopt 中负来源表示任务号的负值再减一，其余为来源父编号乘 225 加白点编号。变换从本局面转向来源。new.csv 存在 v108 归档中。直接走棋只用 [play_00.csv](../../map/v108/play_00.csv)。

legacy.csv 保存首次从完整应手表查出的旧谱冲突。merge 先将其作为同型索引的入口，再从底谱加载同组的全部记录统一选招。不得用校验通过后只含表头的 conflicts.csv 替换这个文件。核对的目标为 333,705 个父局面、59,513,709 个去重叶子、0 个待证叶子和 0 个同型选招冲突。

## 三、重新搜索

只在新副本中重新搜。按上面的编译方式编译 solve、deep、assist、target、force、last。执行 solve108，再分别给 deep108 传入 1 到 5，assist108 传入 6 和 7，target108 传入 8 和 9，force108 传入 10 至 12，last108 传入 13。每次按递增顺序单独调用。保存首批输出至 solve.log，以后保存至 deep 加批次号的 .log 文件。第 6 批以后用项目里的 Rapfi 选招。运行耗时与调度会影响找到的路线，重新搜索的任务规模可能变化，last 只接受最多 20 个剩余任务。archive.py 用于本次原始记录和 new.csv 归档、逐文件核对及更新索引。
