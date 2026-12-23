const fs=require('fs'),ok=require('assert/strict'),dir='map/v87/';
const read=f=>fs.readFileSync(f,'utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const raw=read('map/v86/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi.csv'),res=read('map/v86/paths.csv');
const point=s=>s.charCodeAt(0)-97+15*(+s.slice(1)-1),coord=i=>String.fromCharCode(97+i%15)+(Math.floor(i/15)+1);
const rot=Array.from({length:8},(_,t)=>Array.from({length:225},(_,p)=>{let x=p%15,y=Math.floor(p/15);if(t&1)[x,y]=[y,x];return (t&2?14-x:x)+15*(t&4?14-y:y)}));
const inv=rot.map(m=>m.map((_,i)=>m.indexOf(i)));
const rawboard=raw.map(r=>[3,4].map(x=>(r[x].match(/[a-o]\d+/g)||[]).map(point)));
function key([b,w],t){return [b,w].map(s=>s.map(x=>rot[t][x]).sort((a,b)=>a-b).map(x=>String.fromCharCode(1+x)).join('')).join('\0')}
function win(m,c){
 for(const [dx,dy] of [[1,0],[0,1],[1,1],[1,-1]]){
  let n=1;
  for(const s of [-1,1])for(let i=1;i<5;i++){
   let x=m%15+dx*i*s,y=Math.floor(m/15)+dy*i*s;
   if(x<0||x>=15||y<0||y>=15||!c.includes(x+15*y))break;n++;
  }
  if(n>=5)return true;
 }
 return false;
}

const size=1245129,book='map/v87/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi_fill.csv';
const data=()=>new Uint32Array(size+1),tag=data(),source=data(),limit=data(),ply=data(),best=data(),pick=data(),at=data(),tries=data(),last=data(),spent=data(),counters=data(),finalMove=data(),lastScore=[],loss=new Set(),index=new Map(),hint=data();
const uid=new Uint32Array(6554*225),view=new Uint8Array(uid.length),refs=[];
let n=0,edges=0,white=0,all=0;
function each(f,fn,partial=false){
 const s=fs.readFileSync(f,'ascii');let nr=1;
 for(let i=s.indexOf('\n')+1;i<s.length;){
  let j=s.indexOf('\n',i);if(j<0){if(partial)break;j=s.length}
  const a=s.slice(i,j).trimEnd().split(',');fn(a,nr++);i=j+1;
 }
 return nr-1;
}
function repr(b,w,t){
 const a=Buffer.alloc(64);for(let c=0;c<2;c++)for(const p of c?w:b){const i=rot[t][p];a[32*c+(i>>3)]|=1<<(i&7)}
 return a.toString('latin1')
}
for(let i=0;i<raw.length;i++){
 const r=raw[i],[b,w]=rawboard[i],occ=new Set([...b,...w]);
 ok.equal(+r[0],i);ok.equal(occ.size,+r[2]);ok.equal(b.length,w.length+1);ok.equal(+res[i][0],i);
 const path=res[i][3].toLowerCase().split(' ').map(point);
 ok.equal(key([path.filter((_,j)=>j%2===0),path.filter((_,j)=>j%2)],0),key(rawboard[i],0));
 const moves=new Map();refs.push(moves);
 if(r[9])for(const cell of r[9].split(' | ')){
  let [black,rest]=cell.split('='),[wh,k,t]=rest.split(':'),a=point(wh),m=point(black);
  ok(!occ.has(a)&&!occ.has(m)&&a!==m&&!moves.has(a));moves.set(a,[m,+k,+t]);edges++;
  ok.equal(key([[...b,m],[...w,a]],+t),key(rawboard[k],0));
 }
 ok.equal(moves.size,+r[7]);
 const sym=rot.map((_,t)=>repr(b,w,t));
 for(let u=0;u<225;u++)if(!occ.has(u)){
  all++;if(win(u,w))white++;
  let best,t0;
  for(let t=0;t<8;t++){
   const v=rot[t][u],j=32+(v>>3),s=sym[t];
   const z=s.slice(0,j)+String.fromCharCode(s.charCodeAt(j)|(1<<(v&7)))+s.slice(j+1);
   if(best===undefined||z<best){best=z;t0=t}
  }
  let k=index.get(best);
  if(!k){k=++n;index.set(best,k);tag[k]=i*225+u;limit[k]=+r[6];ply[k]=+r[2]+1}
  uid[i*225+u]=k;view[i*225+u]=t0;
  limit[k]=Math.min(limit[k],+r[6]);ok.equal(ply[k],+r[2]+1)
 }
 if(!i)ok.equal(n,35);
}

ok.equal(n,size);ok.equal(all,1402772);ok.equal(white,0);ok.equal(edges,7173);
const fixed=data(),fixedId=data(),baseLimit=limit.slice();
let adjusted=0;
for(let i=0;i<raw.length;i++)for(const [w,[m,c,t]] of refs[i]){
 const j=i*225+w,k=uid[j];let x=rot[view[j]][m];
 if(fixed[k]&&fixed[k]!==x+1){
  const [b,v]=rawboard[i];let s=0;
  for(;s<8;s++)if(rot[s][m]===fixed[k]-1&&repr(b,[...v,w],s)===repr(b,[...v,w],view[j]))break;
  ok(s<8);view[j]=s;x=rot[s][m];adjusted++;
 }
 ok(!fixedId[k]||fixedId[k]===c);fixed[k]=x+1;fixedId[k]=c;
 ok(+raw[c][6]<=+raw[i][6]);limit[k]=Math.min(limit[k],+raw[c][6]);
}
ok.equal(adjusted,2);ok.equal(fixed.filter(Boolean).length,6641);
function occupied(k,m){
 const j=tag[k],p=inv[view[j]][m],r=rawboard[Math.floor(j/225)];
 return p===j%225||r[0].includes(p)||r[1].includes(p)
}
function ends(k,m){
 const j=tag[k],p=inv[view[j]][m];return win(p,rawboard[Math.floor(j/225)][0])
}

index.clear();
const preview=process.argv.includes("preview"),localMode=data(),which=data(),evidenceCode=data(),fixedBound=data(),queried=data();
ok.equal(each(dir+'candidates.csv',(r,k)=>{
 const [id,i,w,t,c,y,s]=r.map(Number),j=i*225+w;
 ok.equal(id,k);ok.equal(j,tag[k]);ok.equal(c,limit[k]);ok(y===255||y<225&&!occupied(k,y));
 ok(t===view[j]||fixed[k]&&k===34);source[k]=s;hint[k]=y;
 if(fixed[k])ok.equal(y+1,fixed[k]);
}),n);
function candidate(k,m,d,line){
 if(!d||loss.has(k*256+m))return;
 if(fixed[k])ok.equal(fixed[k]-1,m);
 ok(d%2&&d<=33&&d>ply[k]&&m>=0&&m<225&&!occupied(k,m));
 if(which[k]&&best[k])return;
 if(!best[k]||d<best[k]||d===best[k]&&m===hint[k]&&pick[k]!==m){
  best[k]=d;pick[k]=m;at[k]=line;
 }
}
for(const [seq,name] of ['local','strong'].entries()){
 let z=0;
 ok.equal(each(dir+name+'.csv',(r,k)=>{
  const [id,m,d,t,how]=r.map(Number);ok.equal(id,k);
  if(!d){ok.equal(how,0);return}
  ok(!which[k]&&d<=limit[k]&&how>=1&&how<=3&&t<=1);
  if(d===ply[k]+1)ok(ends(k,m));
  candidate(k,m,d,(seq+2)*1e8+k);which[k]=seq+1;localMode[k]=d===ply[k]+1?1:t?3:2;
  tries[k]++;z++;
 }),n);
 console.log(name,z);
}
const direct=read(dir+'direct.csv'),vcf=read(dir+'vct.csv'),localBest=new Map();
for(const [row,r] of vcf.entries()){
 const id=+r[0],d=+r[7];
 if(!d)continue;ok.equal(r[3],raw[id][3]+'/'+raw[id][4]);ok(d<=+raw[id][6]);
 if(!localBest.has(id)||localBest.get(id).d>d)localBest.set(id,{d,row:row+1,kind:r[6]==='VCT'?3:2});
}
for(let k=1;k<=n;k++)if(fixed[k]){
 const id=fixedId[k],r=direct[id],d=+r[1],m=fixed[k]-1;
 ok.equal(+r[0],id);ok.equal(+r[2],+raw[id][6]);ok.equal(+r[4],+raw[id][1]);
 fixedBound[k]=+raw[id][6];
 if(r[6].includes('白杀')){loss.add(k*256+m);best[k]=0;continue}
 if(!which[k]&&localBest.has(id)){
  const a=localBest.get(id);
  if(a.d<=limit[k]){candidate(k,m,a.d,4e8+a.row);which[k]=3;localMode[k]=a.kind}
 }
 if(d)candidate(k,m,d,5e8+id);
 tries[k]++;
}
let calls=0,sec=0,mis=0;
function logs(f,partial,offset=0){
 const nr=each(f,(r,line)=>{line+=offset;
  ok.equal(r.length,11);const [k,m,p,c,nodes,,d,play,first,ms]=r.map(Number),ev=r[5];
  ok(k>0&&k<=size&&ply[k]+(m===255?0:1)===p&&[limit[k],33].includes(c)&&nodes>0);
  ok(play>=0&&play<225&&play!==m&&!occupied(k,play));
  if(m!==255)ok(m<225&&!occupied(k,m)&&!ends(k,m));
  let good=0;
  if(first===play&&/^[+-]M[1-9]\d*$/.test(ev)&&ev[0]===(m===255?'+':'-')){
   const z=p+Number(ev.slice(2));if(z%2&&z<=c&&(z!==p+1||ends(k,play)))good=z;
  }
  ok.equal(d,good,'bad score at '+line);
  if(first!==play&&ev.includes('M'))mis++;
  sec+=ms;calls++;
  queried[k]++; if(m!==255||d===p+1){
   tries[k]++;last[k]=line;lastScore[k]=ev;spent[k]=Math.max(spent[k],nodes);
   if(m!==255&&first===play&&ev.startsWith('+M')){
    loss.add(256*k+m);counters[k]++;if(best[k]&&pick[k]===m)best[k]=0;
   }
   if(d)candidate(k,m===255?play:m,d,line)
  }
 },partial);
 console.log('checked queries',nr,'misaligned ignored',mis,'white candidates',loss.size);
}

if(!preview||fs.existsSync(dir+'engine.csv'))logs(dir+'engine.csv',preview);
if(fs.existsSync(dir+'depth.csv'))logs(dir+'depth.csv',preview||process.argv.includes('snapshot'),100000000);

let done=0,matched=0,missing=0,low=0,high=0;
for(let k=1;k<=n;k++){if(!tries[k])missing++;if(best[k]){done++;if(best[k]<=limit[k])matched++;else high++}else low++}
console.log({done,matched,missing,low,high,seconds:sec/1000});
if(!preview)ok.equal(missing,0);

// Independent local checks on unrotated true positions.
const lines=[];
for(let i=0;i<225;i++)for(const [dx,dy] of [[1,0],[0,1],[1,1],[1,-1]]){
 const x=i%15+4*dx,y=Math.floor(i/15)+4*dy;
 if(x>=0&&x<15&&y>=0&&y<15)lines.push([0,1,2,3,4].map(k=>i+k*(dx+15*dy)))
}
ok.equal(lines.length,572);
const patterns=rawboard.map(([b,w])=>{
 const a=[];
 for(const l of lines){
  let black=0,white=0,empty=[];
  for(const x of l)if(b.includes(x))black++;else if(w.includes(x))white++;else empty.push(x);
  if(black>=3&&!white)a.push([1,empty]);else if(white>=2&&!black)a.push([2,empty])
 }
 return a
});
function fault(i,u,m,total){
 const ws=[],bb=new Set();
 for(const [side,cells] of patterns[i]){
  if(side===1){
   if(cells.includes(u))continue;
   if(cells.length===1&&cells[0]===m)return total===+raw[i][2]+2?'':'TERMINAL_TIME';
   if(cells.length===1)bb.add(cells[0]);
   if(cells.length===2&&cells.includes(m))bb.add(cells[0]===m?cells[1]:cells[0]);
  }else if(!cells.includes(m)&&(cells.length<3||cells.includes(u)))ws.push(cells)
 }
 const threat=new Map();
 for(const a of ws){
  const holes=a.filter(z=>z!==u);
  if(holes.length<=1)return 'WHITE_1';
  for(const [x,y] of [holes,[holes[1],holes[0]]]){
   const v=threat.get(x);
   if(v!==undefined&&v!==y&&(bb.size===0||bb.size===1&&bb.has(x)))return 'WHITE_3';
   threat.set(x,y)
  }
 }
 if(total===+raw[i][2]+2)return 'NOT_FIVE';
 if(total===+raw[i][2]+4&&bb.size<2)return 'NOT_MATE_TWO';
 return ''
}
const blocked=new Map(),passed=new Uint8Array(size+1);
for(let j=0;j<uid.length;j++){
 const k=uid[j],d=best[k];if(!k||!d)continue;
 const i=Math.floor(j/225),u=j%225,m=inv[view[j]][pick[k]];
 const err=fault(i,u,m,d);if(err)blocked.set(k,err)
}
console.log('near-term counterexamples in selected black moves',blocked.size,[...blocked].slice(0,3));
for(const k of blocked.keys())best[k]=0;
const dry=preview;const mem=[];



const order=raw.map((_,i)=>i).sort((a,b)=>+raw[b][2]-raw[a][2]);
const incoming=raw.map(()=>[]);
for(let k=1;k<=n;k++)if(fixedId[k])incoming[fixedId[k]].push(k);
const boundFor=(j,k)=>{
 const d=best[k],ref=refs[Math.floor(j/225)].get(j%225);
 return d&&ref&&d<=+raw[ref[1]][6]?+raw[ref[1]][6]:d;
};
let derived=0;
for(const i of order){
 const need=incoming[i].filter(k=>!best[k]||best[k]>limit[k]);if(!need.length)continue;
 let mx=0;
 for(let u=0;u<225;u++){
  const j=i*225+u,k=uid[j];if(!k)continue;
  const d=best[k],ref=refs[i].get(u);
  if(!d||d>+raw[i][6]||ref&&d>+raw[ref[1]][6]){mx=0;break}
  mx=Math.max(mx,d);
 }
 if(mx)for(const k of need)if(mx<=limit[k]&&!blocked.has(k)&&!loss.has(k*256+fixed[k]-1)){
  best[k]=mx;pick[k]=fixed[k]-1;at[k]=6e8+i;derived++;
 }
}
console.log({derived});

const getOut=(file,head)=>{
 if(dry)return {row:(...v)=>{if(file===book)mem.push(v.map(String))},close:()=>{}};
 const fd=fs.openSync(file,'w');let s='\uFEFF'+head+'\r\n';
 function flush(){if(s){fs.writeFileSync(fd,s);s=''}}
 return {row:(...v)=>{s+=v.join(',')+'\r\n';if(s.length>131072)flush()},close:()=>{flush();fs.closeSync(fd)}}
};
const miss=getOut(dir+'unresolved.csv','父编号,路径至白招,白招,父限,原因,任务,最大已查预算,最后评分,最后行号,曾有候选报白杀'),
late=getOut(dir+'over_limit.csv','父编号,路径至白招,白招,父限,仅供复查的候选黑招,黑胜总手数,超出手数,任务,证据,实际适用限手'),
diff=getOut(dir+'different.csv','父编号,父限,复算总手数,黑招,白招列表,数量'),
old=getOut(dir+'original_changes.csv','父编号,白招,旧黑招,原子编号,原子总手数,新谱黑招,复算总手数,父限,任务,结果'),
out=getOut(book,'id,source_index,ply,black,white,parent_limit,legal_white,matched,open,default_black,default_by_total,exceptions_white_black_total,links_white_child_transform'),
status=getOut(dir+'parents.csv','父编号,路径,父限,合法白招,入谱,默认,例外,未算出,超限,短于父限,本层最大合格手数,本层全覆盖');
const proof=getOut(dir+'evidence.csv','task,canonical_black,total,source,record');
function evidence(line){
 return !line?['none',0]:line>=6e8?['rollup',line-6e8]:line>=5e8?['direct',line-5e8]:line>=4e8?['vct',line-4e8]:line>=3e8?['strong',line-3e8]:line>=2e8?['local',line-2e8]:line>1e8?['depth',line-1e8]:['engine',line]
}
let full=0,added=0,accepted=0,lateN=0,noN=0,defN=0,oldChanges=0,oldOk=0,lower=0,skipped=0,term=0,allNew=0,whiteRisk=0;
const defArr=read(dir+'defaults.csv'),rootCounts=[],coverage=[],allowed=new Uint8Array(uid.length);
for(let i=0;i<raw.length;i++){
 const r=raw[i],limit0=+r[6],items=[],freq=new Map(),alter=new Map(),links=[];
 let a=0,l=0,lo=0,unk=0,worst=0;
 for(let w=0;w<225;w++){
  const j=i*225+w,k=uid[j];if(!k)continue;
  const ref=refs[i].get(w),cap0=ref?+raw[ref[1]][6]:limit0;
  const d=boundFor(j,k),valid=d&&d<=cap0,m=d?inv[view[j]][pick[k]]:255;
  if(ref&&m!==255)ok.equal(m,ref[0]);
  if(ref){
   if(valid)oldOk++;
   if(!valid||ref[0]!==m||+raw[ref[1]][6]!==d){
    oldChanges++;old.row(i,coord(w),coord(ref[0]),ref[1],raw[ref[1]][6],valid?coord(m):'',d||'',limit0,k,!d?'未算出':!valid?'超父限':ref[0]!==m?'改招':'手数变化')
   }
   if(valid&&ref[0]===m)links.push([coord(w),ref[1],ref[2]].join(':'))
  }else allNew++;
  const path=res[i][3]+' '+coord(w).toUpperCase();
  if(!d){
   unk++;noN++;if(counters[k])whiteRisk++;
   miss.row(i,path,coord(w),limit0,blocked.get(k)||'NO_CONFIRMED_MATE',k,spent[k],lastScore[k],evidence(last[k]).join(':'),counters[k]?1:0);
   continue
  }
  if(!valid){
   l++;lateN++;late.row(i,path,coord(w),limit0,coord(m),d,d-cap0,k,evidence(at[k]).join(':'),cap0);continue
  }
  if(!passed[k]){proof.row(k,pick[k],best[k],...evidence(at[k]));passed[k]=1}
  allowed[j]=m+1;accepted++;a++;if(!ref)added++;
  if(d===+r[2]+2)term++;
  if(d<limit0){
   const label=d*256+m;if(!alter.has(label))alter.set(label,[]);
   alter.get(label).push(coord(w));lo++;lower++
  }
  worst=Math.max(worst,d);items.push([w,m,d]);freq.set(m,(freq.get(m)||0)+1)
 }
 let def=255,mx=0;const prior=+defArr[i][1];
 for(const [m,z] of freq)if(z>mx||z===mx&&m===prior){mx=z;def=m}
 const dd=new Map(),ex=[];
 for(const [w,m,d] of items){
  if(m===def){if(!dd.has(d))dd.set(d,[]);dd.get(d).push(coord(w))}
  else ex.push([coord(w),coord(m),d].join(':'))
 }
 for(const [label,x] of alter)diff.row(i,limit0,label>>8,coord(label&255),x.join(' '),x.length);
 defN+=mx;
 const n=225-+r[2];ok.equal(a+l+unk,n);
 if(!l&&!unk)full++;
 out.row(...r.slice(0,5),limit0,n,a,l+unk,def===255?'':coord(def),[...dd].map(([d,x])=>d+'='+x.join(' ')).join(' | '),ex.join(' '),links.join(' '));
 status.row(i,res[i][3],limit0,n,a,mx,a-mx,unk,l,lo,worst||'',+(n===a));
 if(!i)rootCounts.push(n,a,unk,l);
 coverage.push([n,a,unk,l]);
}
for(const x of [out,late,miss,proof,status,old,diff])x.close();
ok.equal(all,accepted+lateN+noN);ok.equal(allNew,all-7173);ok.equal(accepted,oldOk+added);
// Discard the in-memory move lists. Re-read the compressed file and
// reconstruct each actual defence, never assuming unlisted defaults.
let checked=0;const uniqueBlack=new Uint16Array(n+1);
const checkRows=dry?(_,fn)=>{mem.forEach((v,i)=>fn(v,i+1));return mem.length}:each;
ok.equal(checkRows(book,(r,row)=>{
 const i=row-1;ok.equal(+r[0],i);
 const m=new Map();ok.deepEqual(r.slice(0,5),raw[i].slice(0,5));ok.equal(+r[5],+raw[i][6]);let linked=0;
 const record=(wh,bl,d)=>{
  const w=point(wh),b=point(bl),j=i*225+w,k=uid[j];
  ok(k&&!m.has(w)&&b!==w&&wh===coord(w)&&bl===coord(b));
  ok.equal(b+1,allowed[j]);ok.equal(+d,boundFor(j,k));ok(+d<=+r[5]&&+d<=33&&+d>+r[2]);
  ok.equal(rot[view[j]][b],pick[k]);
  if(uniqueBlack[k])ok.equal(uniqueBlack[k],pick[k]+1);
  uniqueBlack[k]=pick[k]+1;m.set(w,b);checked++;
 };
 if(r[10])for(const cell of r[10].split(' | ')){const [d,ws]=cell.split('=');for(const w of ws.split(' '))record(w,r[9],d)}
 if(r[11])for(const cell of r[11].split(' '))record(...cell.split(':'));
 if(r[12])for(const cell of r[12].split(' ')){
  const [wh,c,t]=cell.split(':'),w=point(wh),b=m.get(w);ok(b!==undefined);ok.deepEqual(refs[i].get(w),[b,+c,+t]);linked++;
  const [B,W]=rawboard[i];ok.equal(key([[...B,b],[...W,w]],+t),key(rawboard[c],0));ok(+raw[c][6]<=+r[5])
 }
 ok.equal(linked,[...refs[i].keys()].filter(w=>allowed[i*225+w]).length);ok.equal(m.size,+r[7]);ok.equal(m.size+(+r[8]),225-+r[2]);
}),6554);
ok.equal(checked,accepted);
console.log({all,accepted,added,defN,full,lateN,noN,term,lower,oldOk,oldChanges,rootCounts,whiteRisk,checked});



const reachable=new Set([0]);
for(const i of order.slice().reverse())if(reachable.has(i))for(const [,c] of refs[i].values())reachable.add(c);
ok.equal(reachable.size,raw.length);
const nonlocal=getOut(dir+'supplement.csv','父编号,当前方向路径至黑招,白招,黑招,父上限,谱中总手数,验证总手数,原子编号,去重任务,来源,记录,实际方向至标准方向');
const category=['直接成五','VCF','VCT','原谱节点Rapfi','新增应手Rapfi','子节点全防回推'];
const tally=getOut(dir+'breakdown.csv','采用依据,去重任务,实际防点,其中原谱应对,其中新增应对');
const rows=category.map(s=>[s,0,0,0,0]),seen=data();
const tree=getOut(dir+'rollup.csv','编号,路径,总手数上限,原类型,本层合法白招,本层合格,本层本地通过,本层缺口,原谱子树递归缺口分支数,沿原谱递归通过含Rapfi,递归总手数,完全本地可回放含叶子截断,本地递归总手数,本节点直接Rapfi,本节点直接VCF或VCT');
const roll=data(),strict=data(),root=getOut(dir+'first.csv','白招,黑招,去重任务,原子编号,本层总手数,本层合格,沿原谱递归通过,本地证明通过');
let recap=0,subLocal=0,totalLocal=0,queries=0;
for(const i of order){
 let fail=0,vfail=0,s=0,t=0,count=0,l=0,gap=0;
 for(let u=0;u<225;u++){
  const j=i*225+u,k=uid[j];if(!k)continue;
  const ref=refs[i].get(u),good=allowed[j]!==0,b=good?boundFor(j,k):0;
  const p=good?(ref?roll[ref[1]]:b):0;
  const z=good?(ref?strict[ref[1]]:which[k]?best[k]:0):0;
  if(!p){fail++;if(ref&&good)gap++}else s=Math.max(s,p);
  if(!z)vfail++;else t=Math.max(t,z);
  if(!i)root.row(coord(u),good?coord(allowed[j]-1):'',k,ref?ref[1]:'',b||'',+good,+!!p,+!!z);
  if(!good)continue;
  let r=rows[which[k]?localMode[k]-1:at[k]>=6e8?5:at[k]>=5e8?3:4];
  if(!seen[k]){r[1]++;seen[k]=1}r[2]++;r[ref?3:4]++;count++;
  if(which[k])l++;
  else nonlocal.row(i,res[i][3]+' '+coord(u).toUpperCase()+' '+coord(allowed[j]-1).toUpperCase(),coord(u),coord(allowed[j]-1),raw[i][6],b,best[k],ref?ref[1]:'',k,...evidence(at[k]),view[j]);
 }
 if(!fail){ok(s&&s<=+raw[i][6]);roll[i]=s;recap++}
 if(!vfail)strict[i]=t;
 if(!refs[i].size&&localBest.has(i))strict[i]=localBest.get(i).d;
 if(strict[i]){ok(strict[i]<=+raw[i][6]);subLocal++}
 totalLocal+=l;
 const [legal,a]=coverage[i];ok.equal(a,count);
 tree.row(i,res[i][3],raw[i][6],refs[i].size?'父':'叶',legal,a,l,legal-a,gap,+!!roll[i],roll[i]||'',+!!strict[i],strict[i]||'',direct[i][1],localBest.get(i)?.d||0)
}
for(const r of rows)tally.row(...r);
for(const file of [tally,root,tree,nonlocal])file.close();
const todo=getOut(dir+'requests.csv','任务,代表父编号,代表白招,最严限手,黑胜手数,代表黑招,最大落子后预算,原子编号,代表路径,不满足防点数');
const diffs=data();for(let j=0;j<uid.length;j++)if(uid[j]&&!allowed[j])diffs[uid[j]]++;
let todoN=0,brief=[];
for(let k=1;k<=n;k++)if(diffs[k]){
 const j=tag[k],i=Math.floor(j/225);
 const a=[k,i,coord(j%225),limit[k],best[k]||'',best[k]?coord(inv[view[j]][pick[k]]):'',spent[k],fixedId[k]||'',res[i][3],diffs[k]];
 if(todoN++<6)brief.push(a.slice(0,7));todo.row(...a)
}
todo.close();
console.log(rows);console.log({recap,subLocal,totalLocal,rootTotal:roll[0],strictRoot:strict[0],todoN,calls},brief);
