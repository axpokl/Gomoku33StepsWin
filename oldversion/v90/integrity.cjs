const fs=require('node:fs'),readline=require('node:readline'),assert=require('node:assert/strict');
const dir='map/v90/variant/';
const read=f=>fs.readFileSync(f,'utf8').trimEnd().split(/\r?\n/).slice(1).map(x=>x.split(','));
const point=s=>{assert(/^[a-o](?:[1-9]|1[0-5])$/.test(s),s);return s.charCodeAt(0)-97+15*(Number(s.slice(1))-1)};
const stones=s=>(s.match(/[a-o]\d+/g)||[]).map(point);
const rot=Array.from({length:8},(_,t)=>Array.from({length:225},(_,m)=>{let x=m%15,y=Math.floor(m/15);if(t&1)[x,y]=[y,x];return (t&2?14-x:x)+15*(t&4?14-y:y)}));
const id=(layer,parent)=>layer+':'+parent,positions=new Map(),links=new Map(),replaced=new Map();
for(const [layer,parent,ply,cap,max,b,w,def] of read(dir+'positions.csv')){
 let B=stones(b),W=stones(w),key=id(layer,parent),d=point(def);
 assert(!positions.has(key));assert(B.length===W.length+1&&B.length+W.length===+ply&&new Set([...B,...W]).size===+ply&&+max<=+cap&&+cap<=33);
 positions.set(key,{B,W,ply:+ply,cap:+cap,max:+max,def:d,seen:false});
}
for(const [layer,parent,newParent,t] of read(dir+'replaced_parents.csv')){
 const key=id(layer,parent),child=id(2,newParent);assert(!positions.has(key)&&positions.has(child)&&!replaced.has(key));replaced.set(key,child);
}
let totalLinks=0,defaultLinks=0;
const defaultIncoming=new Set();
for(const [layer,parent,w,m,toLayer,child,t,d] of read(dir+'links.csv')){
 const key=id(layer,parent),dest=id(toLayer,child),p=positions.get(key),q=positions.get(dest),a=point(w),b=point(m);assert(p&&q&&q.ply===p.ply+2&&q.max<=+d&&+d<=p.cap);
 if(!links.has(key))links.set(key,new Map());
 const group=links.get(key);assert(!group.has(a));
 group.set(a,{m:b,child:dest,t:+t,d:+d,seen:false});totalLinks++;
 if(b===p.def){defaultLinks++;defaultIncoming.add(dest)}
}
const oldBase=read('map/v88/variant/wl_v87_reselected.csv');
let edges=0,checkedLinks=0,rows=0,explicit=0;
function verify(row,layer){
 const r=row.split(','),key=id(layer,r[0]),p=positions.get(key);if(layer===0){assert.equal(r[12],oldBase[+r[0]][12]);explicit+=r[12]?r[12].split(' ').length:0}
 if(!p){assert(layer!==2&&replaced.has(key),key);return}
 assert(!p.seen);p.seen=true;rows++;
 const occ=new Uint8Array(225);for(const m of p.B)occ[m]=1;for(const m of p.W)occ[m]=2;
 const seen=new Uint8Array(225);let n=0,mx=0,defaultCount=0;
 const def=point(layer===0?r[9]:layer===1?r[5]:r[6]);assert.equal(def,p.def);
 function add(w,m,d,kind,usingDefault){
  const a=point(w),b=point(m),v=+d;assert(!seen[a]&&!occ[a]&&!occ[b]&&a!==b&&v>=p.ply+2&&v<=p.cap&&v%2===1);
  if(layer===2)assert(+kind>=1&&+kind<=5);
  assert.equal(b===def,usingDefault);seen[a]=1;n++;if(usingDefault)defaultCount++;mx=Math.max(mx,v);
  const link=links.get(key)?.get(a);if(!link)return;
  assert(!link.seen&&link.m===b&&link.d===v);link.seen=true;checkedLinks++;
  const q=positions.get(link.child),t=rot[link.t];assert(t);
  assert.deepEqual([...p.B,b].map(m=>t[m]).sort((a,b)=>a-b),q.B.slice().sort((a,b)=>a-b));
  assert.deepEqual([...p.W,a].map(m=>t[m]).sort((a,b)=>a-b),q.W.slice().sort((a,b)=>a-b));
 }
 if(layer===0){
  assert.equal(+r[2],p.ply);assert.equal(+r[5],p.cap);
  for(const g of r[10].split(' | ')){const [d,points]=g.split('=');for(const w of points.split(' '))add(w,r[9],d,0,true)}
  if(r[11])for(const v of r[11].split(' ')){const [w,m,d]=v.split(':');add(w,m,d,0,false)}
 }else if(layer===1){
  assert.equal(+r[2],p.cap);assert.equal(+r[3],p.max);
  for(const v of r[6].split(' ')){const [w,d]=v.split(':');add(w,r[5],d,0,true)}
  if(r[7])for(const v of r[7].split(' ')){const [w,m,d]=v.split(':');add(w,m,d,0,false)}
 }else{
  assert.equal(+r[2],p.ply);assert.equal(+r[3],p.cap);assert.equal(+r[4],p.max);
  for(const v of r[7].split(' ')){const [w,d,k]=v.split(':');add(w,r[6],d,k,true)}
  if(r[8])for(const v of r[8].split(' ')){const [w,m,d,k]=v.split(':');add(w,m,d,k,false)}
 }
 assert(n===225-p.ply&&mx===p.max&&defaultCount>0);
 for(let a=0;a<225;a++)assert.equal(!!seen[a],!occ[a]);edges+=n;
}
async function scan(file,layer){
 const rl=readline.createInterface({input:fs.createReadStream(file),crlfDelay:Infinity});let first=true;
 for await(const row of rl){if(first){first=false;continue}verify(row,layer)}
}
(async()=>{
 await scan(dir+'wl_v88_reselected_v90_base.csv',0);
 await scan(dir+'wl_v88_reselected_v90_first.csv',1);
 for(const file of fs.readdirSync(dir).filter(x=>/^wl_v88_reselected_v90_second_\d+\.csv$/.test(x)).sort())await scan(dir+file,2);
 assert.equal(rows,positions.size);assert.equal(explicit,7173);assert.equal(checkedLinks,totalLinks);
 for(const p of positions.values())assert(p.seen);
 for(const m of links.values())for(const link of m.values())assert(link.seen);
 const visited=new Set(['0:0']),queue=['0:0'];for(let i=0;i<queue.length;i++)for(const l of links.get(queue[i])?.values()||[]){if(!visited.has(l.child)){visited.add(l.child);queue.push(l.child)}}
 assert.equal(visited.size,positions.size);
 const leaf=read(dir+'leaf_summary.csv')[0].map(Number);assert.equal(edges-totalLinks,leaf[1]);assert.equal(totalLinks,leaf[13]+leaf[14]);
 let triple=0;for(const [key,m] of links)if(defaultIncoming.has(key))for(const l of m.values())if(l.m===positions.get(key).def)triple++;
 const a={activeParents:rows,allWhite:edges,internalLinks:totalLinks,leafPaths:edges-totalLinks,explicit,defaultLinks,tripleDefaultLinks:triple,replaced:replaced.size};
 fs.writeFileSync(dir+'integrity.csv',Object.keys(a).join(',')+'\r\n'+Object.values(a).join(',')+'\r\n');
 console.log(a)
})().catch(e=>{console.error(e);process.exit(1)});
