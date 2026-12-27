# v93 换招与复核

在项目根目录用 MinGW GCC 编译四个 C 文件，选项为 -O3 -march=native -lwinmm，程序依次命名为 opt93.exe、wide93.exe、check93.exe、merge93.exe。沿用 v92 搜索和 v68 回放。当前搜索按本机 20 个逻辑处理器配置。使用的 CSV 导出工具为 Python 3。

- 复核已有结果时先运行 opt93.exe prepare，仅从正式谱生成 tasks.bin。直接运行 opt93.exe 会重新搜索并覆盖 trial 文件，wide93.exe 会重新搜索并覆盖 wide 文件。限时搜索的结果可能波动，重搜请在项目副本执行。
- check93.exe 读取缓存，回放两批全部成功证书，检查入口和限手，输出 replace、links、parents。python oldversion/v93/export.py 输出完整替换行和限手变化，需先有合并后的 pending_unique.csv。
- 合并前先运行 retain92.exe 生成旧谱桶，再运行 merge93.exe，用新的直接证明替换已撤下的第四轮分支。后者读取并删除临时桶，输出 v93 的 unique 和 pending_unique。最后运行导出工具。结束后可删除 map/v93/tasks.bin。全谱归并需预留约 15 GiB 工作空间。
- 以上流程使用正式谱及根证书，不需解压旧批次日志。如需重放历史扩展的原始证书，先按 map/archive/README.md 恢复对应版本。不要对 v93 的换招结果直接套用未读取增量的旧版遍历器。
