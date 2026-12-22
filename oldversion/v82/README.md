# v82 白杀追溯工具

[回退报告](../../map/h8_v82_rollback.md)列出复查结果。工具只重放旧选择、读取本机隔离副本并写诊断 CSV，不会生成新棋谱。原库、v74、v81 的诊断文件以及本机 history/rejected_v82 内的原文件都要保留才能重现历史。仅复核 v74 不需要隔离副本，见 [v74](../v74/README.md)。

在项目根目录按顺序运行，每一步成功后再继续。

```powershell
node oldversion/v82/trace.cjs
node oldversion/v82/scan.cjs
node oldversion/v82/origins.cjs
gcc -O2 -std=gnu11 oldversion/v82/replay.c -o replay82.exe
.\replay82.exe
```

1. trace.cjs 读取 v81 的未达标叶子，匹配棋盘、白点、黑招并逐个解码 26 份文件，检查是否仍为 GAP。NOT_QUERIED 指保存的日志中没有对应记录。
2. scan.cjs 还原默认应手、检查短杀，输出白棋胜点。black_set 和 white_set 是各色占点集合，顺序不代表实际落子顺序。stage 与 id 一起定位记录。
3. origins.cjs 追查首层手数、次层查询记录及按原库编号和对称变换匹配的 v73 提示。parent_missing_after 是最终缺口数，可能和决定是否调用 Rapfi 时的缺口数不同。
4. replay.c 读取历史二进制记录，按 v75 的坐标变换重建旧提示表，再运行原库选点、候选排序和空位选择。逐条断言选点等于实际保存的黑招。只复现已经确定没有引擎记录且证明手数为零的 285 条记录。
