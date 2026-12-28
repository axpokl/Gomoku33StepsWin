'use strict';
const fs=require('fs'),check=require('assert/strict');
const base='map/h8_v81_rapfi33',v80='map/h8_v80_relaxed33_few';
const load=f=>fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const read=s=>load(base+'_'+s);
const out=(s,head,rows)=>fs.writeFileSync(base+'_'+s+'.csv','\uFEFF'+head+'\r\n'+rows.map(r=>r.join(',')).join('\r\n')+'\r\n');
const idx=read('index'),log=read('search'),P=load(v80+'_open_parents'),L=load(v80+'_proof_pending');
const xy=v=>String.fromCharCode(97+v%15)+(1+Math.floor(v/15));
function point(s){const q=s.charCodeAt(0)-97+15*(Number(s.slice(1))-1);check(q>=0&&q<225&&xy(q)===s);return q}
const rotations=Array.from({length:8},(_,t)=>Array.from({length:225},(_,i)=>{
 let x=t&1?Math.floor(i/15):i%15,y=t&1?i%15:Math.floor(i/15);
 return (t&2?14-x:x)+15*(t&4?14-y:y)
}));
function canonical(m){
 return rotations.map(t=>m.map((p,i)=>t[p]+(i%2)*225).sort((x,y)=>x-y).join('.')).sort()[0]
}
const lines=[];
for(let y=0;y<15;y++)for(let x=0;x<15;x++)for(let [dx,dy] of [[1,0],[0,1],[1,1],[1,-1]]){
 if(x+dx*4>14||y+dy*4>14||y+dy*4<0)continue;
 lines.push([0,1,2,3,4].map(z=>x+z*dx+15*(y+dy*z)));
}
check.equal(lines.length,572);
function forced(m){
 const b=new Uint8Array(225);m.forEach((p,i)=>b[p]=1+(i%2));
 const block=new Set(),threat=new Map();
 for(const l of lines){
  let black=0,white=0,u=-1,v=-1;
  for(const p of l)if(b[p]===1)black++;else if(b[p]===2)white++;else{v=u;u=p}
  check(black<5&&white<5);
  if(white===4&&!black)return [xy(u),'',''];
  if(black===4&&!white)block.add(u);
  if(white===3&&!black)for(const [k,z] of [[u,v],[v,u]]){
    if(!threat.has(k))threat.set(k,new Set());threat.get(k).add(z);
  }
 }
 for(const [k,ends] of threat)if(ends.size>=2&&(!block.size||block.size===1&&block.has(k)))return [xy(k),...[...ends].slice(0,2).map(xy)];
 return null
}
const keys=new Map(),byBoard=new Map(),past=new Map(),logged=new Map(),tally=new Map();
for(const a of log){
 const [k,d,n,ev,h,ms]=a;
 check.equal(a.length,7);
 if(+h)check(ev.startsWith('-M')&&+d+Number(ev.slice(2))===+h&&+h%2===1);
 if(!logged.has(k))logged.set(k,[]);
 logged.get(k).push(a);
 const t=tally.get(n)||[0,0,0];t[0]++;t[1]+=Number(+h>0&&+h<=33);t[2]+=+ms;tally.set(n,t);
}
check.equal(idx.length,P.length+L.length);
const inherit=new Map(load(v80+'_diagnosis').filter(x=>x[9]==='OPEN'&&+x[7]>0).map(x=>[x[0],x]));
for(let j=0;j<idx.length;j++){
 const [type,id,path,w,b,k,d,h]=idx[j];
 const line=j<P.length?P[j]:L[j-P.length];
 check.equal(id,line[0]);check.equal(path,line[1]);check.equal(type,j<P.length?'PARENT':'LEAF');
 if(type==='LEAF'){check.equal(w,line[2]);check.equal(b,line[3])}
 const m=[path,w,b].filter(Boolean).join(' ').split(' ').map(point);
 check.equal(m.length,+d);check.equal(new Set(m).size,+d);
 const sig=canonical(m);
 if(keys.has(k))check.equal(keys.get(k),sig);
 if(byBoard.has(sig))check.equal(byBoard.get(sig),k);
 keys.set(k,sig);byBoard.set(sig,k);
 if(type==='PARENT'&&inherit.has(id)){
  const prev=inherit.get(id);
  check.equal(sig,canonical(prev[1].split(' ').map(point)));
  check.equal(prev[6],'-M'+(+prev[7]-m.length));
  if(!past.has(k)||+prev[7]<+past.get(k)[7])past.set(k,prev)
 }
}
check.equal(keys.size,19961);
const missing=[],all=[],counter=[],reported=new Set(),noReport=new Set(),perParent=new Map();
for(const [kind,id,path,w,b,k,d] of idx){
 const seq=[path,w,b].filter(Boolean).join(' '),m=seq.split(' ').map(point);
 const q=logged.get(k)||[],old=past.get(k),last=q.at(-1);
 check(last||old);
 for(const a of q)check.equal(a[1],d);
 const h=old?+old[7]:+last[4],ev=old?old[6]:last[3];
 const win=h>0&&h<=33;
 const f=forced(m);
 if(f&&win)throw Error('Conflicting report '+k);
 const status=f?(f[1]?'WHITE_3':'WHITE_1'):win?'BLACK_BY_33':ev.startsWith('+M')?'WHITE_RAPFI':h>33?'OVER_33':'NO_MATE';
 const r=[kind,id,seq,w,b,k,d,old?'CACHE':'V81',ev,h||'',last?.[2]||'',q.reduce((s,x)=>s+Number(x[5]),0),status,...(f||['','',''])];
 all.push(r);if(!win)missing.push(r);if(f)counter.push(r);
 (win?reported:noReport).add(k);
 const t=perParent.get(id)||[0,0,0,0];t[0]+=kind==='LEAF';t[1]+=kind==='LEAF'&&!win;t[2]+=!!f;t[3]+=kind==='PARENT'&&!win;perParent.set(id,t);
}
const sum=a=>a.reduce((m,r)=>{m[r[12]]=(m[r[12]]||0)+1;return m},{});
const fmt=n=>n.toLocaleString('en-US');
const head='类别,父编号,从H8起完整路径,本层白招,现黑招,去重任务,已下手数,来源,Rapfi分数,黑胜总手数,本轮末次预算,本轮累计毫秒,分类,白棋制胜点,后续胜点一,后续胜点二';
missing.sort((a,b)=>Number(!a[13])-Number(!b[13])||a[0].localeCompare(b[0])||a[1]-b[1]);
out('missing',head,missing);out('all',head,all);out('counterexamples',head,counter);
out('parents','父编号,路径,父局面无33手报告,直接未证白防,其中无33手报告,其中白棋可直接取胜,等待下层数',P.map(r=>{const t=perParent.get(r[0]);check.equal(t[0],+r[4]);return [r[0],r[1],t[3],t[0],t[1],t[2],r[5]]}));
console.log({rows:all.length,unique:keys.size,cached:past.size,reports:reported.size,missing:noReport.size,parents:sum(all.slice(0,P.length)),leaves:sum(all.slice(P.length)),tally:[...tally]});

