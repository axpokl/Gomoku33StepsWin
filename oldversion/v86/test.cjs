'use strict';
const fs=require('fs'),ok=require('assert/strict'),dir='map/v86/',stem=dir+'wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi';
const csv=f=>fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(s=>s.split(','));
const r=csv(stem),old=csv(dir+'source/wl_v74_fix2_h8_33_mono_fast_few_sym_same'),m=csv(stem+'_moves'),ns=csv(dir+'node_status'),buf=fs.readFileSync(stem+'.tree');
const point=s=>s.charCodeAt(0)-97+15*(+s.slice(1)-1);
function rot(m,t){let x=m%15,y=Math.floor(m/15);if(t&1)[x,y]=[y,x];return (t&2?14-x:x)+15*(t&4?14-y:y)}
const stones=s=>(s.match(/[a-o]\d+/g)||[]).map(point);
const sign=(b,w,t)=>[b,w].map(a=>a.map(x=>rot(x,t)).sort((a,b)=>a-b).join('.')).join('/');
const boards=r.map(row=>[stones(row[3]),stones(row[4])]);
const pairs=new Map(m.map(e=>[e[0]+'.'+e[4],e]));ok.equal(pairs.size,m.length);
const links=r.map(()=>[]);let off=16,leaves=0,edges=0;
ok.deepEqual([0,4,8,12].map(j=>buf.readInt32LE(j)),[0x6401,2,6554,7173]);
for(const [i,v] of r.entries()){
 const [b,w]=boards[i],d=+v[6],ply=+v[2],n=+v[7],occ=new Set([...b,...w]);
 ok.equal(i,+v[0]);ok.equal(+v[5],d-ply-30000);ok(d>ply&&d<=33&&d%2===1);
 ok.equal(occ.size,ply);ok.equal(b.length,w.length+1);
 for(const j of [0,1,2,3,4,7,8,9])ok.equal(v[j],old[i][j]);
 ok.equal(buf.readInt32LE(off+4),+v[1]);ok.equal(buf.readInt32LE(off+8),+v[5]);ok.equal(buf.readInt32LE(off+12),ply);
 ok.equal(buf[off+81],n);ok(buf[off+80]<8);
 const board=Buffer.alloc(64);for(const [c,a] of [b,w].entries())for(const p of a)board[32*c+(p>>3)]|=1<<(p&7);
 ok(board.equals(buf.subarray(off+16,off+80)));off+=82;
 const seen=new Set;
 for(const cell of v[9]?v[9].split(' | '):[]){
  const [s,rest]=cell.split('='),[z,j,t]=rest.split(':'),x=point(z),y=point(s),q=r[j];
  ok(!occ.has(x)&&!occ.has(y)&&x!==y&&!seen.has(x));seen.add(x);
  ok.equal(+q[2],ply+2);ok(+q[6]<=d);
  ok.equal(sign([...b,y],[...w,x],+t),sign(...boards[j],0));
  ok.deepEqual([buf[off],buf[off+1],buf[off+2],buf.readInt32LE(off+3)],[x,y,+t,+j]);off+=7;
  const e=pairs.get(i+'.'+z);ok.equal(e[7],s);ok.equal(e[10],j);ok.equal(+e[3],d);ok.equal(e[6],q[6]);ok.equal(e[9],q[6]);
  links[i].push(+j);edges++;
 }
 ok.equal(seen.size,n);if(!n)leaves++;
 const st=ns[i];ok.equal(+st[8],d);ok.equal(d,Math.max(i?+st[6]:33,...links[i].map(j=>+r[j][6])));
}
ok.equal(buf.length,off);ok.equal(edges,m.length);
const seen=new Set;function visit(i){if(seen.has(i))return;seen.add(i);for(const j of links[i])visit(j)}visit(0);
ok.equal(seen.size,6554);ok.equal(leaves,5788);ok.equal(+r[0][6],33);
for(const [i,w,b,k,id] of [[424,'g7','i8',433,30621],[1080,'e5','g9',1132,31391]]){
 const e=pairs.get(i+'.'+w);ok.equal(e[7],b);ok.equal(+e[10],k);ok.equal(+r[k][1],id);ok(+r[k][6]<+r[i][6]);
}
ok(!r.some(x=>[29784,28881,30490,2211,30603,30607].includes(+x[1])));
console.log('v86 CSV/TREE replay PASS', {nodes:seen.size,edges,leaves,parentIncreases:0});
