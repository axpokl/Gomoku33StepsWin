# v130 缩短实战谱手数

[对战谱和结果](../../map/v130/README.md) · [游戏](../game/) · [v129 基线](../v129/)

## 复验发布文件

在项目根目录用 64 位 MinGW g++ 和 Windows PowerShell 执行 `powershell -ExecutionPolicy Bypass -File source/v130/verify.ps1 -Game`。默认只校验同型和短杀，加 `-AgainstWl` 比较原库，加 `-Game` 同时测试 2,240 局。报告写入 map/v130/check/map/v130。复验无需安装 Rapfi。

1. [current.hpp](current.hpp) 从 H8 重新逐点构造棋盘。核对每个合法白防、唯一黑招、同一子页的多条路径、方向和手数。父页的总手数必须等于最慢应对的总手数。
2. [equivalence.cpp](equivalence.cpp) 用索引定位可能相同的棋盘，逐格比较双方棋子，核对八种变换。检查重复父页、白后应手冲突、父叶重叠和同型异限。
3. [replay.cpp](replay.cpp) 读游戏主谱和搜索顺序，对每个真实入口只用一个顺序。黑已成五就直接验终局，否则调用短杀程序一次，独立回放攻击和防守，反推最迟黑胜手数。失败、重试、超过 12 手、5,000 节点或 10 毫秒都不通过。时间统计仅计单次求解，包含操作系统调度等待。全谱验证另计回放和汇总。两个脚本默认使用最多 8 个性能核线程，可用环境变量 GOMOKU_REPLAY_WORKERS 控制并发。单独运行回放程序且没有指定并发时，会先测可用并行度。
4. [original.cpp](original.cpp) 比较 wl 中能按棋盘匹配且有限手的局面。[progress.cpp](progress.cpp) 另外比较两版共同局面。退出显式谱、进入显式谱和真实缩短分开统计。

## 生成候选

- [survey.cpp](survey.cpp) 在白棋已下、黑棋待走的局面筛选 Rapfi 返回的限手黑杀。[farm.hpp](farm.hpp) 校验胜负方向、主变化首招、奇偶和总手数。
- [plan.hpp](plan.hpp)、[pilot.cpp](pilot.cpp) 和 [deep.cpp](deep.cpp) 在实盘补齐防守。先尝试沿用既有分支，再试短杀和新黑招，不能闭合的分支保留旧谱。
- [upper.cpp](upper.cpp) 和 [retry.cpp](retry.cpp) 处理阻碍父页缩短的多个白防，后者适当加大预算。
- [fixed.cpp](fixed.cpp) 把指定黑子放回去，轮白走时复查是否仍为限内黑胜。已经成五的直接查终局。完全相同的黑后棋盘共用最严格限手。[snapshot.cpp](snapshot.cpp) 只送入每个点都有结果的完整分支。
- [join.cpp](join.cpp) 以 v129 为基线，合并对称和同型，优先取较短的走法，同限保留已有黑招。自底向上更新最慢手数，移除不再可达的页面。[audit.cpp](audit.cpp) 独立复核实际入谱的新应手与已完成的固定黑招检查，限手收紧后旧记录不够的再次送检。
- [pack.cpp](pack.cpp) 压缩并逐字段回读。[scan.cpp](scan.cpp) 抽取默认杀法、逐点检查实际白棋，并在离线阶段寻找合规的搜索顺序。[index.cpp](index.cpp) 打包搜索顺序和显示筛选。离线试招不计作最终全谱复验。

## 复用候选

[candidates.zip](../../map/v130/candidates.zip) 保存这批提案及对应的固定黑招检查记录，按原次序配套使用。原始二进制记录使用本项目的 64 位 MinGW 数据布局。生成新候选时应配同批新记录，避免把旧编号套在新棋盘上。

在项目副本复算合谱时，先解压候选包到 map/v130，运行 [prepare.ps1](prepare.ps1) 取回原库和上一版搜索顺序。将 snapshot.cpp 和 fixed.cpp 分别编译为 map/v130/snapshot.exe 和 map/v130/fixed.exe，编译参数见 [package.ps1](package.ps1)。在项目根目录运行下列程序，路径前加 `map/v130/`。依次运行 `snapshot.exe 0` 分出小树、`snapshot.exe 280000` 提取主批次，再对 lite、upper、retry 各执行一次 `fixed.exe 批名 cache`。然后运行 package.ps1。合谱会写入同名产物，日常核验只用 verify.ps1 即可。

继续搜索时可以不带参数运行 fixed.exe，从主批次检查记录末尾继续。新谱仍须重新合并、反查、生成索引并全量复验。当前压缩谱的完整性不依赖尚未采用的候选。
