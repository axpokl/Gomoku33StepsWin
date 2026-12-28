# v117 复算、压缩估计和归档

在项目根目录运行。只回放存档，双击 verify117.bat 或执行下列 PowerShell 命令。

```powershell
.\map\archive\records.ps1 -Restore v117
.\verify117.exe
```

验证器只要求 map/v117/play_00.csv、cap117.bin 和 final/proof00.dat 至 proof19.dat。成功条件为退出 0 并输出 root_ok=1。恢复后本地生成的大文件已列入 .gitignore，归档本身需保留。

## 构建

64 位 MinGW，Windows。expand.c 使用 v115/final.h 和 v113/measure_core.h。verify.cpp 与 solve.cpp 独立编写。retest.cpp 和 estimate.cpp 引用 solve.cpp。

```powershell
gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v117/expand.c '-Wl,--gc-sections' -lwinmm -o expand117.exe
foreach ($n in 'solve','verify','retest','estimate') {
  g++ -std=c++17 -O3 -march=native -static -Wall "oldversion/v117/$n.cpp" -o "${n}117.exe"
  if ($LASTEXITCODE) { throw $n }
}
```

## 从 v116 开始扩展

以下步骤会重写输出，请在副本中进行。恢复旧版证明时，默认只还原欠缺文件，遇到已存在而哈希不同的文件会拒绝覆盖。

```powershell
.\map\archive\records.ps1 -Restore v115
.\map\archive\records.ps1 -Restore v116
.\expand117.exe
python oldversion/v117/compare.py
.\solve117.exe
.\retest117.exe
.\verify117.exe
.\estimate117.exe
```

- expand 读取 v116/before.csv 和 v116/final/limits.csv，取并集后按旧证明增加一白一黑。对省略防点补成五或双杀。按完整棋盘核对同型、消除应手冲突、移除不可达行。compare 复核目标链接、全部原行限手和新增编号。
- solve 沿用 v116 的引擎和计算量口径，统一默认顺序。搜索控制、计时和证明格式见 [v116](../v116/README.md)。本次新增父行编号从 2400000 开始。retest 读取刚生成的 limit??.tmp。最终目录仅保留合并后的 limits.csv 和测时日志。
- verify 复核策略及战术。估计程序 estimate 单独输出候选和可达性模型，不写主谱。候选数受实时负载影响。
- archive.py、history.py、pack_exe.py 是一次性归档工具。正式归档已存在，请勿重复执行。恢复 v110 至 v114 的主谱和旧证明可用 records.ps1 -Restore v114 等相应版本。旧版根目录程序保存在 tools/legacy109-116.zip，按需解压到根目录，适用于 v115 和 v116 旧版说明。
- release/full 为早期本地发布快照，未纳入 Git。根目录执行 python oldversion/v117/release_parts.py check 可以核对旧分卷，参数 restore 可逐字节恢复，需约 1.88 GB 空间。请保留 .refs、.part、manifest.csv 及其引用的 map/archive 和 map/original 原包。
