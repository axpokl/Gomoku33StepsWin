# v98 程序

在项目根目录依次运行 search98、deep98、count98、impact98。编译方式沿用 v97，使用本目录源码。重跑将覆盖增量和证书，请在副本操作。每次保留 v97 和历史依赖。

search 读取 v97 的有效图，筛选有待证路径的分支。deep 独立复算路径数至少为 3 的任务，含已成功项。count 按任务合并结果、回放证书并对全谱去重。impact 从磁盘重读、校验并生成影响表。最后按 exclusive_before 降序整理影响表，比较两版 pending_unique.csv 得到 limits_changed.csv。采用 20 个逻辑处理器，单次本地算杀上限 100 ms。
