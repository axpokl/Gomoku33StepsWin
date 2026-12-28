# v87 复核程序

在项目根目录运行。依赖 MinGW GCC、Node.js、旧版公共头文件和项目里的 Rapfi。v86 输入路径、节点数和边数按版本固定，换谱要重新核定。

## 从保存的证据复核

```powershell
gcc -O3 -fno-strict-aliasing -std=gnu11 oldversion/v87/audit.c -lwinmm -o audit87.exe
gcc -O3 -fno-strict-aliasing -std=gnu11 oldversion/v87/local.c -lwinmm -o local87.exe
gcc -O3 -fno-strict-aliasing -std=gnu11 oldversion/v87/fill.c -lwinmm -o fill87.exe
.\audit87.exe check
.\local87.exe check
$env:STRONG87='1'
.\local87.exe check
Remove-Item Env:STRONG87
node oldversion/v87/direct.cjs
node --max-old-space-size=4500 oldversion/v87/verify.cjs
```

三条 check 分别回放原谱、本轮初筛和二次搜索的证书，任一失败都应停止。第二轮跳过第一轮已经验证的局面，只统计新增成功。两个 Node 脚本重新生成报表，最后一个会重新写出压缩谱并逐项读回核对。加 preview 可只在内存预览。这里核对的是 Rapfi 搜索记录的一致性，Rapfi 评分没有独立证明效力。

## 重新搜索

在项目副本使用空的 map/v87 目录，避免新旧日志混用。在根目录编译后执行以下步骤。搜索分批复用已成功的记录，具体用时和选招可能随线程调度变化。

```powershell
foreach ($b in 12000,85000) { .\audit87.exe vct $b 14 cap }
.\audit87.exe certify
.\audit87.exe check
.\audit87.exe rapfi 24000 16 cap
foreach ($b in 240000,1800000,10500000) { .\audit87.exe rapfi $b 16 cap 1 }
foreach ($b in 95000000,400000000) { .\audit87.exe deep $b 4 cap 1 }
node oldversion/v87/direct.cjs
node oldversion/v87/hints.cjs
.\fill87.exe prepare
.\local87.exe run
$env:STRONG87='1'
.\local87.exe run
Remove-Item Env:STRONG87
.\fill87.exe initial 3200 18
.\fill87.exe retry 17500 18
.\fill87.exe cap 98000 18
.\fill87.exe 33 350000 18
.\fill87.exe cap 830000 16
.\fill87.exe post33 3200000 14
.\fill87.exe cap 6300000 14
.\fill87.exe 33 16000000 12
.\fill87.exe focus 801283 110 6 780000
node oldversion/v87/verify.cjs
```

- hints.cjs 读取 v85 的棋盘和应手供选招。已有黑招优先，不能以历史评分替代本次验证。local.c 检查真实白子落下后，黑招是否直接成五，或黑招之后是否能回放 VCF/VCT 证书。默认杀法在每个实际棋盘上重新回放。
- Rapfi 的杀分只取最终深度、主变化首着与实际返回相符的一条。一般在黑棋落子后查询白方，要求 −M。前置选招的 +M 不能代替复查，直接成五的 +M1 还须盘面确认。33 和 post33 允许分析更长路线，写入时仍按原限过滤。focus 指定任务、标准方向黑点、额外变换和预算，本次用于核验 4151 的白 E5 黑 J8。
- verify.cjs 独立重新建立每个白招的标准棋盘，检查重复局面、占位、原有链接、手数、短程白棋反杀和黑招唯一性。压缩谱读回比对后按子节点回推。rollup.csv 中递归总手数只沿已有链接继续回推。新增应对以本轮采用的证据为止。
- 主谱的 default_by_total 按总手数列出允许走默认黑招的白点，exceptions_white_black_total 逐项列白招、黑招和总手数。links_white_child_transform 保存白招、v86 子编号和变换。未列白点不能套用默认黑招。
- evidence.csv 的 task 从 1 开始，点号从 a1=0 到 o15=224。direct 来源记录是节点编号，其他来源记录是对应同名 CSV 的数据行序号，从 1 开始且不计表头。direct.csv 的 # 后为原日志文件行号，计表头。变换编号的位值 1、2、4 依次表示交换横纵坐标、反转横坐标、反转纵坐标。对称冲突只允许用同一棋盘的等价变换保留原黑招。
