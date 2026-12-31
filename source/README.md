# 源码入口

- [game](game/) 是 C++17 对战程序和实局测试。
- [v132](v132/) 包含现用谱的合并、默认走法、压缩和复验程序。[v131](v131/) 包含基线和针对高层分支的搜索程序。
- [v120/run.ps1](v120/run.ps1) 供根目录三个启动脚本共用。压缩、解码用 [policy.cpp](v120/policy.cpp) 和 [layout.cpp](v120/layout.cpp)。定义 FOLDED 时读写 v121，默认使用 v117 基线。
- [v121](v121/) 中 fold.cpp 试算并折叠，compare.cpp 递归统计 VCF 转 VCT，unique.cpp 按完整盘面去重，verify.cpp 独立回放。
- [v117](v117/) 保留基础搜索与验证器，[v118](v118/) 提供独立 C 检查器和基线去重，[v119](v119/) 提供单局面查询。旧版源码按原版本留作研究，部分已不附带当年的中间棋谱。

手工重建请在单独的项目副本里做。恢复 v117 证明和 v118 索引，准备 map/v121/final，先运行 fold 再运行 compare、verify 和 unique，最后用定义 FOLDED 的 policy encode 和 layout pack 重压缩。计时会影响新折叠的取舍，复核已发布的结果直接用 verify121.bat。
