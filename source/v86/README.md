# v86 重剪与手数审查

从项目根目录运行。棋谱、证据与统计表在 [map/v86](../../map/v86/README.md)，源码在本目录。先不要将 v85 的补白链接叠加到 v86。

## 只读检查

- `node oldversion/v86/check.cjs` 读取原始库和原库重剪结果，核对原始手数、最短选择及排除原因。
- `node oldversion/v86/update.cjs preview` 核对 v85 与 v86 的盘面和原招，重算总手数，打印统计。去掉 preview 会重建 CSV、TREE、父子表和统计结果。
- `node oldversion/v86/test.cjs` 独立读取输出的 CSV 与二进制 TREE，校验全部棋子、链接、变换、固定应手、手数及根可达性。此检查不调用 AI，不证明缺失的白防。
- `target86.exe --id 1132 --target 21 --nodes 250000 --rounds 3` 使用 v86 代表路径单点试算。也支持 --moves。传 --before-black 时只用于选招，不能当作落黑后黑杀证据。根目录 check74、check85 仅用于对应旧版本证书。

## 重新生成

用 MinGW GCC 和 `-O3 -std=gnu11 -fno-strict-aliasing` 编译 prune.c、search.c、target.c，输出项目根目录的 prune86.exe、check86.exe、target86.exe。需要已有 map/v86/source 目录。重建时请保留原日志。

1. run.ps1 从 map/original/rapfi_raw.zip 读取原始库，继承 v85 排除规则，另排除 29784、28881。为接回 30621、31391，两个白点的中间限额采用替换黑招的原库记录。用 run.ps1 -Check 复查。原库旧白点标注另见 corrections.csv。
2. paths.cjs 建立代表路径和原库编号映射。update.cjs plan 生成需加深的固定局面清单。search.c 的 check86 只针对已列黑局面，参数依次为 rapfi 或 deep、节点预算、线程数和 cap。常规任务读 jobs.csv。设置 RECHECK86 时读 again.csv，再同时设置 RELAX86 时读 closer.csv。后两张清单为运行时快照。只在需要重新规划时运行 update.cjs again 或 closer。
3. update.cjs 优先核对棋盘和黑招，再读既有单点、同一落黑盘面的补白记录及本次日志。使用最终负杀分、主变化首着和引擎落子一致的记录。更新仅改主谱中的分值和总手数，不从其他黑招借用成绩。若已有子节点更慢，父限至少要覆盖最慢的子节点。不能用这个规则把两条未达到旧标注的替换路线算作达标。
4. 最后执行 test.cjs。旧数据依赖 map/original、map/v74、map/v85，复查时保留这些目录。v86 没有执行新版全盘补白。
