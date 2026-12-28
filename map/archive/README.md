# 棋谱和历史记录

所有路径都相对于项目根目录。截至 v117，共 164 个 ZIP 包，含 10,809 份文件。用 records.ps1 -Restore v117 还原当前证明和限手。v110 至 v114 的主谱也归入对应版本的 policy.zip。每个包可独立打开，无需拼接。当前计算直接使用 map 下的有效棋谱，通常无需解压。

|目录|用途|
|---|---|
|[原始库](../original/)|rapfi_raw.zip 包含最初的 Rapfi 导出。wl.zip 包含胜负筛选后的 wl.csv，和旧 v47 对应文件逐字节相同。|
|[history](history/)|历史导出、早期剪枝与汇总，共 73 份。旧 history.zip 中的两份原始数据已放入 original。|
|[comparison](comparison/)|早期 H8 投影、VCT 对照表、v88 固定选招对照谱和部分旧版待证清单。|
|v74、v85、v87、v88、v89|早期选招、验证和搜索证书。|
|v90|重建旧版本所需的缓存和叶子状态分片。|
|v91、v92|第三、四轮的原始搜索记录、证明和 Rapfi 日志。|
|[v103](v103/)|第五轮原始搜索记录、证书和 Rapfi 日志。用 -Restore v103 恢复。|
|[v104](v104/)|第五轮换招、证书、补算中间表及引擎记录，共 508 份。用 -Restore v104 恢复。|
|[v105](v105/)|补充换招与全防证书，共 80 份。复算同时恢复 v104 和 v105。|
|[v106](v106/)|第六轮全防、默认应手和第 13 手换招的 528 份记录。复算需要 v104、v105 和 v106。|
|[v107](v107/)|第六轮优化的 333 份证据与中间表。复算需依次恢复 v104 至 v107。|
|[v108](v108/)|721 份分片和新增父节点记录。详见 [复算说明](../../oldversion/v108/README.md)。|
|[legacy](legacy/)|历史版本大表与分片，使用 -Restore legacy 还原。|
|[v109](v109/)|全谱 VCT 证明及时间。单独复核选 -Restore proof108 或 -Restore proof107。|

[压缩包清单](archives.csv) 和 [内部文件清单](entries.csv) 记录大小及 SHA-256。校验时读取了每一个成员。旧版程序的源码在 oldversion，旧版工具单独保存在 tools/legacy.zip。

## 在项目根目录恢复

使用 PowerShell，按需要选择一组。脚本将数据放回 map 对应路径，同名文件内容不同时会停止。

    ./map/archive/records.ps1 -Restore original
    ./map/archive/records.ps1 -Restore v92
    ./map/archive/records.ps1 -Restore comparison

可选 proof108、proof107、legacy、original、wl、raw、history、comparison、表内版本号或 all。全部解压需另留约 13.3 GB。旧版本与 v108 的部分成员解压后超过 100 MB，已为解压路径添加 Git 忽略规则。上传时保留 ZIP 包。其余还原文件也仅供本地历史复算，提交前留意工作区变动。

## 上传前校验

    ./map/check.ps1 -CheckArchives

这个命令检查工作目录内的单文件大小（排除 .git）并核对全部 ZIP 包摘要。若已解压超限原件，可先核对清单后移除本地解压副本。历史提交仍保留原来的 Git LFS 记录。

旧程序补充说明。若项目根目录没有 tools/legacy.zip，可从完整项目分卷 release/full/project_29.zip 中提取。新版验证无需旧工具。
