'use strict';
const fs=require('fs'),check=require('assert/strict');
const file=f=>fs.existsSync(f)?f:'history/rejected_v82/'+f.slice(4)+'.rejected';
const load=f=>fs.readFileSync(file(f+'.csv'),'utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));

const xy=v=>String.fromCharCode(97+v%15)+(1+Math.floor(v/15));
function point(s){const q=s.charCodeAt(0)-97+15*(Number(s.slice(1))-1);check(q>=0&&q<225&&xy(q)===s);return q}
const rotations=Array.from({length:8},(_,t)=>Array.from({length:225},(_,i)=>{
 let x=t&1?Math.floor(i/15):i%15,y=t&1?i%15:Math.floor(i/15);
 return (t&2?14-x:x)+15*(t&4?14-y:y)
}));

const fromCsv=r=>{
 const b=(r[3].match(/[a-o]\d+/g)||[]).map(point),w=(r[4].match(/[a-o]\d+/g)||[]).map(point);
 return b.flatMap((x,i)=>i<w.length?[x,w[i]]:[x]);
}

function each(f,fn){
 const data=fs.readFileSync(file(f+'.csv'),'ascii');
 for(let i=data.indexOf('\n')+1;i<data.length;){
  let j=data.indexOf('\n',i);if(j<0)j=data.length;
  const r=data.slice(i,j).trimEnd().split(',');i=j+1;
  if(r.length>1&&fn(r))return;
 }
}

const v='map/wl_v74_h8_33_mono_fast_few_sym_same',a=v+'_v75',orig=load(v),base73='map/wl_h8_blackleaf_fast_few_sym_same_v73',old=load(base73);
const q=load('map/h8_v82_white').filter(x=>x[0]==='v75_e1'),bad=new Map(q.map(x=>[x[1],x]));
const fi=new Map(load(a+'_fill').map(r=>[r[0],r])),cases=new Map(),second=new Map(load(a+'_fill_e1_rapfi').map(r=>[r.slice(0,4).join('/'),r]));
const final=new Set(load('map/h8_v82_trace').filter(r=>r[2]==='WHITE_3').map(r=>r[8]));
const ids=new Map(old.map(r=>[r[1],r[0]])),hints=new Map(),byParent=new Map();
const sig=m=>m.map((p,i)=>p+(i%2)*225).sort((a,b)=>a-b).join('.');
each(a+'_fill_e1',r=>{
 if(!bad.has(r[0]))return;
 const f=fi.get(r[1]),b=orig[+f[1]],id=ids.get(b[1]),hint=second.get([...f.slice(1,4),r[2]].join('/'));
 const out=[r[0],r[1],b[0],b[1],f[2],f[3],r[2],r[3],f[16],hint?hint[5]:'NONE',+final.has(r[0]),'','','',''];
 cases.set(r[0],out);if(!id)return;
 const s=sig(fromCsv(b));
 for(const t of rotations)if(sig(fromCsv(old[+id]).map(p=>t[p]))===s){
  let k=[id,...[f[2],f[3]].map(x=>xy(t.indexOf(point(x))))].join('/');
  if(!byParent.has(k))byParent.set(k,[]);
  byParent.get(k).push({out,t});
 }
});
each(base73+'_e1',r=>{
 const found=byParent.get([r[2],r[3],r[4]].join('/'));
 if(found)hints.set(r[0],found);
});
each(base73+'_e1_e2',r=>{
 const found=hints.get(r[2]);if(!found)return;
 for(const {out,t} of found){
  if(xy(t[point(r[3])])!==out[6]||xy(t[point(r[4])])!==out[7])continue;
  out[11]=r[2];out[12]=r[0];out[13]=r[9];out[14]=rotations.indexOf(t);
 }
});
const rows=[...cases.values()];check.equal(rows.length,285);check.equal(final.size,86);
for(const x of [rows,rows.filter(r=>r[10])])console.log({total:x.length,v73:x.filter(r=>r[12]).length,ai:x.filter(r=>r[9]!=='NONE').length,skipped:x.filter(r=>+r[8]>2).length,v73proved:x.filter(r=>+r[13]>0).length});
console.log(cases.get('68382'));
fs.writeFileSync('map/h8_v82_origins.csv','\uFEFFv75_id,parent_id,v74_id,raw_id,white1,black1,white2,black2,parent_missing_after,ai_log,seen_v81,v73_e1,v73_e2,v73_bound,transform\n'+rows.map(x=>x.join(',')).join('\n')+'\n');
