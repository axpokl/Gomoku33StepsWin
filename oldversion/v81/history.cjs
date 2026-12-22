'use strict';
const fs=require("fs"),ok=require("node:assert/strict");
const rows=f=>fs.readFileSync('map/'+f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(s=>s.replaceAll('"','').split(','));
const v='wl_v74_h8_33_mono_fast_few_sym_same_v75',orig=rows(v),fill=rows(v+'_fill'),[s,e]=rows(v+'_summary'),children=orig.map(()=>[]);
for(const r of fill)children[+r[1]].push(r);
function strict(after){
 const memo=[];
 function pass(i){
  return memo[i]??=children[i].every(r=>r[7]==='BOOK'?
  (+r[17]>0&&+r[17]<=+orig[+r[6]][5])||pass(+r[6]):+r[after?9:8]!==99);
 }
 return orig.map((r,i)=>pass(i));
}
const pre=strict(false),post=strict(true);post.forEach((p,i)=>ok.equal(p,!!+orig[i][16]));
const data=[],counts=a=>a.filter(Boolean).length;
function add(label,file,P,C,A,R,G){
 const L=A-R;
 data.push([label,file,P+L,P,C,P-C,L,L-G,G,A,R]);
}
add('v75 补白',v+'_fill.csv',+s[1],counts(pre),+s[3],+s[6],+s[8]);
add('v75 补白及扩展一轮',v+'_fill_e1.tree',+s[1]+ +e[1],counts(post)+ +e[11],+s[3]+ +e[3],+s[6]+ +e[1],+e[9]);
function snapshot(label,f){
 const a=Object.fromEntries(fs.readFileSync('map/'+f+'_summary.txt','utf8').trim().split(/\r?\n/).map(x=>x.split('=')));
 ok.equal(+a.white_wins,0);ok.equal(+a.legal_edges,+a.child_edges+ +a.verified_vct_vcf+ +a.immediate_fives+ +a.missing_certificates);
 add(label,f+'.proof',+a.reachable_groups,+a.closed_groups,+a.legal_edges,+a.child_edges,+a.missing_certificates);
}
snapshot('v77 重建','h8_v77');snapshot('v77 复算','h8_v77_refined');snapshot('v77 扩展','h8_v77_extended');
for(let i=1;i<=7;i++)snapshot('v78 R'+i,'h8_v78_r'+i);
for(let j=79;j<=80;j++){
 let names=j===79?['直接算杀','重选黑招','补证','同型合并']:['重选黑招','换序复用','大分支','小分支','合并','下层选招','再合并','同父复用','跨局面复用','压缩版','补最后一防','补证版'];
 const rr=rows('h8_v'+j+'_relaxed33_few_progress').slice(1);
 ok.equal(rr.length,names.length);
 rr.forEach((r,i)=>{snapshot('v'+j+' '+names[i],r[0].replace('.proof',''));ok.deepEqual(data.at(-1).slice(2,9),r.slice(1).map(Number))});
}
const base77=rows('h8_v77_nodes'),n=base77.filter(a=>+a[0]<orig.length).length;
const fmt=n=>n.toLocaleString('en-US');
const md=['# 从 v75 到 v81，父节点为何增多','',
'每一手黑棋之后，如果棋谱还要逐点列出白棋防御，这个局面就算一个父节点。如果直接成五或已有可回放的算杀证明，就能在这里收尾。一个未证叶子向下展开一对白黑，原来那条记录会指向一个父节点，新父节点又要检查全盘空位。几个白招可以共用同一父节点。','',
'以 v75 的 H8 开局为例。白走 A1，黑应 I9，这条应手在第一次补白时尚未解决。继续展开后，H8 A1 I9 成了父节点，又要检查 222 个白点。这个例子记录的是旧谱的候选。','',
'1. v74 剪枝后留下 2,747 个黑棋节点。v75 让这 2,747 个局面都接受全盘补白，枚举 594,478 条白防。扩展前有 8,277 个白点待补。原版按 BOOK 引用算完成时有 1,679 个父节点覆盖，按引用继续回推只剩 '+fmt(counts(pre))+' 个。','2. v75 把 8,277 个待补局面都展开一轮。两层合计 11,024 条父记录，其中新增层有 2,128 条完成。原层回标后还差 6,149 条白防，这些防点已有下层引用，不能再和下层 151,840 个未证叶相加。','3. v76 提供 Rapfi 限手选招，没有生成新一代棋谱。v77 从 H8 重建可达策略，用直接算杀替代部分后续，并合并对称、同型引用。按原编号追溯，保留原层 '+fmt(n)+' 个、扩展层 '+fmt(base77.length-n)+' 个，共 9,350 个。随后新增 835 个完整父节点。','4. v78 R7 为减少未证防点接入 59,150 个已证父节点，一共减少 17,394 条缺口。一个防点可能需要一整棵子树。v79、v80 允许在 33 手内调整旧限手，用更省节点的应手和证明复用缩小棋谱。','5. v81 只核查 v80 补证版。Rapfi 报告单独列出，整谱的已证数没有变化。','',
'## 版本变迁表','',
'总节点 = 父节点 + 叶子。叶子 = 全部白防 − 下层引用。引用按边数统计，父节点按保存的局面计数。已证叶包括直接成五和通过的算杀记录。表中把未证的末端白防计入叶子。','',
'v75 按两张代际表的原始记录统计，默认省略的白点也还原计数。BOOK 按引用计，原层通过数按 strict_total 规则重算，扩展前用 status_before。v75 没有保存与 v77 相同的整谱回放证据。v77 起只统计从 H8 可到达的局面。不能把两个口径的差直接当成本轮新证明数量。','',
'| 版本 | 总节点 | 父节点 | 已证父 | 未证父 | 叶子 | 已证叶 | 未证叶 | 全部白防 | 下层引用 |',
'|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|',
...data.map(([l,f,...r])=>'| ['+l+']('+f+') | '+r.map(fmt).join(' | ')+' |'),
'','[数据表](h8_v81_history.csv) · [v81 限手核查](h8_v81_rapfi33_report.md)'];
fs.writeFileSync("map/h8_v81_history.md",md.join('\n')+'\n');
fs.writeFileSync('map/h8_v81_history.csv','\uFEFF版本,文件,总节点,父节点,已证父,未证父,叶子,已证叶,未证叶,全部白防,下层引用\r\n'+data.map(r=>r.join(',')).join('\r\n')+'\r\n');
console.log(data.slice(0,3),data.at(-1));
