# v88 复算

在项目根目录用 Windows PowerShell、MinGW GCC 与 Node.js 执行。棋谱数据放在 map/v88，程序从根目录运行，复用 v65 棋盘操作、v68 独立回放、v83 编码、v84 处理器分配和 v87 输入。timed.h 在原版威胁搜索中加入高精度截止时间，按剩余手数迭代加深，先查 VCF。计时包含求解、首次回放和计算最终树大小，批量二次回放单独执行。

## 编译及复核已有文件

```powershell
foreach ($name in 'leaf','local','ai','check','report','variant') {
    gcc -O3 -march=native -fno-strict-aliasing -std=gnu11 "oldversion/v88/$name.c" -lwinmm -o "${name}88.exe"
    if ($LASTEXITCODE) { throw $name }
}
.\check88.exe
if ($LASTEXITCODE) { throw 'check' }
.\report88.exe
if ($LASTEXITCODE) { throw 'report' }
node oldversion/v88/stats.cjs
```

check 读取 leaves.proof、extra.proof，分别回放实际叶子和扩展层本地成功证书。report 校验黑招、全部白招、局面映射、Rapfi 日志、手数和默认点，并重新读取生成的扩展谱。运行中可以用 report88.exe snapshot 只读取完整的 Rapfi 日志行。stats 再交叉检查计时、路径、去重任务和汇总。两种报告都要在最新一次搜索结束后重新运行。Rapfi 日志只能核对引擎输出，不能代替完整证明。

## 从头计算

在空的 map/v88 目录执行，并预建 variant 子目录，保留 v86、v87 输入。请勿混用不同轮次产生的任务编号与证书。若已跑过，直接运行上面的复核流程即可。

```powershell
.\leaf88.exe
.\local88.exe
.\ai88.exe 750 18 0
foreach ($limit in 4700,25500,132000,660000) {
    .\ai88.exe $limit 18 1
    if ($LASTEXITCODE) { throw 'Rapfi' }
}
```

ai 的参数依次为引擎节点预算、并发数和策略。0 先试已有候选，1 重选未锁定的黑招，2 复查上一候选。每次只搜索低于指定预算且缺乏合格结果的局面。计算量和调度差异会影响超时名单。单个预算未报杀不说明不存在杀法。重新运行后再执行 check、report、stats。

点号按 a1=0 到 o15=224。变换按低三位依次交换横纵坐标、反转横坐标、反转纵坐标，逆变换逆序执行。leaves 中 parent 为 v87 原编号，w 和 b 在父局面的方向。extra 的 key 是补入白招后标准棋盘的编号。method 为 1 时复用已有应手，2、3 是默认复核的 VCF、VCT，4、5 为单独求解的 VCF、VCT，0 转交 Rapfi。搜索记录只在最后合并入谱时生效。

## 本次换招版与最终核对

程序在相同版本的结果上运行，编号和路线都依赖本次搜索结果。保留现有证书与日志，在根目录执行以下命令即可复核，任何一步失败都应视为复核未通过。

```powershell
.\check88.exe
if ($LASTEXITCODE) { throw 'check' }
.\report88.exe
if ($LASTEXITCODE) { throw 'report' }
node oldversion/v88/stats.cjs
node oldversion/v88/conflicts.cjs
.\variant88.exe
if ($LASTEXITCODE) { throw 'variant' }
node oldversion/v88/join.cjs
node oldversion/v88/validate.cjs
```

- 本轮还使用了 320 万节点预算复查原黑招。free.c 对不锁招的剩余任务按 1,450 万节点预算重选，focus.c 对 1274485、1289682 固定 G8 复查，并试算 2443703 的原招。focus.csv 保存各个方向的原始结果，符合的落子后证据计入 rapfi.csv。parent.c 用于对照原 v87 的 Rapfi 证据。
- trial.c 单独测试冲突点换招，预算先 85,000 再 1,200,000。conflicts.cjs 用实际棋盘和到达路径交叉核对。alternatives.csv 只是试算，不能整体合并，其中有会碰到 v86 既有应手的候选。
- k6.c 在编号 4172 的白 K6 后复查黑方选择。branch.c 对 I5 和 J7 各验证 216 个防点，保存额外证书和 Rapfi 结果。variant.c 只允许变更 v87 新增部分，复核这批证书，并将 I5 路线接到原入口。join.cjs 按 replace.csv 生成配套底谱。validate.cjs 检查实际挂接、唯一默认招、全防与根节点回推。
- 工作目录为 map/v88，换招版在其中的 variant 子目录。replace.csv 的 trial_line 从文件第一行起计数，task 标为 k6 的一条查 k6.csv，其他查 trial.csv。分支文件中任务编号大于 3,123,520 的记录由 branch.c 追加。leaf 号是本轮内的编号，使用不同棋谱时要检查挂接表。
- 旧日志中可能有未采用的候选，包括试探时白方能反杀的招法。候选未通过、超限或与主变化不一致均不计入证明。VCT 证书与 Rapfi 日志不能互相替代。
