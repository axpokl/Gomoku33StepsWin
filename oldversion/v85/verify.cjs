const fs=require('fs'),ok=require('assert/strict'),dir='map/v85/';
const read=f=>fs.readFileSync(f,'utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const raw=read('map/v85/wl_v74_fix_h8_33_mono_fast_few_sym_same.csv'),res=read('map/v85/paths.csv');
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

const size=1245269,book='map/v85/wl_v74_fix_h8_33_mono_fast_few_sym_same_fill.csv';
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
ok.equal(n,size);ok.equal(all,1402772);ok.equal(white,0);ok.equal(edges,7169);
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
const cached=require('./previous.cjs')();
const banned=new Map(),force=new Map(),forcedCap=new Map(),prev=data();
for(const id of [30490,2211,30603,30607]){
 ok(!raw.some(r=>+r[1]===id));
 const [b,w]=cached.rawboard[cached.raw.findIndex(r=>+r[1]===id)];
 for(const m of b)if(m!==112){
  const a=b.filter(v=>v!==m);
  for(let t=0;t<8;t++){
   const k=index.get(repr(a,w,t));if(!k)continue;
   if(!banned.has(k))banned.set(k,new Set());
   banned.get(k).add(rot[t][m])
  }
 }
}
for(const [i,s,z,to] of [[0,'h7','g7',2207],[1080,'h9','g9',31432]]){
 const j=225*i+point(s),k=uid[j],m=rot[view[j]][point(z)];
 ok(k&&!banned.get(k)?.has(m));ok.equal(+raw[refs[i].get(point(s))[1]][1],to);
 ok.equal(hint[k],m);force.set(k,m);forcedCap.set(k,31);limit[k]=31;
 console.log('fixed',i,s,z,k,m)
}
const invalid=(k,m)=>banned.get(k)?.has(m)||force.has(k)&&force.get(k)!==m;
const planning=process.argv.includes('plan');
let lines85='task,old_task,move,total,forced,limit,forbidden1,forbidden2,forbidden3,forbidden4\n',count85=0;
const carry=[];
for(const [key85,k] of index){
 const z=cached.index.get(key85),arr=Array.from(banned.get(k)||[]);
 ok(arr.length<=4);while(arr.length<4)arr.push(255);
 let id=0,m=255,d=0;
 if(z&&cached.best[z]&&!force.has(k)&&!invalid(k,cached.pick[z])){
   id=z;m=cached.pick[z];d=cached.best[z];ok(!occupied(k,m));
   carry.push([k,m,d,1e9+id]);count85++;
 }
 if(id||force.has(k)||banned.has(k))lines85+=[k,id,m,d,force.get(k)??255,limit[k],...arr].join(',')+'\n';
}
console.log({cache:count85,newSearch:n-count85,banned:[...banned]});
if(planning){fs.writeFileSync(dir+'plan.csv',lines85);process.exit(0)}
ok.equal(lines85,fs.readFileSync(dir+'plan.csv','ascii'));lines85=null;cached.index.clear();index.clear();
function candidate(k,m,d,line){
 if(invalid(k,m)||!d||loss.has(256*k+m))return;
 ok(d%2===1&&d<=33&&d>ply[k]&&m>=0&&m<225&&!occupied(k,m));
 if(!best[k]||d<best[k]||(d===best[k]&&m===hint[k]&&pick[k]!==m)){
  pick[k]=m;best[k]=d;at[k]=line
 }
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
for(const [file,offset] of [['repeat',2e8],['repeat_deep',3e8],['focus',4e8],['focus_deep',4.5e8]])if(fs.existsSync(dir+file+'.csv'))logs(dir+file+'.csv',preview,offset);
for(const a of carry){tries[a[0]]++;candidate(...a)}
const localIds=read(dir+'id_map.csv').filter(r=>r[3]==='added').map(r=>+r[2]);
const fromBase=new Map(),baseLoss=new Set(),attempt=new Set();
for(const name of ['rapfi','deep'])if(fs.existsSync(dir+name+'.csv'))each(dir+name+'.csv',(r,line)=>{
 const i=+r[0],d=+r[7],z=raw[i];
 ok.equal(r.length,13);ok.equal(r[3],z[3]+'/'+z[4]);ok.equal(+z[2],+r[1]);ok.equal(+z[6],+r[2]);ok([+z[6],33].includes(+r[4]));
 const w=point(r[10]);ok(w>=0&&w<225&&!rawboard[i].some(c=>c.includes(w)));
 const align=r[10]===r[12].split(' ')[0].toLowerCase();ok.equal(+align,+r[11]);attempt.add(i);
 if(align&&/^\+M\d+$/.test(r[6]))baseLoss.add(i);
 if(!d)return;
 ok.equal(r[6],'-M'+(d-r[1]));ok(align&&d%2&&d>+z[2]&&d<=+r[4]&&d<=33);
 if(!fromBase.has(i)||d<fromBase.get(i).d)fromBase.set(i,{d,line:(name==='deep'?6e8:5e8)+line});
},preview);
if(!preview)for(const i of localIds)ok(attempt.has(i));
for(const i of baseLoss)fromBase.delete(i);
for(const [i,group] of refs.entries())for(const [w,[m,to]] of group){
 const j=i*225+w,k=uid[j],move=rot[view[j]][m];
 if(baseLoss.has(to)){loss.add(256*k+move);if(pick[k]===move)best[k]=0}
 const row=fromBase.get(to);if(row)candidate(k,move,row.d,row.line);
}
for(const [i,s,z,to,log] of [[0,'h7','g7',1977,'g7_deep'],[1080,'h9','g9',1651,'g9']]){
 const j=i*225+point(s),k=uid[j],m=rot[view[j]][point(z)];
 ok.equal(force.get(k),m);
 const b=fs.readFileSync(dir+log+'.log','utf8').replace(/\r/g,'');
 ok(b.includes('POSITION ply='+raw[to][2]+' turn=white target=31'));
 const hit=b.match(/FINAL depth=\d+ ev=-M(\d+) move=([a-o]\d+) black_total=(\d+) ms=\d+\nBEST total=(\d+) white_move=([a-o]\d+) pv=([A-O]\d+).*\nHIT target=31 best_total=(\d+)/);
 if(hit){
  const d=+hit[3];ok.equal(+raw[to][2]+Number(hit[1]),d);ok.equal(+hit[4],d);ok.equal(+hit[7],d);
  ok.equal(hit[5],hit[2]);ok.equal(hit[2],hit[6].toLowerCase());ok(!rawboard[to].some(x=>x.includes(point(hit[2]))));ok(d<=31);
  candidate(k,m,d,7e8+to);if(!baseLoss.has(to)&&(!fromBase.has(to)||fromBase.get(to).d>d))fromBase.set(to,{d,line:7e8+to});
 }
 console.log(log,k,best[k],pick[k],at[k]);
}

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
if(process.argv.includes("queue")){
 ok.equal(missing,0);
 const tasks=['task,parent,white,orientation,limit,total,move,spent,attempted'];
 for(let k=1;k<=n;k++){
  const j=tag[k];if(best[k]&&best[k]<=limit[k])continue;
  const i=Math.floor(j/225);
  tasks.push([k,i,j%225,view[j],limit[k],best[k],best[k]?pick[k]:255,spent[k],tries[k]].join(','))
 }
 fs.writeFileSync(dir+'requests.csv',tasks.join('\n')+'\n');
 console.log('queue',tasks.length-1)
}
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
 return line>=1e9?['v74_fill_task',line-1e9]:line>7e8?['target',line-7e8]:line>6e8?['deep',line-6e8]:line>5e8?['rapfi',line-5e8]:line>4.5e8?['focus_deep',line-4.5e8]:line>4e8?['focus',line-4e8]:line>3e8?['repeat_deep',line-3e8]:line>2e8?['repeat',line-2e8]:line>1e8?['depth',line-1e8]:['engine',line]
}
let full=0,added=0,accepted=0,lateN=0,noN=0,defN=0,oldChanges=0,oldOk=0,lower=0,skipped=0,term=0,allNew=0,whiteRisk=0;
const defArr=read(dir+'defaults.csv'),rootCounts=[],coverage=[],allowed=new Uint8Array(uid.length);
for(let i=0;i<raw.length;i++){
 const r=raw[i],limit0=+r[6],items=[],freq=new Map(),alter=new Map(),links=[];
 let a=0,l=0,lo=0,unk=0,worst=0;
 for(let w=0;w<225;w++){
  const j=i*225+w,k=uid[j];if(!k)continue;
  const d=best[k],valid=d&&d<=limit0&&d<=(forcedCap.get(k)||33),m=valid||d?inv[view[j]][pick[k]]:255,ref=refs[i].get(w);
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
   l++;lateN++;late.row(i,path,coord(w),forcedCap.get(k)||limit0,coord(m),d,d-(forcedCap.get(k)||limit0),k,evidence(at[k]).join(':'));continue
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
ok.equal(all,accepted+lateN+noN);ok.equal(allNew,all-7169);ok.equal(accepted,oldOk+added);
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
}),6554);
ok.equal(checked,accepted);
console.log({all,accepted,added,defN,full,lateN,noN,term,lower,oldOk,oldChanges,rootCounts,whiteRisk,checked});


