const fs=require('fs'),ok=require('assert/strict'),dir='map/v74/fill/';
const read=f=>fs.readFileSync(f,'utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const raw=read('map/v74/wl_v74_h8_33_mono_fast_few_sym_same.csv'),res=read('map/v74/check/results.csv');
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

const size=544679,book='map/v74/wl_v74_h8_33_mono_fast_few_sym_same_fill.csv';
const data=()=>new Uint32Array(size+1),tag=data(),source=data(),limit=data(),ply=data(),best=data(),pick=data(),at=data(),tries=data(),last=data(),spent=data(),counters=data(),finalMove=data(),lastScore=[],loss=new Set(),index=new Map(),hint=data();
const uid=new Uint32Array(2747*225),view=new Uint8Array(uid.length),refs=[];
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
ok.equal(n,size);ok.equal(all,594478);ok.equal(white,0);ok.equal(edges,3216);
function occupied(k,m){
 const j=tag[k],p=inv[view[j]][m],r=rawboard[Math.floor(j/225)];
 return p===j%225||r[0].includes(p)||r[1].includes(p)
}
function ends(k,m){
 const j=tag[k],p=inv[view[j]][m];return win(p,rawboard[Math.floor(j/225)][0])
}
ok.equal(each(dir+'candidates.csv',(r,k)=>{
 const [id,i,w,t,c,y,s]=r.map(Number),j=i*225+w;
 ok.equal(id,k);ok.equal(j,tag[k]);ok.equal(t,view[j]);ok.equal(c,limit[k]);
 ok(y===255||y<225&&!occupied(k,y));source[k]=s;hint[k]=y;
}),n);
console.log('index checked',all,n);
let oldbest=new Uint8Array(2747);
for(const f of ['rapfi','deep'])for(const r of read('map/v74/check/'+f+'.csv')){
 const i=+r[0],d=+r[7];if(!d)continue;
 ok.equal(raw[i][3]+'/'+raw[i][4],r[3]);ok.equal(+raw[i][2],+r[1]);
 ok.equal(r[6],'-M'+(d-r[1]));ok(d%2&&d>+r[1]&&d<=+r[4]&&d<=33);
 ok.equal(r[10],r[12].split(' ')[0].toLowerCase());ok.equal(+r[11],1);
 oldbest[i]=Math.min(oldbest[i]||99,d)
}
function candidate(k,m,d,line){
 if(!d||loss.has(256*k+m))return;
 ok(d%2===1&&d<=33&&d>ply[k]&&m>=0&&m<225&&!occupied(k,m));
 if(!best[k]||d<best[k]||(d===best[k]&&m===hint[k]&&pick[k]!==m)){
  pick[k]=m;best[k]=d;at[k]=line
 }
}
const carry=[];
for(let i=0;i<raw.length;i++){
 const [b,w]=rawboard[i],d=oldbest[i];ok.equal(d,+res[i][6]);if(!d)continue;
 for(const m of b){
  const rem=b.filter(x=>x!==m);let v,y;
  for(let t=0;t<8;t++){const a=repr(rem,w,t);if(v===undefined||a<v){v=a;y=t}}
  const k=index.get(v);
  if(k){ok(!occupied(k,rot[y][m]));carry.push([k,rot[y][m],d,1000000000+i])}
 }
}
index.clear();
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
  if(m!==255||d===p+1){
   tries[k]++;last[k]=line;lastScore[k]=ev;spent[k]=Math.max(spent[k],nodes);
   if(m!==255&&first===play&&ev.startsWith('+M')){
    loss.add(256*k+m);counters[k]++;if(best[k]&&pick[k]===m)best[k]=0;
   }
   if(d)candidate(k,m===255?play:m,d,line)
  }
 },partial);
 console.log('checked queries',nr,'misaligned ignored',mis,'white candidates',loss.size);
}
const preview=process.argv.includes('preview');
logs(dir+'engine.csv',preview);
if(fs.existsSync(dir+'depth.csv'))logs(dir+'depth.csv',preview||process.argv.includes('snapshot'),100000000);
for(const a of carry)candidate(...a);
let done=0,matched=0,missing=0,low=0,high=0;
for(let k=1;k<=n;k++){if(!tries[k])missing++;if(best[k]){done++;if(best[k]<=limit[k])matched++;else high++}else low++}
console.log({done,matched,missing,low,high,carry:carry.length,seconds:sec/1000});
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

