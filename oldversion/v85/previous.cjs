function previous(){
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
return {index,best,pick,raw,rawboard};
}
module.exports=previous;
