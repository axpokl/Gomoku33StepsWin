# 棋谱目录

最新棋谱为 [v107 第六轮优化](v107/README.md)，还剩 16,792 个去重叶子需要独立证明。查看 [整谱应手表](v107/extended/play_00.csv)、[待证清单](v107/extended/pending_unique.csv)、[父局面排序](v107/extended/ranked.csv)、[H8 路径](v107/extended/paths.csv) 或 [归档与恢复](archive/README.md)。

## 当前棋谱怎么读

棋谱按版本保存，后续版本只记录变化。v107 的文件需要和以下数据配套使用。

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

从当前数据读取棋谱无需把历史包全部解压。[读取和复核程序](../oldversion/v107/README.md) 以版本、层号和局面编号共同定位。单独的 pending_unique.csv 只列缺口，不能用作完整棋谱。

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