const getOut=(file,head)=>{
 if(dry)return {row:(...v)=>{if(file===book)mem.push(v.map(String))},close:()=>{}};
 const fd=fs.openSync(file,'w');let s='\uFEFF'+head+'\r\n';
 function flush(){if(s){fs.writeFileSync(fd,s);s=''}}
 return {row:(...v)=>{s+=v.join(',')+'\r\n';if(s.length>131072)flush()},close:()=>{flush();fs.closeSync(fd)}}
};
const miss=getOut(dir+'unresolved.csv','父编号,路径至白招,白招,父限,原因,任务,最大已查预算,最后评分,最后行号,曾有候选报白杀'),
late=getOut(dir+'over_limit.csv','父编号,路径至白招,白招,父限,仅供复查的候选黑招,黑胜总手数,超出手数,任务,证据'),
diff=getOut(dir+'different.csv','父编号,父限,复算总手数,黑招,白招列表,数量'),
old=getOut(dir+'original_changes.csv','父编号,白招,旧黑招,原子编号,原子总手数,新谱黑招,复算总手数,父限,任务,结果'),
out=getOut(book,'id,source_index,ply,black,white,parent_limit,legal_white,matched,open,default_black,default_by_total,exceptions_white_black_total,links_white_child_transform'),
status=getOut(dir+'parents.csv','父编号,路径,父限,合法白招,入谱,默认,例外,未算出,超限,短于父限,本层最大合格手数,本层全覆盖');
const proof=getOut(dir+'evidence.csv','task,canonical_black,total,source,record');
function evidence(line){
 return line>=1e9?['v74',line-1e9]:line>1e8?['depth',line-1e8]:['engine',line]
}
let full=0,added=0,accepted=0,lateN=0,noN=0,defN=0,oldChanges=0,oldOk=0,lower=0,skipped=0,term=0,allNew=0,whiteRisk=0;
const defArr=read(dir+'defaults.csv'),rootCounts=[],coverage=[],allowed=new Uint8Array(uid.length);
for(let i=0;i<raw.length;i++){
 const r=raw[i],limit0=+r[6],items=[],freq=new Map(),alter=new Map(),links=[];
 let a=0,l=0,lo=0,unk=0,worst=0;
 for(let w=0;w<225;w++){
  const j=i*225+w,k=uid[j];if(!k)continue;
  const d=best[k],valid=d&&d<=limit0,m=valid||d?inv[view[j]][pick[k]]:255,ref=refs[i].get(w);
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
   l++;lateN++;late.row(i,path,coord(w),limit0,coord(m),d,d-limit0,k,evidence(at[k]).join(':'));continue
  }
  if(!passed[k]){proof.row(k,pick[k],d,...evidence(at[k]));passed[k]=1}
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
ok.equal(all,accepted+lateN+noN);ok.equal(allNew,all-3216);ok.equal(accepted,oldOk+added);
// Discard the in-memory move lists. Re-read the compressed file and
// reconstruct each actual defence, never assuming unlisted defaults.
let checked=0;const uniqueBlack=new Uint16Array(n+1);
const checkRows=dry?(_,fn)=>{mem.forEach((v,i)=>fn(v,i+1));return mem.length}:each;
ok.equal(checkRows(book,(r,row)=>{
 const i=row-1;ok.equal(+r[0],i);
 const m=new Map();
 const record=(wh,bl,d)=>{
  const w=point(wh),b=point(bl),j=i*225+w,k=uid[j];
  ok(k&&!m.has(w)&&b!==w&&wh===coord(w)&&bl===coord(b));
  ok.equal(b+1,allowed[j]);ok.equal(+d,best[k]);ok(+d<=+r[5]&&+d<=33&&+d>+r[2]);
  ok.equal(rot[view[j]][b],pick[k]);
  if(uniqueBlack[k])ok.equal(uniqueBlack[k],pick[k]+1);
  uniqueBlack[k]=pick[k]+1;m.set(w,b);checked++;
 };
 if(r[10])for(const cell of r[10].split(' | ')){const [d,ws]=cell.split('=');for(const w of ws.split(' '))record(w,r[9],d)}
 if(r[11])for(const cell of r[11].split(' '))record(...cell.split(':'));
 if(r[12])for(const cell of r[12].split(' ')){
  const [wh,c,t]=cell.split(':'),w=point(wh),b=m.get(w);ok(b!==undefined);
  const [B,W]=rawboard[i];ok.equal(key([[...B,b],[...W,w]],+t),key(rawboard[c],0));ok(+raw[c][6]<=+r[5])
 }
 ok.equal(m.size,+r[7]);ok.equal(m.size+(+r[8]),225-+r[2]);
}),2747);
ok.equal(checked,accepted);
console.log({all,accepted,added,defN,full,lateN,noN,term,lower,oldOk,oldChanges,rootCounts,whiteRisk,checked});

const byType=[['原有应手的白点',3216,oldOk],['原谱未列的白点',allNew,added],['合计',all,accepted]];
const uniqueOK=passed.reduce((s,v)=>s+v,0);
const h8=new Set(),h8ok=new Set();
for(let w=0;w<225;w++)if(uid[w]){h8.add(uid[w]);if(allowed[w])h8ok.add(uid[w])}
const fmt=n=>n.toLocaleString('en-US');
const lines84=[
 '# v74 全盘补白与限手复算',
 '',
 '范围为原始 2,747 个黑棋落子后的局面，每个局面补一手白棋和一手黑棋。保留原谱，不从新产生的局面继续扩展。所有记录按原局面的坐标存储。',
 '',
 '| 白防来源 | 合法白招 | 合格入谱 | 仍未入谱 |',
 '|---|---:|---:|---:|',
 ...byType.map(([title,a,b])=>'| '+title+' | '+fmt(a)+' | '+fmt(b)+' | '+fmt(a-b)+' |'),
 '',
 '- 原始编号下覆盖 '+(accepted/all*100).toFixed(4)+'%。共有 '+fmt(full)+' 个父局面本层白招全部达标。其余 '+fmt(raw.length-full)+' 个仍有缺口。这些比例不能代表根节点的证明完成度。',
 '- 全部白招经旋转、镜像、同型合并后有 '+fmt(n)+' 个局面。每个局面都实际调用引擎。不同父节点的限额可能不同，最终按各自父限判断。至少一次被采用的去重应手共 '+fmt(uniqueOK)+' 个。',
 '- H8 的 224 个白招都已检查。按真实白点有 '+rootCounts[1]+' 个入谱，'+rootCounts[2]+' 个未获限手黑杀，'+rootCounts[3]+' 个超父限。按对称分组有 '+h8ok.size+' / '+h8.size+' 类入谱。',
 '- 合格应手中有 '+fmt(defN)+' 条使用母局面最常用的黑招，'+fmt(accepted-defN)+' 条另存。共有 '+fmt(term)+' 条是黑棋当手成五。导出后按白点重新展开核对了 '+fmt(checked)+' 条。',
 '',
 '## 待处理清单',
 '',
 '1. [未算出或证据不足](unresolved.csv) 共 '+fmt(noN)+' 条。包括评分没有给出黑胜手数、引擎主变化与最终着不符等。清单中的路径停在白招。候选黑招被白棋反杀不代表该白点无解。'+(blocked.size?'有 '+blocked.size+' 个任务因短杀检查不一致而隔离。':''),
 '2. [超出父限](over_limit.csv) 共 '+fmt(lateN)+' 条。Rapfi 在 33 手内报黑胜，但手数超过父节点上限。候选只供复查。',
 '3. [短于父限](different.csv) 按父编号、总手数、黑招分组，含 '+fmt(lower)+' 条合格白招。新补的白招没有原子节点手数，使用父限作比较。',
 '4. [原有应手变动](original_changes.csv) 逐条对照原有 3,216 条边，列出其中 '+fmt(oldChanges)+' 条黑招改动、手数不同或未通过的记录。另见[各父节点覆盖](parents.csv)。',
 '',
 '## 判断依据',
 '',
 '非终局要在实际落黑后由白行棋，Rapfi 最终负杀分、主变化首着、实际返回的白招和胜负奇偶必须匹配。若黑棋当手成五，则要求落黑前 Rapfi 最终报 +M1 且首着匹配，由程序另验成五。空着试算和本地算杀只作选招提示。最终总手数必须同时满足父限和 33 手。多个合格结果取已查到的较短者，未做全局最短性证明。',
 '',
 '累计读取 '+fmt(calls)+' 次本轮查询，逐局耗时相加 '+(sec/1000).toFixed(1)+' 秒。并行累计时间不等于实际经过时间。另复用了已按完整局面核对的 [v74 原局面引擎记录](../check/results.csv)。',
 '',
 '本轮共排除 '+fmt(loss.size)+' 组报白杀的任务和黑招组合。筛选还检查了白方立即成五和三手强胜。Rapfi 报杀没有替代 VCT 全分支回放。要证明 H8 必胜，仍需消除必要缺口并递归核对全部后续。',
 '',
 '[补白棋谱](../wl_v74_h8_33_mono_fast_few_sym_same_fill.csv) · [证据索引](evidence.csv) · [格式与程序说明](../../../oldversion/v84/README.md)'
];
fs.writeFileSync(dir+'README.md',lines84.join('\n')+'\n');
