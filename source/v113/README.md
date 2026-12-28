# v113 程序说明

在项目根目录运行。仅复核成品时只需恢复 v113。

```powershell
powershell -ExecutionPolicy Bypass -File map/archive/records.ps1 -Restore v113
.\judge113.exe 113
.\quick113.exe
```

judge.c 逐个核实白防、限手、证明和可达性，并检查每个叶子存档总手数减去当前黑棋手数最多为 12。quick.c 在独立验证后保留内存索引。等到 READY，输入父节点编号和白棋坐标（小写），可以查询叶子。带参数 map/v113/residual.csv 可针对重搜超时清单连续回放五遍。

## 重新生成

使用 MinGW-w64 GCC，在命令提示符中按文件名编译。例如
`gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v113/expand.c -Wl,--gc-sections,--large-address-aware -lwinmm -o expand113.exe`。

建议在副本中生成。恢复 v112 后先运行 short.c，再运行 expand.c。限时和系统调度可能使复算结果稍有不同。保留归档的版本可原样复核。

1. load.h 读取原版。probe.c 是初始试验，正式步骤无需运行。short.c 对旧证明上界超过 12 手的局面，依次尝试固定黑招短杀、其他可行黑招、缩短旧招的上界。写入临时 short.tmp。
2. expand.c 只有在同型应手和限手可统一时才换招。逐档抽取下一白一黑，覆盖所有白防，尝试缩短子树，合并同型。旧表仅作输入。build.log 中 stage=0 是写出成品时的最终汇总。changes.csv 记录处理中调整，swaps.csv 给出仍可达的原局面的最终差异。
3. check.py 对照旧版和新版限手及黑招。audit.c 检查所有同型和默认招。judge.c 无需搜索器参与。
4. final.h 读取成品。metrics.c 重新搜索所有叶子并记录树节点量、黑棋搜索调用量、长度和耗时。report.py 生成 Markdown 统计表。口径见 v112 说明。archive.py 依赖 v109 归档工具，仅在首次登记时运行。
5. short.tmp 和仅用于构建的二进制程序在归档后清理。证明及限手文件通过 map/archive/records.ps1 恢复。恢复后的 cap113.bin 超过 100 MB，请勿提交到 Git。
