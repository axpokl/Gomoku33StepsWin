# v119 单一估值的无损编码

在项目根目录使用 64 位 MinGW，C++17。正常核验只需 verify117.bat。可以加 -Parent 0 显示 H8 全部白防，也可以加 -Cross 或 -Search 复用上一版的交叉检查和重新搜索。脚本使用临时目录编译、解包和解码并回放，结束时清理该次临时文件。

- [policy.cpp](policy.cpp) 先读 v118 独立任务位图，再通过 v117 验证器确认源策略的真实手数。所有实验采用相同评分与同分规则。白子加入后只有经过其落点的窗口会变化，程序只增量更新这些窗口。编码器用实际应手判断能否用估值标记，解码时估值函数只看盘面。
- 应手块第一字节是省略的最大组，第二字节是其他多点组数。每个多点组按黑点、点数、白点列表存放，点数标记 255 表示 29 字节位图。余下是单点组的白黑坐标对。符号 225 表示调用唯一估值函数，其余 0 至 224 是棋盘坐标。原 CSV 主默认点另存，编码省略组不改变原默认点。
- [layout.cpp](layout.cpp) 把各行字段分列，按字节记录相邻行 ID 和链接值的差，便于常规压缩。编码时立即反向恢复并与原字节逐一比对。
- [inspect.cpp](inspect.cpp) 在验证后输出一个父局面的全部分组与逐点胜利上限。输入是主表的 parent，不是文件行号。
- 本版沿用 v117 的全量限手和证明。v118 的去重任务代表按完整黑白棋盘和行棋方归类，选最紧上限。同型不影响白防覆盖率，不能跳过某条真实白防的合法性检查。

## 复现实验

只在工作副本执行，输出会覆盖同名报表，需要约 1.5 GB 磁盘空间。复验成品不需要这些中间文件。Python 只负责编排批处理、打包与比对。

```powershell
.\map\archive\records.ps1 -Restore v117
.\map\archive\records.ps1 -Restore v118
g++ -std=c++17 -O3 -march=native -static oldversion/v119/policy.cpp -o map/v119/policy.exe
g++ -std=c++17 -O3 -march=native -static oldversion/v119/layout.cpp -o map/v119/layout.exe
.\map\v119\policy.exe encode
python oldversion/v119/test.py
python oldversion/v119/columns.py
python oldversion/v119/select_policy.py
.\verify117.bat -Parent 0
```

test.py 校验每种顺序的解码结果。columns.py 使用相同的 ZIP 成员名和压缩级别比较分列输出。select_policy.py 在启用估值的方案中选择最小的一个并更新归档索引。整体最小的纯默认分组也在对照表里。输出文件的哈希见 [sizes.csv](../../map/v119/sizes.csv) 和 [layout.csv](../../map/v119/layout.csv)。
