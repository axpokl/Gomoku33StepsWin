# v114、v115 复算说明

在项目根目录执行。只检查成品时仅需要恢复 v115。

```powershell
powershell -ExecutionPolicy Bypass -File map/archive/records.ps1 -Restore v115
.\judge115.exe 115
.\ready115.exe --all
.\ready115.exe
```

ready115 启动时验证整谱，等到 READY 后输入父编号、空格和小写白棋坐标。返回黑招及下一局面的编号和变换，或已验证的叶子手数。叶子查询可加第三个参数 tree 输出证明的十六进制字节。quick115.exe 支持同样的编号、坐标输入，每次重新回放证据。以上均使用棋谱表内的标准方向。

- v114/scan.c 按 v113 的程序重新统计全谱，保存超时或超过计算量阈值的坐标。采用原 32 位工具链做这一步。其余大内存搜索和扩展使用 64 位 MinGW，验证器可用任一工具链编译。
- 两版 expand.c 均从前一版的证明展开，对新增和发生变化的局面逐轮求解。运行前要恢复前一版。v115 还读取 v114 的 over.csv 和 exceptions.csv。check.py 核对同型换招后的覆盖及限手，需同时恢复前后两个版本。保留 v113 的 measure_core.h 头文件依赖。
- verify.c 为从头计算，solo.c 对 over.csv 中全部记录固定逻辑处理器 0 复测。judge.c 独立核查存档证据并回推，audit.c 核对同型黑招。archive.py 仅用于初次登记归档。final_bins.csv 按线程汇总，各 axis 分别为用时、剩余手数、总计算量、黑棋访问量、证明树后续节点、证明树内部节点，mode 依次为直接成五、VCF、VCT。
- 编译示例为 `gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v115/verify.c -Wl,--gc-sections -lwinmm -o verify115.exe`。复算会写入文件，建议使用副本。测时可能改变扩展目标。恢复后的原始大文件不宜直接提交到 Git，保留归档即可。