// The same node can be reached via either branch. Do not add subtree counts.
function walk(i,live=false,set=new Set()){
 if(!set.has(i)){
  set.add(i);
  for(const [w,[m,j]] of refs[i])if(!live||allowed[i*225+w]===m+1)walk(j,live,set)
 }
 return set;
}
const g9=walk(1651),g7=walk(1977),whole=walk(0),strict=new Map();
ok.equal(whole.size,6554);ok.equal(g9.size,143);ok.equal(g7.size,4839);ok([...g9].every(i=>g7.has(i)));
for(const r of read(dir+'vct.csv')){
 const i=+r[0],d=+r[7],z=raw[i];
 ok.equal(r[3],z[3]+'/'+z[4]);ok.equal(+r[1],+z[2]);ok.equal(+r[2],+z[6]);
 if(d){ok(d>+z[2]&&d%2&&d<=+z[6]&&['VCF','VCT'].includes(r[6]));
 if(!strict.has(i)||strict.get(i)>d)strict.set(i,d)}
}
const stage=getOut(dir+'branch_summary.csv','范围,剪枝局面,其中叶子,白防数,符合,超限,未定,本层全覆盖局面,本地回放通过,其中通过的叶子');
function stats(label,set){
 const a=[...set];let z=[a.length,0,0,0,0,0,0,0,0];
 for(const i of a){
  const [w,d,u,l]=coverage[i],leaf=+raw[i][7]===0;
  z[1]+=+leaf;z[2]+=w;z[3]+=d;z[4]+=l;z[5]+=u;z[6]+=+(w===d);
  if(strict.has(i)){z[7]++;z[8]+=+leaf}
 }
 stage.row(label,...z);console.log(label,z.join(' '));return z
}
stats('G9 本点',[1651]);stats('G7 本点',[1977]);stats('G9 含后续',g9);stats('G7 含后续（含 G9 全部）',g7);
stats('本次新增',localIds);stats('全谱',whole);stats('保留原链接可从 H8 到达',walk(0,true));stage.close();
const hdr='编号,原库编号,剪枝路径,父限,直接算杀总手数,结论,证据,本地回放总手数,本层未定,本层超限';
const review=getOut(dir+'base_review.csv',hdr),pending=getOut(dir+'base_pending.csv',hdr);
for(const i of [1651,...localIds]){
 const v=fromBase.get(i),d=v?.d||0,cap=+raw[i][6];
 const row=[i,raw[i][1],res[i][3],cap,d||'',baseLoss.has(i)?'白杀需复查':!d?'未报黑杀':d>cap?'超限':'符合',v?evidence(v.line).join(':'):'',strict.get(i)||'',coverage[i][2],coverage[i][3]];
 review.row(...row);if(!d||d>cap)pending.row(...row)
}
review.close();pending.close();
const target=getOut(dir+'targets.csv','父编号,白棋路径,规定黑招,新子编号,子限,任务,实测总手数,入谱,证据');
for(const [i,w,m,to] of [[0,'g7','i7',1080],[1080,'h9','g9',1651],[0,'h7','g7',1977]]){
 const j=i*225+point(w),k=uid[j],z=allowed[j];
 if(z)ok.equal(z,point(m)+1);
 ok.equal(refs[i].get(point(w))[1],to);
 target.row(i,res[i][3]+' '+w.toUpperCase(),m,to,raw[to][6],k,best[k]||'',+!!z,...[best[k]?evidence(at[k]).join(':'):'']);
}
target.close();
console.log('base reviews',localIds.length,'within',localIds.filter(i=>fromBase.get(i)?.d<=+raw[i][6]).length,'baseLoss',[...baseLoss],'strict',strict.size);

