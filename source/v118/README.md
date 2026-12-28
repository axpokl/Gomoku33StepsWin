# v118 使用说明

在项目根目录运行。Windows 需要支持 C++17 的 64 位 MinGW。脚本优先使用本机 G 盘的 mingw64，也可以从 PATH 查找 g++。默认使用项目下独立临时目录，预留约 1 GB 空间及足够内存。验证结束后清理本次的临时解压数据和程序。首次运行无需已有 exe。

|命令|用途|
|---|---|
|`.\verify117.bat`|验证压缩包，解码应手表，检查历史哈希及现有主谱，编译运行 v117 全谱验证器|
|`.\verify117.bat -Cross`|以上操作后，再调用独立 C 版验证器|
|`.\verify117.bat -Search`|以上默认操作后，从棋盘重新搜索，复测超限清单并回放新证明。搜索性能另看 over10、over5000、peak_us 和 maxwork。|

[主验证器](../v117/verify.cpp)与[搜索器](../v117/solve.cpp)各自独立。cross.c 基于 v115/judge.c，仅适配 v117 编号与输入文件名。两者都不依赖 Rapfi。只运行回放时使用 map/archive/v117/proof.zip 和 map/archive/v118/policy.zip。原 CSV 可选，若存在则必须与解码所得一致。去重任务包不参与验收。

## 开发者复算

项目使用 C++ 编解码、C 交叉检查，Python 仅用于 ZIP 和体积统计。以下命令仅适合工作副本，将恢复大文件并覆盖同名统计输出，若重新打包须同步归档清单。常规验证请直接使用上面的批处理。

```powershell
.\map\archive\records.ps1 -Restore v117
g++ -std=c++17 -O3 -march=native -static oldversion/v118/unique.cpp -o map/v118/unique.exe
g++ -std=c++17 -O3 -march=native -static oldversion/v118/codec.cpp -o map/v118/codec.exe
.\map\v118\unique.exe
.\map\v118\codec.exe encode
foreach ($i in 1..3) {
  .\map\v118\codec.exe decode "map/v118/stage$i.bin" map/v118/roundtrip.tmp
  if ($LASTEXITCODE -or (Get-FileHash map/v118/roundtrip.tmp).Hash -ne (Get-FileHash map/v117/play_00.csv).Hash) { throw 'decode mismatch' }
}
```

- unique.cpp 输出 unique.bits，按原始行号、白点编号递增处理无链接叶子。每组保留最严上限的实际入口。将索引用于新的搜索任务时，仍需恢复入口方向、复查预算和逐防回放。
- codec.cpp 的头部有标志、阶段和父行数。每行保存原 ID、手数、上限、主默认点、链接数量、白点与引用、应手块长度及应手块。链接低 3 位是对应的八方向编号。其余位是子行位置。坐标从 A1 按行编号到 O15。
- 应手块首字节的低四位记录额外分组数，高四位存估值规则编号加一，零表示禁用。每组记录黑点和适用的白点列表或位图。其余例外按白点递增，启用估值时每点一位，命中才省去黑点。解码必须使用同一版本模型和同分顺序。
- pack.py 打包 stage3.bin 和 unique.bits。完整复验时先核对包的哈希，再解码到新文件并比对原表哈希。不得把较短的 hash 或模型分数当作等价证明。
