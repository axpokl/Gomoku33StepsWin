# v109 复算方式

## 检查固定证书

在 Windows 项目根目录执行 verify108.bat。它校验并恢复 proof108.zip 中的 21 份文件，调用 judge109.exe 108。返回 0、root_ok=1、upper=33 才表示这一份证书通过。检查器只用 C 标准库和 Windows 线程，不运行 AI。用 gcc -O3 -static oldversion/v109/judge.c -o judge109.exe 可自行编译。

v107 可用 ./map/archive/records.ps1 -Restore proof107，再执行 ./judge109.exe 107。正常结果为 root_ok=0，退出码 3 表示存在未证项。退出码 2 表示校验失败。negative.py 在私有临时目录中改坏数据副本，检查程序是否拒绝。在 v108 的 21 份文件已经恢复的前提下运行。

## 从零重搜

建议使用干净副本，备份现有结果。用 ./map/archive/records.ps1 -Restore v109 取回两个版本的限手、证书、计时和第一遍结果。重搜会覆盖同名文件，第二次搜索的证明形状、用时和线程分配可能不同，勿把新旧分片混用。20 线程搜索使用本机逻辑处理器 0 到 19。cert109.exe 只读取应手表和限手文件，当前项目的 Rapfi 文件夹可以完全移开。

1. 临时复算用 MinGW GCC 加 -O3 -march=native -Wl,--large-address-aware 和 -lwinmm，分别编译 oldversion/v109 下的 vct.c、cert.c，生成 vct109.exe、cert109.exe。保留旧源码头文件的相对路径。
2. vct109.exe 108 对同一叶子最多尝试八个棋盘方向，每次限时 100 ms，输出 baseline108。cert109.exe 108 换搜索次序，遇到困难局面逐步加时，输出 final108、time108 和 proof108 分片。两次搜索分别执行，不使用对方的判定。107 同理。find.c 仅用于诊断第一遍未复现的情况。原始日志记录的搜索阶段计数不能代替端到端统计，特别是 cert 日志的 bin 字段未启用。计时以 stats.py 直接读取 time 文件为准。
3. 两版均完成后运行 python oldversion/v109/stats.py，需要 NumPy。执行 judge109.exe 再从保存的具体证书独立验证。检查原始归档时应先完成还原再调用验证程序。
4. 若需追溯限手文件，先在副本中用 records.ps1 的 -Restore legacy 恢复旧谱，将 tools/legacy.zip 中的旧程序解压到根目录，按 v108 的说明恢复 v108、执行 restore.py，再编译运行 caps.c。它把历史修改表和现行应手逐条对照，只提取限手。历史引擎状态不作为 v109 的胜负证据。

## 二进制格式

以 play_00.csv 数据行顺序为准。每行按 A1、B1 至 O15 共 225 点排列。cap 每格一个字节，0 为非空点，其他值是最迟获胜的总手数。time 每格是无符号 32 位小端微秒数。结果文件每格一字节，0 为非叶或未通过，其余低六位表示总手数，高两位 0、1、2 分别为成五、VCF、VCT。

每份 proof 分片连续存放若干行。行头由两个小端 32 位整数给出数据行号和记录字节数。仅遍历合法且没有子链接的白点，每个叶子先读一个结果字节。VCF 和 VCT 再按前序读取应手树，每层一个字节表示分支数，每条分支为白点、黑点和下一层。255 仅允许作为证明树根的默认白点。检查器要求每行恰好出现一次，并检查所有分支的剩余手数。


旧程序补充说明。若项目根目录没有 tools/legacy.zip，可从完整项目分卷 release/full/project_29.zip 中提取。新版验证无需旧工具。
