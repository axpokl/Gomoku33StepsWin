# v106 复算说明

工作目录为项目根目录。复算会重写同名 CSV，请在副本中操作，预留约 16 GB 临时空间。环境为 Windows、MinGW GCC 和 20 个逻辑处理器。使用了本机大核优先的亲和性配置。每步都要检查退出码。计时和线程顺序会影响重新搜索的结果。

## 一、复核已有结果

1. 运行 ./map/check.ps1 -CheckArchives，依次用 ./map/archive/records.ps1 -Restore v104、-Restore v105 和 -Restore v106 恢复三版搜索记录。按 [v104 说明](../v104/README.md) 运行 base104、jobs104、cert104 生成临时数据。v106 直接使用 v105 成谱表和前两版证据池。
2. 本版各程序单独编译。build.py 根据 v103 和 v105 源文件生成部分程序，已有生成后的源码，可直接编译。

    foreach ($n in 'prepare','verify','mode','count','paths','best','routes') {
        gcc -O3 -march=native "oldversion/v106/$n.c" '-Wl,--large-address-aware' -lwinmm -o "${n}106.exe"
        if ($LASTEXITCODE) { throw $n }
    }

3. 按以下顺序运行。mode 的 replay 参数只读取原证书。verify 检查限手、白棋反杀、具体落点和本地证书，另查引擎报杀方向、终局手数与首招。Rapfi 记录属于辅助证据。

    ./prepare106.exe
    ./verify106.exe local 20 more 20 ai12 40 ai22 32
    ./mode106.exe replay
    ./count106.exe
    python oldversion/v106/stats.py
    ./paths106.exe
    python oldversion/v106/play.py
    ./best106.exe
    python oldversion/v106/compare.py
    ./routes106.exe
    python oldversion/v106/compact.py

4. count 和 paths 对应第六轮直接展开。best 和 routes 在同一底谱上重新回放换招证书并检查合并。两套统计分开保存在 map/v106 和其下的 optimized 中。检查 unresolved.csv 只有表头，checked6=1，H8=33，两个 play.log 对应的脚本均报告 full round trip。
5. 在 v105 上读入 round6.csv。links.csv 关联父局面编号、白招、子局面编号和方向，bounds.csv 记录回推变化。再用 optimized/changes.csv 替换指定入口黑招和整个子局面，采用入口方向，原来这条链接的变换随之失效。对同一编号应用 optimized/bounds.csv。最终的 optimized/play.csv 存储每个本轮父局面的黑白棋子集合、限手、默认应手和按黑招分组的例外，不能代替证明记录。还原例外后，未列出的合法白招统一使用默认黑招。每个父局面均实际枚举空点。

## 二、重新探索

- early.py 由 v105/paths.csv 提取开局任务并生成 opening.c。opening 和 deep 对第 3、5、7 手的候选布局进行筛选，结果只用于比较。未通过全防回放的方案不写入谱中。
- 重新求解时，prepare 后按顺序运行 local、more、ai106 2 1 40 3、ai106 2 2 32 5 ai12 40。核对没有未解决防点后执行 verify。重新查找可替换的默认应手时使用不带参数的 mode106。控制台参数针对本批次，使用已有归档时无需重跑这些搜索。
- 初次生成第六轮后，sample.py 为第 13 手仍有缺口的父局面生成 tasks.csv，hunt106 0 48 尝试重选第 13 手黑招。reduce.h 限制为单一入口、无同型冲突、无需要丢弃的子链接且所有真实白防本地通过的方案。archive.py 打包原始分片并校验成员，不包含临时快照。
