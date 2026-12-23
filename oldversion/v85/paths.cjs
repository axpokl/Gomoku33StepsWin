'use strict';
const fs=require('fs'),ok=require('assert/strict'),dir='map/v85/',v='map/v85/wl_v74_fix_h8_33_mono_fast_few';
function read(f){return fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(s=>s.split(','))}
const base=read(v+'_sym_same'),paths=read(v+'_paths');
ok.equal(base.length,6554);
function point(s){ok.match(s,/^[a-o]([1-9]|1[0-5])$/);return s.charCodeAt(0)-97+15*(+s.slice(1)-1)}
function sign(b,w){return [b,w].map(c=>c.slice().sort((x,y)=>x-y).join('.')).join('/')}
function rot(p,t){let x=p%15,y=Math.floor(p/15);if(t&1)[x,y]=[y,x];return (t&2?14-x:x)+15*(t&4?14-y:y)}
function coord(i){return String.fromCharCode(97+i%15)+(Math.floor(i/15)+1)}
const index=new Map();
for(const r of paths){if(!index.has(r[1]))index.set(r[1],[]);index.get(r[1]).push(r[2].split(' ').map(point))}
function path(r){
 const bb=[3,4].map(i=>(r[i].match(/[a-o]\d+/g)||[]).map(point));
 const key=sign(...bb);
 for(const p of index.get(r[1])||[])for(let t=0;t<8;t++){
  const m=p.map(z=>rot(z,t));
  if(sign(m.filter((_,i)=>!(i%2)),m.filter((_,i)=>i%2))===key){
   ok.equal(m.length,+r[2]);ok.equal(new Set(m).size,m.length);ok.equal(m[0],112);
   return m.map(coord).join(' ').toUpperCase()
  }
 }
 throw Error('No H8 path for '+r[0])
}
const all=base.map((r,i)=>{ok.equal(+r[0],i);return {id:i,ply:+r[2],cap:+r[6],type:+r[7]?'父节点':'叶子',path:path(r),a:[],v:[]}});
fs.writeFileSync(dir+'paths.csv','id,source,type,path\n'+all.map((u,i)=>[i,base[i][1],u.type,u.path].join(',')).join('\n')+'\n');

const prior=read("map/v74/wl_v74_h8_33_mono_fast_few_sym_same"),ids=new Map(prior.map(r=>[r[1],r[0]]));
const fresh=base.filter(r=>!ids.has(r[1]));ok.equal(fresh.length,4230);
fs.writeFileSync(dir+'new_ids.txt',fresh.map(r=>r[0]).join('\n')+'\n');
fs.writeFileSync(dir+'id_map.csv','source,old_id,new_id,change\n'+base.map(r=>[r[1],ids.get(r[1])??'',r[0],ids.has(r[1])?'retained':'added'].join(',')).concat(prior.filter(r=>!index.has(r[1])).map(r=>[r[1],r[0],'','removed'].join(','))).join('\n')+'\n');
