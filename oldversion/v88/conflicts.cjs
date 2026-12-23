const fs=require('fs'),ok=require('assert/strict');
const read=f=>fs.readFileSync('map/'+f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(l=>l.split(','));
const v=read('v87/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi_fill'),paths=read('v86/paths'),gaps=read('v88/pending');
const point=s=>s.toLowerCase().charCodeAt(0)-97+15*(+s.slice(1)-1),coord=i=>String.fromCharCode(97+i%15)+(Math.floor(i/15)+1);
const R=Array.from({length:8},(_,t)=>Array.from({length:225},(_,p)=>{let x=p%15,y=Math.floor(p/15);if(t&1)[x,y]=[y,x];return (t&2?14-x:x)+15*(t&4?14-y:y)}));
function move(r,w){
 let key=coord(w);
 for(let cell of r[10].split(' | ')){let [d,a]=cell.split('=');if(a.split(' ').includes(key))return [r[9],+d]}
 for(let cell of r[11].split(' ')){let [p,m,d]=cell.split(':');if(p===key)return [m,+d]}
 throw Error(key)
}
let by=new Map(),tim=new Map();for(let a of gaps)tim.set(a[2],Math.min(+a[4],tim.get(a[2])||33));
for(const r of v){
 const key=(r[3].match(/[a-o]\d+/g)||[]).map(point).sort().join('.');
 if(!by.has(key))by.set(key,[]);
 by.get(key).push([+r[0],(r[4].match(/[a-o]\d+/g)||[]).map(point)]);
}
const tr=read('v88/trial'),routes=read('v88/routes'),views=new Map(routes.map(r=>[r[6].toLowerCase(),+r[3]])),prior=new Map(),lineMap=new Map();
for(const [ix,a] of tr.entries()){
 const [k,m,p,c,bd,ev,d,play,first]=a;
 if(+m===255||!+d)continue;
 ok(/^[-]M\d+$/.test(ev)&&+p+Number(ev.slice(2))===+d&&+d<=+c&&+d%2&&play===first);
 prior.set(k,[+m,+d,+c,ix+2,+play,+p]);
}
let alt=[],locked=new Set(),unclear=new Set(),out=[],count=0;
for(const r of gaps){
 let [parent,leaf,k,path,cap,m,,,]=r;
 if(!m){unclear.add(k);continue;}
 locked.add(k);
 let tOld=null,best=null,low=99;
 const seq=path.split(' ').map(point),b=seq.filter((_,j)=>!(j%2)),w=seq.filter((_,j)=>j%2);
 for(const t of R){
  const B=b.map(p=>t[p]).sort().join('.'),W=w.map(p=>t[p]);
  for(const [id,y] of by.get(B)||[]){
   if(y.length!==W.length-1||!y.every(x=>W.includes(x)))continue;
   const z=W.find(x=>!y.includes(x)),[a,d]=move(v[id],z);
   if(point(a)!==t[point(m)])continue;
   if(d<low){low=d;tOld=t;best=[id,paths[id][3]+' '+coord(z)+' '+a,d,d-tim.get(k)];}
  }
 }
 ok(best);ok(low>tim.get(k));if(prior.has(k)){
  const [m1,d,c,row,response,ply]=prior.get(k);ok(c===tim.get(k)&&ply===seq.length+1);
  const o=views.get(path.slice(0,path.lastIndexOf(' ')).toLowerCase());ok(o!==undefined);
  let frame=null,min=null;
  for(const t of R){
   let z=Buffer.alloc(64);
   seq.forEach((p,j)=>{let x=t[R[o][p]];z[32*(j%2)+(x>>3)]|=1<<(x&7)});
   if(min===null||Buffer.compare(z,min)<0){frame=t;min=z}
  }
  const mv=R[o].indexOf(frame.indexOf(m1)),w1=R[o].indexOf(frame.indexOf(response));ok(!seq.includes(mv)&&!seq.includes(w1)&&mv!==w1);
  const altMove=coord(mv),oldMove=coord(tOld[mv]);
  if(altMove!==m)alt.push([parent,leaf,k,path,m,altMove,d,c,best[0],oldMove,row]);
 }
 out.push([parent,leaf,k,path+' '+m,cap,tim.get(k),...best]);
}
console.log({locked:locked.size,free:unclear.size,paths:out.length});console.log('alternate',alt.length,new Set(alt.map(r=>r[2])).size);console.log(alt.slice(0,2));
if(!process.argv.includes('preview'))fs.writeFileSync('map/v88/alternatives.csv','\uFEFF扩展编号,叶编号,任务,新路径到白招,原黑招,另选黑招,试算总手数,限手,旧编号,旧方向另选黑招,trial文件行号\r\n'+alt.map(a=>a.join(',')+'\r\n').join(''));if(!process.argv.includes('preview'))fs.writeFileSync('map/v88/conflicts.csv','\uFEFF扩展编号,叶编号,任务,新路径,新路径上限,同型最严上限,v87编号,旧路径及固定黑招,v87已验证上限,与最严上限相差手数\r\n'+out.map(a=>a.join(',')+'\r\n').join(''));
