'use strict';
const fs=require('fs'),check=require('node:assert/strict');
const old='map/h8_v78_r7', p='map/h8_v79_relaxed33_few', end=p+'_merged';
const read=f=>fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(r=>r.split(','));
const index=f=>new Map(read(f+'_nodes').map(a=>[+a[0],a]));
const current=index(end), prev=index(old);
const files=[old,p+'_direct',p+'_compact',p,end];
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
     if(orig[1]<limit||orig[0]!==b[pos-8]||orig[2]!==type||orig[3]!==ref){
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
console.log('changed',changedEdges.length,'deeper',changedEdges.filter(a=>a[12]==='DEEPER_RELAXED33').length,changedEdges.find(a=>a[10]===1087));
const ai=read(p+'_ai').filter(r=>+r[1]===0),keys=['WITHIN_OLD','LATER_BY_33','NO_MATE_BY_33'];
const counts=keys.map(()=>Array(7).fill(0)),ids=new Set(),diag=[],raised=[],remaining=[];
for(const a of ai){
 const id=+a[2],o=prev.get(id),v=current.get(id),h=+a[9],k=(!h||h>33)?2:h>+o[3]?1:0;
 check(!ids.has(id)&&o&&+o[10]===0);ids.add(id);equal(o[3],a[6]);equal(o[9],a[11]);equal(o[8],a[12]);
 const j=!v?6:!+v[10]?5:+v[10]>+o[3]?4:3;
 counts[k][+o[9]?0:1]++;counts[k][2]++;counts[k][j]++;
 diag.push([id,o[1],o[3],o[9],+o[8]-o[9],+o[9]?(+o[8]>+o[9]?'BOTH':'DIRECT'):'DESCENDANTS',a[8],h,keys[k],['PROVED_WITHIN_OLD','PROVED_LATER','OPEN','RETIRED'][j-3],v?.[3],v?.[10],v?.[9],v?+v[8]-v[9]:'',v?resolved.get(id)||0:'',v?.[1]]);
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
const choices=read(p+'_compact_choices').filter(a=>+a[2]&&+a[4]>+a[2]&&+a[6]<+a[5]&&current.has(+a[1])).sort((a,b)=>(b[5]-b[6])-(a[5]-a[6]));
console.log({counts,total,raised:raised.length,waiting,formerly,unresolved,choices:choices.length,top:choices[0]});
const fmt=x=>(+x).toLocaleString('en-US'),row=r=>'| '+r.join(' | ')+' |';
const save=(suffix,head,rows)=>fs.writeFileSync(p+'_'+suffix+'.csv',[head,...rows.map(r=>r.join(','))].join('\r\n')+'\r\n');
const stages=['v78 R7 原谱','① 重算直接杀法','② 比较黑招','③ 补完整子树','④ 合并同型，最终'];
const table=ss.map((s,i)=>{
 if(i){equal(s.variant,'RELAXED33_FEW');equal(s.parent_limits_synchronized,1)}
 const n=s.reachable_groups,l=s.leaves,g=s.missing_certificates;
 equal(s.verified_leaves+g,l);equal(s.verified_vct_vcf+s.immediate_fives,s.verified_leaves);equal(s.white_wins,0);
 return [n+l,n,s.closed_groups,n-s.closed_groups,l,l-g,g];
});
const [x,y,z,under,over,open,retired]=total;
const example=choices[0],labels=['报出旧限手内杀法','超过旧限手，仍在 33 手内','未报出 33 手内杀法','合计'];
const summary=[
'# v79 试验谱 · 允许延长到 33 手，优先减少节点',
'',
'**当前使用 ['+end.slice(4)+'.proof]('+end.slice(4)+'.proof)**。v78 R7 原谱保持不变。当前仍有 '+fmt(open)+' 个父节点未通过，H8 尚未证明 33 手内必胜。',
'',
'## 一、为什么有些父节点没通过',
'',
'原来的 '+fmt(z)+' 个父节点里，'+fmt(x)+' 个至少缺一条针对具体白招的杀法证明，其中 '+diag.filter(r=>r[5]==="BOTH").length+' 个还同时受下层影响。另有 '+fmt(y)+' 个本层没有缺口，仍在等下层全部通过。只要一种白防未解决，父节点就不能通过。',
'',
'在每个原父局面上让 Rapfi 重新搜索，轮到白棋走，每局预算 28,000 个搜索节点。下表左侧给出原先的原因，右侧按同一编号在新谱中的结果分组。两边各自加起来都是该行总数。',
'',
'| Rapfi 本次报告 | 原有直接缺口 | 原只等下层 | 总数 | 新谱已证且未超旧限 | 新谱已证但超旧限 | 仍未通过 | 退出新谱 |',
'|---|---:|---:|---:|---:|---:|---:|---:|',
...[...counts,total].map((r,i)=>row([labels[i],...r.map(fmt)])),
'',
'Rapfi 报出限手杀法的局面中，有 '+fmt(counts[0][5]+counts[1][5])+' 个仍缺完整证明。未报告限手杀法的局面中，有 '+fmt(counts[2][3]+counts[2][4])+' 个后来通过了严格回放。有限搜索没找到杀法也不能判定白棋能守住。',
'',
'## 二、每一步的变化',
'',
'| 棋谱 | 总节点 | 父节点 | 已证父 | 未证父 | 叶子 | 已证叶 | 未证叶 |',
'|---|---:|---:|---:|---:|---:|---:|---:|',
...table.map((r,i)=>row(['['+stages[i]+']('+files[i].slice(4)+'.proof)',...r.map(fmt)])),
'',
'父节点是黑棋落子后需要检查所有白防的局面。共享的父节点只计一次。叶子按不再指向下一层的白防记录统计，包括未补齐的记录，不含算杀程序内部搜索的节点。当前已证叶中有 '+fmt(last.verified_vct_vcf)+' 条 VCT 或 VCF 证明，另有 '+fmt(last.immediate_fives)+' 条黑棋直接成五。',
'',
'1. 允许超过旧分支手数，重新检查原来的缺口和通向下层的应手。能直接严格验证的就收成叶子。',
'2. 回到白棋刚落子的位置，比较原黑招、Rapfi 建议和其他候选。已证分支只接受更小的完整替代方案。',
'3. 对直接算杀未通过的局面尝试扩展。只有所有白防都通过才接入子树。这一步消除了 '+fmt(ss[2].missing_certificates-ss[3].missing_certificates)+' 条缺口，但增加了节点。',
'4. 合并同型、旋转和镜像局面，复查每条引用的方向和手数。最终比原谱少 '+fmt(table[0][0]-table[4][0])+' 个节点。',
'',
'**按原编号核对**。'+fmt(z)+' 个未证父中，'+fmt(under+over)+' 个在原编号上通过，'+fmt(retired)+' 个因上游改招或合并退出，'+fmt(open)+' 个仍缺证明。原来的 '+fmt(base.missing_certificates)+' 条未证叶中，'+fmt(solved)+' 条在原父节点、原白点补出证明，其中 '+fmt(later)+' 条超过该白点旧限手。另有 '+fmt(originalRemoved)+' 条随旧父节点退出，'+fmt(still)+' 条仍待补。退出的记录不算已证。',
'',
'## 三、哪些分支用了更长的杀法',
'',
'局部比较中有 '+choices.length+' 个原先已证的候选换成了手数更长、节点更少的方案，且新编号仍在最终谱内。这里只比较本次找到的方案，不能保证全局最小。',
'',
...(example?['例如原分支 **'+prev.get(+example[0])[1].toUpperCase()+'** 改为 **'+current.get(+example[1])[1].toUpperCase()+'**。这次替换把最坏手数从 '+example[2]+' 手放宽到 '+example[4]+' 手，独占节点从 '+fmt(example[5])+' 个降到 '+fmt(example[6])+' 个。这里按替换时实际能移除的子树计数，共享分支不重复计入。','']:[]),
'从 H8 起黑白每下一子各计一手。已证父节点取所有白防中最大的获胜总手数。共享子节点的上限同步给所有引用它的父节点，逐层回推到 H8，任何上限都不超过 33。还有缺口时只更新预算，已证手数保持 0。',
'',
'对比 v78，共有 '+fmt(raised.length)+' 个保留编号提高了上限。其中 '+fmt(over)+' 个本轮通过，'+fmt(formerly)+' 个原已通过，'+fmt(unresolved)+' 个仍未通过。新增编号另记。',
'',
'## 四、接下来补哪里',
'',
'还有 '+fmt(last.parents_with_direct_gaps)+' 个父节点直接缺证明，'+fmt(waiting)+' 个只等下层。直接缺口至少 200 个的 '+last.large_groups+' 个父节点占了 '+fmt(last.large_group_gaps)+' 条缺口。优先回看这些位置的上一手黑招及默认应手，同时单独补只差一个白点的 '+last.one_gap+' 个父节点。两类都要重新逐点验算。',
'',
'独立回放用时 '+(last.replay_ms/1000).toFixed(3)+' 秒。已覆盖 '+last.white_first_moves+' 个白棋首应，完整通过 '+last.proven_first_moves+' 个，proof_root_ok='+last.proof_root_ok+'。回放计时不代表逐叶从头搜索用时。',
'',
'[逐点改招及上限变化]('+p.slice(4)+'_changed_edges.csv) · [原父节点逐项诊断]('+p.slice(4)+'_diagnosis.csv) · [上调手数清单]('+p.slice(4)+'_raised.csv) · [剩余父节点]('+p.slice(4)+'_open_parents.csv) · [剩余白防]('+end.slice(4)+'_pending.csv) · [源码与字段说明](../oldversion/v79/README.md)',
''];
equal(changedEdges.filter(r=>r[8]==='GAP'&&r[7]>0&&r[7]>r[5]).length,later);
save('changed_edges','id,current_path,white,old_black,new_black,old_limit,new_limit,proven_total,old_kind,new_kind,old_child,new_child,flag,black_changed',changedEdges);
save('diagnosis','id,original_path,old_cap,old_direct,old_waiting,reason,rapfi_score,rapfi_total,rapfi_result,current_status,current_cap,proven_total,current_direct,current_waiting,original_gaps_solved,current_path',diag);
save('raised','id,example_path,old_cap,new_cap,old_total,proven_total,longest_known,unresolved_white,flag,status',raised);
save('open_parents','id,example_path,ply,cap,direct_gaps,waiting_on_children,unresolved_white,default_black,incoming,reason',remaining);
save('progress','file,total,parents,parents_verified,parents_open,leaves,leaves_verified,leaves_open',table.map((r,i)=>[files[i].slice(4)+'.proof',...r]));
fs.writeFileSync(p+'_progress.md',summary.join('\n'));
