# v110 复算说明

所有命令从项目根目录执行。以 map/v110/README.md 为结果说明。使用 MinGW-w64 GCC，20 线程。保留 v108 应手表和 v109 搜索核心。

## 复核成品

运行 `powershell -ExecutionPolicy Bypass -File map/archive/records.ps1 -Restore v110` 恢复两组证明与限手。运行 `.\judge110.exe 110` 独立复核 10 ms 版。judge.c 不引用搜索程序。audit.c 额外检查同型、频数和唯一应手。replay.c 在独立验证器中加入逐叶计时。编译示例为 `gcc -O3 -march=native -ffunction-sections -fdata-sections oldversion/v110/audit.c -Wl,--gc-sections,--large-address-aware -lwinmm -o audit110.exe`（命令提示符）。审计程序体积较大，仅供本地使用。25 ms 版将 judge.c 和 audit.c 的 map/v110/ 路径替换成 map/v110/ms25/ 再编译即可。

## 重新生成

1. 恢复 proof108 并从 map/archive/v109/timing108.zip 解压 time108.bin 到原位置。保留现有 retest.csv 可以复现本次选择。运行 retest.c 会重新计时并改变目标集合，建议在副本中重建。
2. 用相同编译参数编译 expand.c。plan.h 逐档合并目标。expand.c 从原证明抽取子树，处理同型冲突，再按最坏应手回推。build.log 的 failed 指固定黑招未能满足更紧限手、需要换招重建的记录。成品以 judge 和 audit 的复核结果为准。fold.c 是折回父局面的独立试验，未用于成品。
3. ms25.ps1 从相同基线生成 25 ms 版并复核。compare.py 无参数检查完整版，参数 25 检查小版。timer.c 针对新增父局面，changed.c 针对 changes.csv 中换招的旧普通叶子。local.h 沿用 v109 搜索方法，仅适配新版数据读取。
4. archive.py 是首次登记归档脚本，依赖 v109 归档工具，已登记的版本无需再执行。逐项 SHA256 位于 map/archive/entries.csv。