if(!dry){
 const issue=getOut(dir+'branch_issues.csv','所属剪枝分支,父编号,原库编号,路径至白棋,白招,父限,已知总手数,状态,任务,复查证据');
 const rejected=getOut(dir+'rejected_candidates.csv','父编号,白招路径,拒绝的黑招,任务,最终采用黑招,最终总手数');
 let conflicts=0,misses=0,liveMiss=0,removed=0;
 const live=walk(0,true);
 for(let j=0;j<uid.length;j++){
  const k=uid[j];if(!k)continue;
  const i=Math.floor(j/225),w=j%225,m=allowed[j]-1;
  if(!allowed[j]){
   const d=best[k],z=d?at[k]:last[k];
   issue.row(g9.has(i)?'G9':g7.has(i)?'G7':'其他',i,raw[i][1],res[i][3]+' '+coord(w).toUpperCase(),coord(w),forcedCap.get(k)||raw[i][6],d||'',d?'超限':'未确认',k,z?evidence(z).join(':'):'');misses++;
   liveMiss+=+live.has(i);
  }else{
   const b=rot[view[j]][m];
   ok(!invalid(k,b)&&!loss.has(k*256+b));ok(best[k]<=(forcedCap.get(k)||33))
  }
  if(counters[k])for(let p=0;p<225;p++)if(loss.has(k*256+p)){
   rejected.row(i,res[i][3]+' '+coord(w).toUpperCase(),coord(inv[view[j]][p]),k,m>=0?coord(m):'',m>=0?best[k]:'');conflicts++;
  }
 }
 issue.close();rejected.close();ok.equal(misses,noN+lateN);
 const ids=read(dir+'id_map.csv');
 for(const [i,r] of [[1651,30490],[1978,2211],[2651,30603],[2660,30607]]){
  ok(ids.some(x=>+x[0]===r&&+x[1]===i&&x[2]===''&&x[3]==='removed'));
 }
 ok.equal(ids.filter(x=>x[3]==='removed').length,423);
 const f=x=>x.toLocaleString('en-US'),table=read(dir+'branch_summary.csv');
 const pendingIDs=[...new Set(read(dir+'branch_issues.csv').map(r=>Number(r[1])))];
 const report=[
 '# v85 · 两处改招与全盘补白',
 '',
 '[本轮补白谱](wl_v74_fix_h8_33_mono_fast_few_sym_same_fill.csv) · [原库重剪谱](wl_v74_fix_h8_33_mono_fast_few_sym_same.csv) · [重剪树](wl_v74_fix_h8_33_mono_fast_few_sym_same.tree) · [复核方法](../../oldversion/v85/README.md)',
 '',
 '## 改了哪两处',
 '',
 '| 路线 | 旧编号和黑招 | 新编号和黑招 | 白行时 Rapfi 最终结果 |',
 '|---|---|---|---|',
 '| H8 G7 I7 H9 | 1651 · I8 | 1651 · G9 | [−M26](g9.log)，第 31 手 |',
 '| H8 H7 | 1978 · G9 | 1977 · G7 | [−M28](g7_deep.log)，第 31 手 |',
 '',
 '白 H9 原来记录的 21 手依赖已排除的 I8（W17）。按 G9 重新计算为 31 手，上级 H8 G7 I7 的上限仍为 33 手。第二处的 G7 和 I7 是镜像，同为原库 2207，代表方向保留 G7。两处修正均按具体盘面处理。详见[改招依据](corrections.csv)和[落黑复核](targets.csv)。',
 '',
 '新谱沿用 2,324 个原库局面，移除 423 个，新增 4,230 个，共 6,554 个。旧 2651 和 2660 对应原库 30603 和 30607，已随旧路线移除，未重搜。新旧编号可能复用，请查[编号映射](id_map.csv)。旧 v74 文件只供对照和核验证据。',
 '',
 '## 按剪枝局面统计',
 '',
 '| 范围 | 局面 | 叶子 | 白防 | 达标 | 超限 | 未确认 | 白防齐全的局面 | 本地回放通过 | 其中叶子 |',
 '|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|',
 ...table.map(r=>'| '+r[0]+' | '+r.slice(1).map(x=>f(+x)).join(' | ')+' |'),
 '',
 'G9 的 143 个局面都可从 G7 一侧通过同型引用到达，两行不能相加。白防按每个剪枝局面上的真实落点计数，旋转、镜像和同型合并后是 '+f(n)+' 个计算任务。最后一行只跟随补白谱中保留的原始引用，不能据此推断新应手的后续已证。',
 '',
 '每个剪枝局面补一轮白黑。H8 后 '+rootCounts[1]+'/224 个白点有合格应手。原谱的 '+f(oldOk)+'/7,169 个白点有合格应手。按每个位置最常用的黑招压缩 '+f(defN)+' 个白防，另列 '+f(accepted-defN)+' 个例外。已从导出文件逐点还原并核对 '+f(checked)+' 个合格应手。',
 '',
 '## 复核和缺口',
 '',
 '- [缺口总表](branch_issues.csv)中有 '+f(misses)+' 个白点未入谱，其中 '+f(liveMiss)+' 个位于沿原链接仍可到达的局面。[超出原限](over_limit.csv)和[未确认](unresolved.csv)分别列出路径与证据。没有明确手数不代表白胜。',
 '- 本次 G9、G7 两条路线全白防限手复算完成。3985 的白 J10 改用 F6，落黑后 −M14，总计 27 手。其余超限点所属编号为 '+pendingIDs.join('、')+'。这些编号的原上游应手已在补白谱换招，按原链接从根不可达，但仍保留在缺口表中。',
 '- [新增局面直接复算](base_review.csv)包括新增局面及重新接入的 G9。单个局面的直接黑杀和该局面每个白点的逐一复算是两项检查。另见[直接复算未达标](base_pending.csv)。',
 '- [候选白杀隔离表](rejected_candidates.csv)只列被排除的黑招以及最终采用的应手。共 '+f(conflicts)+' 条。未将这些报白杀的黑招当作合格应手。',
 '- [实测短于父限](different.csv)、[原应手变化](original_changes.csv)、[每个局面的覆盖](parents.csv)、[逐任务证据](evidence.csv)可供逐项复查。',
 '',
 '所有手数均从 H8 起算。Rapfi 报杀与本地 VCF/VCT 回放分开。只有本地回放列来自本轮 [vct.proof](vct.proof)，全盘补白未递归证明到全部叶子，当前不能据此宣称 33 手必胜。'
 ];
 fs.writeFileSync(dir+'README.md',report.join('\n')+'\n');
 console.log({conflicts,misses,liveMiss})
}
