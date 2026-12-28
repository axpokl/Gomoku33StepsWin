# v117 复算、压缩估计和归档

当前请使用 [v118 编译与复验入口](../v118/README.md)，可直接运行项目根目录下的 verify117.bat。清理后不保留预编译 exe。下列旧命令只供自行编译后使用。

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


## 原扩展过程

原扩展依赖的旧版大谱已按要求清理。若需历史复现，参阅提交 5805677。当前完整验证不依赖这些过渡文件。

