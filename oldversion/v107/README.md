# v107 复算说明

v107 在第六轮内优化。当前版使用 map/v107/extended，各试验共用 v106 换招后的底谱。各阶段保存的换招表都相对 v106，不要顺次叠加。程序和统计请在仓库根目录的副本中运行，避免覆盖现有结果。

## 一、复核现有证据

原环境为 Windows、MinGW GCC、20 个逻辑处理器。临时快照和去重分桶建议预留 16 GB。命令遇到非零退出码应停止。

1. 用 ./map/check.ps1 -CheckArchives 核对压缩包，再运行下面的命令。归档内的原始工作文件只供复算，上传时保留压缩包。

    foreach ($v in 'v104','v105','v106','v107') {
        ./map/archive/records.ps1 -Restore $v
    }

2. 依据 [v106 复算说明](../v106/README.md) 依次执行 base104、jobs104、cert104、prepare106、verify106、mode106 replay。verify106 使用 local 20 more 20 ai12 40 ai22 32 参数。接着编译并运行以下三个程序。源码已生成，不需要先执行代码生成脚本。

    foreach ($n in 'snapshot','sweep','extended') {
        gcc -O3 -march=native "oldversion/v107/$n.c" '-Wl,--large-address-aware' -lwinmm -o "${n}107.exe"
        if ($LASTEXITCODE) { throw $n }
        & "./${n}107.exe"
        if ($LASTEXITCODE) { throw $n }
    }
    python oldversion/v107/extended.py
    python oldversion/v107/track.py
    python oldversion/v107/check.py

3. snapshot107 读回 v106 并生成临时快照。sweep107 从三个任务批次和三组直接算杀记录取证，回放本地证书，核对引擎记录，在同一白后局面只保留一个黑招，按待证分支数、子树大小和手数选择。写完修改表后重新加载原始快照和修改表，遍历 H8 可达图，回推限手、对称去重并导出实际路径。extended107 从快照和 CSV 另行生成紧凑棋谱并逐条读回。最后三个脚本分别重建待证集合、逐条追踪 51 个原局面、由实际路径独立重建待证棋盘及限手。
4. 核对 graph_ok=1、checked=1、H8=33 和 check.py 的 OK。共用旧谱未改动部分的证明。无需重新调用引擎就能核对已保存的结果。存在仅 Rapfi 通过的叶子时，仍不构成完全独立的证明。

## 二、文件关系

- 直接阅读整谱用 [play_00.csv](../../map/v107/extended/play_00.csv)。证明复核使用 v106 加上 extended 目录里的 change、new、removed、bounds、adopt、origin、direct、parents 等表。parents 为增量表，不能用其行数代替全谱父节点数。
- change 和 adopt 的 source 为负时，任务编号为 -1 - source。其余表示来源父节点编号乘 225 加白点编号，A1 为 0。transform 将当前局面转到来源方向。原始任务按 tasks.csv 的行序从零开始，直接证书接在主任务后。
- origin 的 part 0 到 19、20 到 39、40 到 59 分别对应 v107、refine、extended 的 plan 分片。direct 的同三段编号分别对应 refine 下的 cut、long、wide 分片。每段内的文件编号取余 20。长杀法要同步更新父节点手数。默认招只压缩记录，所有真实落子均参与核对。
- 临时 scratch 文件是本机二进制结构，不宜在编译环境之间复制。archive.py 在中间表和 300 个原始分片齐全时重建 v107 压缩包并逐字节核对。

## 三、搜索和阶段对比

第一批 tasks.py 和 search 从 v106 的待证路径生成任务，merge、count、stats.py、paths 生成第一阶段。第二批 focus.py、focus 深入初选后仍困难的入口，cut 用原手数上限尝试直接结束子树，select、audit、compare.py、lines 对照统计。long 允许在 33 手内重选，final、verify、total.py、route、play、trace.py 生成第三阶段。最后 hard.py、hard 再查未解决的五条路线，wide 扩大选点，最终版按第一节运行。计时和并行调度会影响重新搜索，复核以本次归档为准。

如需从模板重新生成 C 文件，依次执行 build.py、refine.py、final.py、parallel.py、sweep.py。主要逻辑见 search.c、hard.c、wide.c、batch.h、policy.c、sweep.c 和 extended.c。
