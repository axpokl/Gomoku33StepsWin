'use strict';
const fs=require('fs'),check=require('node:assert/strict');
const old='map/h8_v79_relaxed33_few_merged', p='map/h8_v80_relaxed33_few', end=p+'_proof';
const read=f=>fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(r=>r.split(','));
const index=f=>new Map(read(f+'_nodes').map(a=>[+a[0],a]));
const current=index(end), prev=index(old);
const files=[old,p+'_direct',p+'_compact',p+'_wide',p,p+'_merged',p+'_guided',p+'_final',p+'_reuse',p+'_cross',p+'_best',p+'_close',end];
const ss=files.map(f=>Object.fromEntries(fs.readFileSync(f+'_summary.txt','utf8').trim().split(/\r?\n/).map(r=>{const [k,v]=r.split('=');return [k,k==='variant'?v:+v]})));
const base=ss[0],last=ss.at(-1);
const equal=(a,b)=>check.equal(a,b);
const gaps=new Map(),resolved=new Map();
let originalRemoved=0,still=0,solved=0,later=0;
const parentLinks=new Map(),revised=[],prior=new Map();
const point=m=>String.fromCharCode(97+m%15)+(1+Math.floor(m/15));
const rot=Array.from({length:8},(_,t)=>Array.from({length:225},(_,m)=>{
 const x=t&1?Math.floor(m/15):m%15,y=t&1?m%15:Math.floor(m/15);
 return (t&2?14-x:x)+15*(t&4?14-y:y);
}));
const frame=new Map();
function walk(id,t,path){
 if(frame.has(id))return;
 equal(current.get(id)[1],path);
 const R=rot[t];frame.set(id,R);
 for(const [ref,w,m,tr] of parentLinks.get(id)||[]){
  if(frame.has(ref))continue;
  const nt=rot.findIndex(S=>S[rot[tr][17]]===R[17]);
  check(nt>=0);walk(ref,nt,path+' '+point(R[w])+' '+point(R[m]));
 }
}
function audit(f,ns,summary,final){
 const b=fs.readFileSync(f+'.proof');
 const u=i=>b.readUInt32LE(i);equal(u(0),0x38374847);equal(u(4),ns.size);
 let pos=8,edges=0,pending=0,links=0,closed=0;
 const seen=new Set();
 for(let t=0;t<ns.size;t++){
  const id=u(pos),ply=b[pos+4],cap=b[pos+5],used=b[pos+7],nt=b[pos+8],r=ns.get(id);
  check(r&&!seen.has(id));seen.add(id);equal(ply,+r[2]);equal(cap,+r[3]);check(cap<=33);equal(used,225-ply);pos+=9;
  const times=[];
  for(let j=0;j<nt;j++){times.push(b[pos+1]);pos+=6+u(pos+2)}
  let high=0,missing=0,direct=0,child=0;
  for(let j=0;j<used;){
   const span=b[pos],w=b[pos+1],limit=b[pos+3],type=b[pos+4],ref=u(pos+6);
   pos+=10;check(span>0&&span+j<=used&&type<=3&&limit<=cap);
   let d=0;
   if(type===0){direct+=span;pending+=span}
   if(type===1){const s=ns.get(ref);equal(+s[2],ply+2);d=+s[10];if(final)equal(+s[3],limit);child+=span;links+=span}
   if(type===2)d=ply+2;
   if(type===3)d=times[ref];
   check(d>=0&&d<=limit);
   if(!d)missing+=span;
   if(final&&type>=2)equal(d,limit);
   high=Math.max(d,high);
   if(type<=1||final){
    if(final&&type===1&&!parentLinks.has(id))parentLinks.set(id,[]);
    for(let a=0;a<span;a++){
     const key=id*225+w+a;
     if(!final){prior.set(key,[b[pos-8],limit,type,ref]);continue}
     if(type===1)parentLinks.get(id).push([ref,w+a,b[pos-8],b[pos-5]]);
     const orig=prior.get(key);
     if(!orig)continue;
     if(orig[1]!==limit||orig[0]!==b[pos-8]||orig[2]!==type||orig[3]!==ref){
      revised.push([id,w+a,orig[0],b[pos-8],orig[1],limit,d,orig[2],type,orig[3],ref]);
     }
    }
   }
   if(!final&&!type)for(let a=0;a<span;a++)gaps.set(id*225+w+a,limit);
   if(final&&prev.has(id)&&+prev.get(id)[9])for(let a=0;a<span;a++){
    const k=id*225+w+a;if(!gaps.has(k)){check(type!==0);continue}
    if(!d){equal(type,0);still++}
    else{solved++;later+=Number(d>gaps.get(k));resolved.set(id,1+(resolved.get(id)||0))}
    gaps.delete(k);
   }
   j+=span;edges+=span;
  }
  equal(missing,+r[8]);equal(direct,+r[9]);equal(child,+r[7]);equal(missing?0:high,+r[10]);
  if(!missing){closed++;if(final)equal(high,cap)}
 }
 equal(pos,b.length);equal(edges,summary.legal_edges);equal(pending,summary.missing_certificates);equal(links,summary.child_edges);equal(closed,summary.closed_groups);
}
audit(old,prev,base,false);audit(end,current,last,true);
for(const k of gaps.keys())check(!current.has(Math.floor(k/225)));
originalRemoved=gaps.size;equal(still,last.missing_certificates);equal(originalRemoved+solved+still,base.missing_certificates);
console.log({originalRemoved,solved,later,still});
walk(0,0,'h8');equal(frame.size,current.size);
const changedEdges=revised.map(([id,w,m0,m1,lim,now,d,k0,k1,c0,c1])=>{
 const R=frame.get(id),v=current.get(id),types=['GAP','CHILD','FIVE','CERT'];
 return [id,v[1],point(R[w]),point(R[m0]),point(R[m1]),lim,now,d,types[k0],types[k1],k0===1?c0:'',k1===1?c1:'',now>lim?(d?'DEEPER_RELAXED33':'BUDGET_ONLY'):('WITHIN_OLD'),m0!==m1?1:0];
});
console.log('changed',changedEdges.length,'deeper',changedEdges.filter(a=>a[12]==='DEEPER_RELAXED33').length);
const deep=new Map(read(p+'_ai').map(a=>[+a[2],a]));
const ai=read('map/h8_v79_relaxed33_few_ai').filter(r=>+r[1]===0&&prev.has(+r[2])&&!+prev.get(+r[2])[10]),keys=['PREVIOUS_MATE','DEEPER_MATE','NO_MATE_BY_33'];
const counts=keys.map(()=>Array(7).fill(0)),ids=new Set(),diag=[],raised=[],remaining=[];
for(const a of ai){
 const id=+a[2],o=prev.get(id),v=current.get(id),b=deep.get(id),h=+(b||a)[9],k=!b?0:h&&h<=33?1:2;
 equal(!b,!!+a[9]);
 check(!ids.has(id)&&o&&+o[10]===0);ids.add(id);if(b){equal(o[3],b[6]);equal(o[9],b[11]);equal(o[8],b[12]);}
 const j=!v?6:!+v[10]?5:+v[10]>+o[3]?4:3;
 counts[k][+o[9]?0:1]++;counts[k][2]++;counts[k][j]++;
 diag.push([id,o[1],o[3],o[9],+o[8]-o[9],+o[9]?(+o[8]>+o[9]?'BOTH':'DIRECT'):'DESCENDANTS',(b||a)[8],h,keys[k],['PROVED_WITHIN_OLD','PROVED_LATER','OPEN','RETIRED'][j-3],v?.[3],v?.[10],v?.[9],v?+v[8]-v[9]:'',v?resolved.get(id)||0:'',v?.[1]]);
}
equal(ids.size,base.reachable_groups-base.closed_groups);
const total=counts[0].map((_,i)=>counts.reduce((n,r)=>n+r[i],0));
let waiting=0,formerly=0,unresolved=0;
const changes=new Map(read(end+'_updates').map(r=>[+r[0],r]));
for(const [id,v] of current){
 const o=prev.get(id),u=changes.get(id);
 if(o&&+o[10])check(+v[10]);
 if(!+v[10]){
  check(ids.has(id));
  if(!+v[9])waiting++;
  remaining.push([id,v[1],v[2],v[3],v[9],+v[8]-v[9],v[8],v[4],v[11],+v[9]?(+v[8]>+v[9]?'BOTH':'DIRECT'):'DESCENDANTS']);
 }
 if(o&&+v[3]>+o[3]){
  equal(u[6],'RAISED_RELAXED33');equal(u[2],v[3]);equal(u[4],v[10]);
  if(!+v[10])unresolved++;else if(+o[10])formerly++;
  raised.push([id,v[1],o[3],v[3],o[10],v[10],u[5],v[8],u[6],+v[10]?(+o[10]?'PREVIOUSLY_PROVED':'NEWLY_PROVED'):'OPEN']);
 }
}
equal(remaining.length,total[5]);equal(waiting+last.parents_with_direct_gaps,remaining.length);
equal(raised.length-formerly-unresolved,total[4]);
remaining.sort((a,b)=>b[4]-a[4]||b[5]-a[5]);
console.log({counts,total,raised:raised.length,waiting,formerly,unresolved});
const fmt=x=>(+x).toLocaleString('en-US'),row=r=>'| '+r.join(' | ')+' |';
const save=(suffix,head,rows)=>fs.writeFileSync(p+'_'+suffix+'.csv',[head,...rows.map(r=>r.join(','))].join('\r\n')+'\r\n');
const stages=['v79 原谱','① 重搜应手','② 换序共用','③ 大分支补防','④ 小分支深入','⑤ 合并已证局面','⑥ 下层询问 Rapfi','⑦ 再合并','⑧ 同一父节点复用','⑨ 相同黑棋布局复用','⑩ 小谱','⑪ 补最后一防','⑫ 补证后合并'];
const table=ss.map((s,i)=>{
 if(i){equal(s.variant,'RELAXED33_FEW_V80');equal(s.parent_limits_synchronized,1)}
 const n=s.reachable_groups,l=s.leaves,g=s.missing_certificates;
 equal(s.verified_leaves+g,l);equal(s.verified_vct_vcf+s.immediate_fives,s.verified_leaves);equal(s.white_wins,0);
 return [n+l,n,s.closed_groups,n-s.closed_groups,l,l-g,g];
});
const [x,y,z,under,over,open,retired]=total;
const labels=['上次已有报告','加深后新报出','加深后仍未报出','合计'];
const link=(s,k)=>'['+s+']('+p.slice(4)+k+')';
const decline=read(p+'_selection').filter(r=>!+r[6]);
const sum=(r,k)=>r.reduce((t,a)=>t+(+a[k]),0);
const ai2=read(p+'_gaps_ai'),guided=read(p+'_guided_ai');
const compact=table[10],result=table.at(-1);
const k=table[0][0]-result[0];
const clean=read(p+'_close_selection').filter(r=>+r[6]);
const size=f=>fs.statSync(f+'.proof').size;
const summary=[
'# v80 · 加深 Rapfi 搜索，压缩与补证',
'',
'**H8 仍未证明 33 手必胜。** 续算采用'+link('补证版','_proof.proof')+'。以体积为先时可用'+link('小谱','_best.proof')+'。它们都从 v79 最终谱派生，原文件保留。',
'',
'## 一、两份谱怎样选',
'',
'- 小谱有 '+fmt(compact[0])+' 个节点，未证父节点 '+fmt(compact[3])+' 个，文件 '+fmt(size(p+'_best'))+' 字节。',
'- 补证版在小谱基础上再增加 '+fmt(result[0]-compact[0])+' 个节点，未证父节点再少 '+fmt(compact[3]-result[3])+' 个。补证版共 '+fmt(result[0])+' 个节点，文件 '+fmt(size(end))+' 字节，比 v79 少 '+fmt(k)+' 个节点，减少 '+(k/table[0][0]*100).toFixed(2)+'%。',
'- 对已证分支，黑棋只留一个应手。父节点取所有真实白防里最晚结束的手数，最多 33 手。'+fmt(raised.length)+' 个保留编号的预算上调，其中 '+fmt(over)+' 个原未通过的局面在旧限手之外取得证明。还有缺口时已证手数保持 0。',
'',
'## 二、Rapfi 找到了哪些杀法',
'',
'v79 剩余的 '+fmt(z)+' 个父节点中，已有报告的局面沿用上轮提示。其余 '+fmt(deep.size)+' 个全部重新搜索，每局预算从 28,000 提高到 196,000 个搜索节点。表中按原父节点编号跟踪，退出棋谱的旧分支不计通过。',
'',
'| Rapfi 的 33 手内杀法 | 原父局面 | 本轮严格通过 | 仍未通过 | 退出当前谱 |',
'|---|---:|---:|---:|---:|',
...[...counts,total].map((r,i)=>row([labels[i],fmt(r[2]),fmt(r[3]+r[4]),fmt(r[5]),fmt(r[6])])),
'',
'两批 Rapfi 报告合计 '+fmt(counts[0][2]+counts[1][2])+' 个，其中 '+fmt(counts[0][5]+counts[1][5])+' 个当前仍缺证明。引擎搜索结果只供选招。搜索未找到也不能断言白棋守得住。',
'',
'## 三、完整对照表',
'',
'| 棋谱 | 总节点 | 父节点 | 已证父 | 未证父 | 叶子 | 已证叶 | 未证叶 |',
'|---|---:|---:|---:|---:|---:|---:|---:|',
...table.map((r,i)=>row(['['+stages[i]+']('+files[i].slice(4)+'.proof)',...r.map(fmt)])),
'',
'父节点按可到达的黑棋落子后局面计，共享节点只算一次。叶子按不再指向下层父节点的白防记录计，包含待补缺口，不含 VCT 内部搜索节点。补证版通过了 '+fmt(last.verified_vct_vcf)+' 条 VCT 或 VCF 记录，另有 '+fmt(last.immediate_fives)+' 条直接成五。',
'',
'原来的 '+fmt(base.missing_certificates)+' 个未证白点中，'+fmt(solved)+' 个在同一编号和白点上补出严格证明，其中 '+fmt(later)+' 个超过该白点旧限手。另有 '+fmt(originalRemoved)+' 个随原父编号退出，'+fmt(still)+' 个仍待补。',
'',
'## 四、这次怎样降低节点量',
'',
'1. 回到上一手重选黑招。不同白棋落子顺序到达相同棋盘时，检查旋转方向，复用完整证明。',
'2. 对直接缺口较多的父节点先试一层白黑应手。对缺口不超过 35 个的局面，按同型去重后再向 Rapfi 查询 '+fmt(ai2.length)+' 个任务。只有整棵候选子树通过才接入。',
'3. 在小分支往下搜索时再向 Rapfi 查询 '+fmt(guided.length)+' 次，逐一验证实际白防。没有找到完整杀法的仍然留空。',
'4. 先在同一父局面下尝试共用杀法，再从黑棋布局相同、白棋布局不同的局面借用候选。每一次都在目标棋盘重放全部必要应手。无法通过的候选舍弃。',
'5. 第 ④ 阶段筛选时暂缓 '+fmt(decline.length)+' 个成本高的候选，未合并前合计要增加 '+fmt(sum(decline,3))+' 个节点。小谱完成后，抽取其中仍可直接补全父节点的任务重试。先压缩再排序，额外预算取小谱节点数的 3%，本次接入 '+clean.length+' 个候选。属于分批策略，未穷举全局最优方案。',
'',
'## 五、仍缺什么',
'',
'还有 '+fmt(last.parents_with_direct_gaps)+' 个父节点直接缺杀法，另有 '+fmt(waiting)+' 个只等下层。'+fmt(last.large_groups)+' 个直接缺口至少 200 的父节点合计占 '+fmt(last.large_group_gaps)+' 条白防。'+fmt(last.one_gap)+' 个父节点只有一个直接缺口，仍可能有下层缺口。',
'',
'补证版独立回放 '+(last.replay_ms/1000).toFixed(3)+' 秒，H8 的 '+last.white_first_moves+' 个白棋首应均遍历，完整证明 '+last.proven_first_moves+' 个，proof_root_ok='+last.proof_root_ok+'。计时只包含已有证明的回放。',
'',
'[源码和复核说明](../oldversion/v80/README.md) · '+link('父节点逐个诊断','_diagnosis.csv')+' · '+link('改招表','_changed_edges.csv')+' · '+link('提高预算的父节点','_raised.csv')+' · '+link('剩余父节点','_open_parents.csv')+' · '+link('剩余白防','_proof_pending.csv'),
''];
equal(changedEdges.filter(r=>r[8]==='GAP'&&r[7]>0&&r[7]>r[5]).length,later);
save('changed_edges','id,current_path,white,old_black,new_black,old_limit,new_limit,proven_total,old_kind,new_kind,old_child,new_child,flag,black_changed',changedEdges);
save('diagnosis','id,original_path,old_cap,old_direct,old_waiting,reason,rapfi_score,rapfi_total,rapfi_result,current_status,current_cap,proven_total,current_direct,current_waiting,original_gaps_solved,current_path',diag);
save('raised','id,example_path,old_cap,new_cap,old_total,proven_total,longest_known,unresolved_white,flag,status',raised);
save('open_parents','id,example_path,ply,cap,direct_gaps,waiting_on_children,unresolved_white,default_black,incoming,reason',remaining);
save('progress','file,total,parents,parents_verified,parents_open,leaves,leaves_verified,leaves_open',table.map((r,i)=>[files[i].slice(4)+'.proof',...r]));
fs.writeFileSync(p+'_progress.md',summary.join('\n'));
