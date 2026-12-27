# v104 复算说明

本版读取 v103 和之前版本的成谱数据，寻找替代应手，再从 H8 检查白防、手数和待证叶子。搜索与证书回放用 C，汇总对照和归档用 Python。结果见 [v104 报告](../../map/v104/README.md)。

## 一、复核保存的结果

以下在项目根目录用 PowerShell 执行。复算会重写若干同名 CSV，建议使用项目副本，预留约 16 GB 临时空间。原环境为 Windows、MinGW GCC、20 个逻辑处理器。程序沿用原机器的线程亲和性设置。编译时需要保留前序版本的源文件。各步骤遇到非零退出码应停止。

先检查压缩包，再恢复本版 508 份原始记录。无须重新启动 Rapfi。以前版本未改动的部分沿用原证据。若要重新检查旧版证书，参阅 [v103 说明](../v103/README.md)。

    ./map/check.ps1 -CheckArchives
    ./map/archive/records.ps1 -Restore v104

编译并按顺序执行。large-address-aware 用于本机 32 位工具链。

    foreach ($name in 'base','jobs','cert','policy','count','paths') {
        gcc -O3 -march=native "oldversion/v104/$name.c" '-Wl,--large-address-aware' -lwinmm -o "${name}104.exe"
        if ($LASTEXITCODE) { throw $name }
    }
    foreach ($name in 'base','jobs','cert','policy','count') {
        & "./${name}104.exe"
        if ($LASTEXITCODE) { throw $name }
    }
    python oldversion/v104/stats.py
    if ($LASTEXITCODE) { throw 'stats' }
    ./paths104.exe

1. base 从 v102 和 v103 的第五轮分片、链接和换招表还原 692,669 个父局面，建立临时快照。
2. jobs 从旧待证清单向上合并 204,221 个选招任务。cert 检查候选证书、搜索时间、限手及引擎记录。
3. policy 回放补算证据，比较选招并写出 v104 差异表。按实际可达关系逐点复核白防、合法性、同型应手和总手数。
4. count 重新读回差异表，核对具体来源和方向，从 H8 计算可达性，再自下而上回推手数。用 256 个临时分桶和完整棋盘比较去重，核对 graph_ok=1、H8=33、pending=15298。这里只检查本版成谱和证据的对应关系，仍有引擎结果时不能据此宣布独立证明完成。
5. stats.py 独立重建待证叶子，逐个比较全部棋子位置和最紧限手，并写出按难度及深度的对照。paths 为排名表中的 13,439 个父局面各生成一条 H8 实际路径，校验方向并还原每个待证防点及黑棋应手。

## 二、数据关系

- map/v104 的 change.csv 在旧父局面上按白招替换黑招或子树。new.csv 对每个新局面写一个默认黑招，normal 列逐项列出采用它的白招，exceptions 另含例外黑招。每项均有手数和类型，类型 4 表示仅有引擎证据，8 指向另一父局面。
- change 和 adopt 中的 source 为负时，用 -1 - source 得到任务号。非负时为来源局面编号乘 225 加白点编号，A1 为 0，同一行向右递增。transform 将本局面转到来源方向。origin.csv 保存候选记录在原始文件中的位置。
- parents.csv 是增量索引，removed.csv 记录断开后无法从 H8 到达的旧局面。全谱统计请读 graph.csv、unique.csv。new_unique.csv 只统计新父局面直接连接的叶子，与旧叶子有重叠。
- 计算期间 scratch_ 开头的二进制文件只供本机复算，不能跨编译环境复用。map/archive/v104 的两个压缩包才是本版保留的原始搜索记录。archive.py 用于原始记录齐全时打包，核对每个成员后更新归档清单。

## 三、搜索程序

tail、hint、probe、cover、assist、sub、second 用于末端重选、上游候选和全防搜索。again 对首轮仍需引擎的局面继续尝试本地杀法。survey、special、front、prior、deep 用于少量困难分支的专项比较。部分试验未进入最终棋谱。

这些探索程序有本批次固定的任务号和数量检查。重放使用归档中的首轮中间表 second_pass.csv，不能用最后一轮的待证清单替代。重新计时搜索可能产生不同的结果，核对本版请按第一节复算。