// Keep recommendations separate from the result on the actual black position.
const suggestions=new Map();
for(const name of ['existing_white','replies','retry','deep'].filter(n=>fs.existsSync(base+'_'+n+'.csv'))){
 for(const r of read(name)){
  const [id,path,old,move,ev,d]=r;
  const seq=path.split(' ');check.equal(seq.length%2,0);check(!seq.includes(move));point(move);
  if(+d>0)check(ev===('+M'+(+d-seq.length)));
  const key=id+' '+path+' '+old;
  const was=suggestions.get(key);
  if(!was||!+was[5]||+d>0&&+d<+was[5])suggestions.set(key,r);
 }
}
const failures=missing.filter(r=>r[0]==='LEAF');
const help=[],alternatives=[],still=[];
for(const r of failures){
 const a=suggestions.get(r[1]+' '+r[2]);
 if(!a)throw new Error('Unchecked after white '+r[2]);
 const good=+a[5]>0&&+a[5]<=33;
 const tag=good?(a[2]===a[3]?'SAME_MOVE_HINT':'ALTERNATIVE_HINT'):'NO_HINT';
 if(good&&r[13])check(a[2]!==a[3]);
 const z=[...r,a[3],a[4],a[5]||'',tag];
 help.push(z);if(good)alternatives.push(z);else still.push(z);
}
const h2=head+',落黑前建议,落黑前评分,建议总手数,建议分类';
out('review',h2,help);out('alternatives',h2,alternatives);out('no_reply',h2,still);
out('missing_parents',head,missing.filter(r=>r[0]==='PARENT'));
const pc=sum(all.slice(0,P.length)),lc=sum(all.slice(P.length)),pw=pc.BLACK_BY_33||0,lw=lc.BLACK_BY_33||0;
const fromPre=alternatives.filter(r=>r[19]==='ALTERNATIVE_HINT').length;
const mx=new Map(),fallback=missing.filter(r=>r[0]==='PARENT');
for(const r of missing){
 const k=r[0]==='PARENT'?'父节点':'叶子';
 const req=k==='父节点'?3000000:600000;
 check(+r[10]>=req);
 mx.set(k+':'+r[6],1+(mx.get(k+':'+r[6])||0));
}
const elapsed=log.reduce((s,a)=>s+(+a[5]),0);
const witness=counter[0];
const root=all.find(r=>r[0]==='PARENT'&&+r[1]===0);
const stats=['# v81　H8 现有棋谱的 Rapfi 限手检查','',
'**暂停扩展。** 以 [v80 补证版](h8_v80_relaxed33_few_proof.proof) 为准。检查黑棋落子后的实际局面，白棋行棋。仍有 '+fmt(missing.length)+' 条记录没有得到黑棋 33 手内获胜报告，去重后为 '+fmt(noReport.size)+' 个棋盘。没有写入新应手，没有把引擎结果计入严格证明。','',
'| 检查范围 | 原未证记录 | 报出黑胜 ≤33 手 | 未达要求 | 其中可直接核实白胜 |',
'|---|---:|---:|---:|---:|',
'| 未证父节点 | '+fmt(P.length)+' | '+fmt(pw)+' | '+fmt(P.length-pw)+' | '+fmt(counter.filter(r=>r[0]==="PARENT").length)+' |',
'| 现有黑招后的叶子 | '+fmt(L.length)+' | '+fmt(lw)+' | '+fmt(L.length-lw)+' | '+fmt(counter.filter(r=>r[0]==="LEAF").length)+' |',
'| 合计 | '+fmt(idx.length)+' | '+fmt(pw+lw)+' | '+fmt(missing.length)+' | '+fmt(counter.length)+' |','',
'父节点和叶子按记录计，父节点可能正是被表中的叶子卡住。两类不能相加当作互相独立的缺口。父局面有引擎杀法也不保证当前棋谱选的每一个黑招正确。H8 本轮末次评分为 '+root[8]+'，整谱仍为 proof_root_ok=0。','',
'## 先检查哪些局面','',
'1. [白棋直接制胜清单](h8_v81_rapfi33_counterexamples.csv) 逐局列出白棋的制胜点以及两个后续成五点。程序枚举 572 条五格线，确认白棋能够立即成五，或走一步制造两个不同的胜点，同时黑棋不能立即成五。只对表中现有黑招成立。','2. [全部未达要求的父节点和叶子](h8_v81_rapfi33_missing.csv) 给出从 H8 出发的完整路径。WHITE_3 和 WHITE_1 有上面的几何依据。WHITE_RAPFI 表示引擎另报白胜。NO_MATE 表示未报出限手杀法，不能据此判断无解。OVER_33 表示报出手数超限。','3. [退回到原白招后的检查](h8_v81_rapfi33_review.csv) 只作诊断。'+fmt(failures.length)+' 条原黑招未达要求的叶子中，'+fmt(fromPre)+' 条有不同黑招的限手提示，'+fmt(alternatives.length-fromPre)+' 条建议仍是原招，'+fmt(still.length)+' 条[退回后仍没有提示](h8_v81_rapfi33_no_reply.csv)。[有手数的建议清单](h8_v81_rapfi33_alternatives.csv) 中的应手均未写回棋谱，不能抵消上一张表中的失败记录。','4. [未达要求的父节点](h8_v81_rapfi33_missing_parents.csv) 和 [全部原父节点的缺口分布](h8_v81_rapfi33_parents.csv) 用于定位上游。','',
'## 搜索与核对','',
'黑白各落一子计一手。按双方棋子、轮到谁走和八种对称方向核对，得到 '+fmt(keys.size)+' 个不同棋盘。其中 '+fmt(past.size)+' 个复用此前相同棋盘且手数可核对的 Rapfi 黑胜报告，其余 '+fmt(logged.size)+' 个重新检查。分轮提高预算，已报告限手黑胜的棋盘停止加算。最终仍未报出的父节点每局上限 300 万个搜索节点，叶子至少 60 万个，父节点只差一两个直接防点的叶子提高到 100 万。预算是上限。','',
'| 单次搜索节点上限 | 调用数 | 此轮报出黑胜 ≤33 手 |',
'|---:|---:|---:|',
...[...tally].map(([n,t])=>'| '+fmt(+n)+' | '+fmt(t[0])+' | '+fmt(t[1])+' |'),
'',
'当前落黑后的搜索共 '+fmt(log.length)+' 次，逐局用时相加为 '+fmt(Math.round(elapsed/1000))+' 秒。12 个工作进程并行，累计用时与实际经过时间不同。白棋行棋时，Rapfi 的 -M 表示黑胜，+M 表示白胜。已下手数加上剩余手数才是总手数。退回原白招后轮到黑走，符号相反。','',
'[版本变迁表](h8_v81_history.md) · [全量逐条记录](h8_v81_rapfi33_all.csv) · [原始搜索日志](h8_v81_rapfi33_search.csv) · [源码说明](../oldversion/v81/README.md)'];
fs.writeFileSync(base+'_report.md',stats.join('\n')+'\n');
console.log({fromPre,same:alternatives.length-fromPre,noReply:still.length,root:root.slice(6,13),unresolved:[...mx]});
