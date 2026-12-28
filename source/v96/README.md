# 上游换招与第四轮合并

在项目根目录运行。使用 MinGW GCC，编译选项 -O3 -march=native "-Wl,--large-address-aware" -lwinmm。32 位编译时需启用大地址空间。源码位于本目录，程序命名为源文件名加 96.exe。依赖项目 v92 的搜索和回放代码。并行搜索沿用本机 20 个逻辑处理器的配置。

1. search96.exe 读取原谱及 v95 增量，逐条搜索并保存证书。deep96.exe 接着搜索高成本分支。重搜会覆盖对应文件，限时结果可能变化，在项目副本进行。
2. count96.exe 包含 apply.c，独立回放以上两批证明，合并应手，核对旋转和同型，生成有效增量并对两版全谱去重。会刷新 v96 输出，预留约 15 GiB 临时空间。scratch 和 piece 临时文件正常结束后自动清除。
3. impact96.exe 复读增量，检查可达性、落子、手数、变换和新增策略的同型冲突，输出 impact.csv。conflict.csv 为空代表检查通过。overlap96.exe 核对早期统计漏计的棋盘，输出 legacy_overlap.csv。ranking.csv 是优化前按路径计算的优先队列，路径数不能充当去重叶子数。
