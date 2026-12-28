# 棋谱目录

当前棋谱为 **[v117](v117/README.md)**。直接读取 [应手表](v117/play_00.csv)，配合 [限手和证明包](archive/v117/proof.zip) 即可验证。另见 [六种压缩办法](v117/compression.md) 和 [复算方法](../oldversion/v117/README.md)。

## 历史版本

早期完整棋谱 [v108](v108/README.md)，已无仅靠 Rapfi 的叶子。查看 [整谱应手表](v108/play_00.csv)、[目标组逐项对照](v108/focus.csv)、[批次统计](v108/stages.csv)、[全谱检查](v108/audit.log) 或 [归档与恢复](archive/README.md)。

[v109 复核结果](v109/README.md) · [超时明细](v109/slow108.csv) · [证明数据](archive/v109/proof108.zip)

## v108 历史棋谱怎么读

历史大表已迁入 archive/legacy。要复算历史版本，先用 records.ps1 的 -Restore legacy 还原，并把 tools/legacy.zip 解压至项目根目录。棋谱按版本保存，后续版本只记录变化。v108 的文件需要和以下数据配套使用。

|顺序|目录|作用|
|---|---|---|
|1|[v90 换招版](v90/variant/README.md)|底谱、第一轮、第二轮及父子引用|
|2|[v91](v91/README.md)、[v92](v92/README.md)|第三轮和第四轮底谱|
|3|[v95](v95/README.md)|累计换招、删改和待证索引，已包含 v93、v94 的有效变化|
|4|[v96](v96/README.md)、[v97](v97/README.md)、[v98](v98/README.md)、[v99](v99/README.md)|按版本顺序应用替换、删除、新局面和链接|
|5|[v100](v100/README.md)、[v101](v101/README.md)、[v102](v102/README.md)|联合换招与末手修正。v102 还复用了 v101 的部分证书|
|6|[v103](v103/README.md)|第五轮全防扩展、同型应手修正、链接和回推手数|
|7|[v105](v105/README.md) 或 [v104](v104/README.md)|两版分别基于 v103，选择一组修改表。v105 继续换招并追溯第 13 手来源。|
|8|[v106](v106/README.md)|接在 v105 后使用。第六轮全防与默认应手，再应用 optimized 的换招表和手数修正。|
|9|[v107](v107/README.md)|接在 v106 换招后版本上，使用 extended 的修改表。走棋可直接读取完整应手表。|
|10|[v108](v108/README.md)|接在 v107 的 extended 上。补齐待证防点，统一白后同型应手。|

从当前数据读取棋谱无需把历史包全部解压。[读取和复核程序](../oldversion/v108/README.md) 以版本、层号和局面编号共同定位。单独的 pending_unique.csv 只列缺口，不能用作完整棋谱。

## 原始资料与历史阶段

|目录|内容|
|---|---|
|[original](original/)|[最初 Rapfi 导出](original/rapfi_raw.zip)、[筛选出的胜负库](original/wl.zip) 与原库检查摘要|
|[archive](archive/README.md)|早期导出、旧对照谱、历次证明和日志归档。[逐文件查找](archive/entries.csv)|
|[v65-v68](v65-v68/)、[v74](v74/)|4,790 个局面的早期方案、2,747 个局面的严格剪枝基线和补白试验|
|[v85](v85/README.md)、[v86](v86/README.md)、[v87](v87/README.md)|修正黑招、递推手数和全盘补白|
|[v88](v88/README.md)、[v89](v89/README.md)、[v90](v90/README.md)|第一轮、限时验证、第二轮及换招记录|
|[v93](v93/README.md)、[v94](v94/README.md)|第四轮优化的历史对照和部分证明来源|

上传前可在项目根目录用 PowerShell 运行 ./map/check.ps1 -CheckArchives 检查文件大小和归档摘要。

旧程序补充说明。若项目根目录没有 tools/legacy.zip，可从完整项目分卷 release/full/project_29.zip 中提取。新版验证无需旧工具。
