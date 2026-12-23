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

const oldBoardRows=read('map/v85/wl_v74_fix_h8_33_mono_fast_few_sym_same.csv');
const boards=oldBoardRows.map(r=>[3,4].map(i=>(r[i].match(/[a-o]\d+/g)||[]).map(point)));
const moves85=new Uint16Array(1245270);
each('map/v85/evidence.csv',r=>{moves85[+r[0]]=+r[1]+1});
let known=0;
each('map/v85/candidates.csv',r=>{
 const [z,i,w,t]=r.map(Number),m=moves85[z]-1;
 if(m<0)return;
 const [b,a]=boards[i],k=index.get(repr(b,[...a,w],t));
 if(!k||fixed[k])return;
 ok(!occupied(k,m));hint[k]=m+1;known++
});
const fd=fs.openSync(dir+'hints.csv','w');let out='task,parent,white,cap,point,fixed_child\n';
for(let k=1;k<=size;k++){
 const j=tag[k];out+=[k,Math.floor(j/225),j%225,limit[k],(fixed[k]||hint[k]||256)-1,fixedId[k]].join(',')+'\n';
 if(out.length>131072){fs.writeFileSync(fd,out);out=''}
}
fs.writeFileSync(fd,out);fs.closeSync(fd);
console.log({all,n,edges,known,adjusted});