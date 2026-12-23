# v89 限时验证程序

在项目根目录运行，使用 MinGW GCC、Node.js 和 v88 已有的威胁搜索及独立回放代码。

```powershell
gcc -O3 -march=native -fno-strict-aliasing -std=gnu11 oldversion/v89/verify.c -lwinmm -o verify89.exe
.\verify89.exe
if ($LASTEXITCODE) { throw 'verify' }
node oldversion/v89/stats.cjs
```

已算完后执行 `.\verify89.exe check` 可以从 v88 棋谱重建编号，再读回所有证书和计时记录，对合法性、手数和 VCF/VCT 证书进行核验，并重新生成汇总。check 不会覆盖原来的 wall.csv。report 参数重新读取已保存的结果，生成汇总和实际路径，适用于证书已经回放过的同一批文件。graph 参数只检查输入棋谱和枚举局面。切换版本须重新核对输入路径及结构数量。

本轮保留 v88 的连续活三、冲四候选规则以及独立棋形回放。新增支持多层棋谱的统一枚举、同型去重、严格限手检查、逐叶分片、耗时报告和自底向上验证。默认黑招在实际白子落下后的棋盘上逐条展开。
