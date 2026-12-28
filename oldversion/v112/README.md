# v111、v112 复算

从项目根目录操作。工具使用 MinGW-w64 GCC。所有棋谱均为 15×15 自由规则，黑白每次实际落子各计一手。先恢复需要的版本，完整 v112 只需一组 21 个原始文件。

```powershell
powershell -ExecutionPolicy Bypass -File map/archive/records.ps1 -Restore v112
.\judge112.exe 112
.\quick112.exe
```

quick112.exe 在启动时完整检查证明并建立内存索引，等到 READY 再输入父节点编号、空格和小写白棋坐标。返回黑棋落点、证明种类、剩余手数、总手数、显式节点数和微秒数。遇到子树时返回链接编号，转向请查 play_00.csv。传入 map/v112/residual.csv 会逐条重复回放 5 次，记录这批查询的最大值。上述方式只针对已登记棋谱，不能求解任意新局面。启动核验时间另算。

## 源码与复现

- 各程序按文件名编译。示例命令在命令提示符中执行。
  `gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v112/metrics.c -Wl,--gc-sections,--large-address-aware -lwinmm -o metrics112.exe`
- v111/scan.c 重新搜索 v110 全谱，repeat.c 把上轮慢叶子跑五遍。v111/expand.c 读取 v110 表、限手、证明、slow.csv 和 v111/scan.csv。v112/expand.c 读取 v111 成品与 residual.csv。两者都按轮从旧证明提取一白一黑，合并同型应手，并对新增及变更叶子重新搜索。定时筛选随机器负载改变，复算请使用副本以免覆盖现有结果。
- judge.c 独立回放、检查限手并回推根节点。audit.c 对全部白后棋盘进行同型和黑招核对。check.py 检查目标链接及旧限手。旧版和新版的 cap 文件均需先恢复。v111 和 v112 的 archive.py 是首次归档脚本，已登记文件无须重复归档。
- metrics.c 重新搜索所有叶子。v111/timed.h 只在 v92 搜索器上增加两个阶段的计数器。访问 black() 且通过预算检查后加一，含重复访问和缓存命中。遇到直接双杀时无需继续调用 black()，故搜索量可为 0。统计的树包含当前根和所有显式黑白招，默认分支计一次，隐式双杀与直接胜着不展开。时间包含求解与内部回放，不含外层统计、加载及输出。
- report.py 从 metrics.csv 生成 Markdown 表。mode 0 表示直接成五，1 为 VCF，2 为 VCT 模式。length 是黑棋已落子之后的剩余手数。累计时间和节点量按叶子记录加总。计时使用 QueryPerformanceCounter，以整数微秒记录，超过 10000 微秒划为超时。批量复核采用 20 个固定逻辑处理器。
