'use strict';
const fs=require('fs'),check=require('assert/strict');
const file=f=>fs.existsSync(f)?f:'history/rejected_v82/'+f.slice(4)+'.rejected';
const load=f=>fs.readFileSync(file(f+'.csv'),'utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));

const xy=v=>String.fromCharCode(97+v%15)+(1+Math.floor(v/15));
function point(s){const q=s.charCodeAt(0)-97+15*(Number(s.slice(1))-1);check(q>=0&&q<225&&xy(q)===s);return q}


const lines=[];
for(let y=0;y<15;y++)for(let x=0;x<15;x++)for(let [dx,dy] of [[1,0],[0,1],[1,1],[1,-1]]){
 if(x+dx*4>14||y+dy*4>14||y+dy*4<0)continue;
 lines.push([0,1,2,3,4].map(z=>x+z*dx+15*(y+dy*z)));
}
check.equal(lines.length,572);
function forced(m){
 check(new Set(m).size===m.length);const b=new Uint8Array(225);m.forEach((p,i)=>b[p]=1+(i%2));
 let instant;const block=new Set(),threat=new Map();
 for(const l of lines){
  let black=0,white=0,u=-1,v=-1;
  for(const p of l)if(b[p]===1)black++;else if(b[p]===2)white++;else{v=u;u=p}
  if(black===5||white===5)return null;
  if(white===4&&!black)instant=xy(u);
  if(black===4&&!white)block.add(u);
  if(white===3&&!black)for(const [k,z] of [[u,v],[v,u]]){
    if(!threat.has(k))threat.set(k,new Set());threat.get(k).add(z);
  }
 }
 if(instant)return [instant,"",""];
 for(const [k,ends] of threat)if(ends.size>=2&&(!block.size||block.size===1&&block.has(k)))return [xy(k),...[...ends].slice(0,2).map(xy)];
 return null
}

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
const hits=Array.from({length:225},()=>[]),cnt=new Uint8Array(572);
lines.forEach((l,i)=>l.forEach(p=>hits[p].push(i)));
// A white win within three plies needs a four or two unblocked
// five-cell segments with at least three whites each.
function quick(m){
 cnt.fill(0);
 for(let i=0;i<m.length;i+=2)for(const j of hits[m[i]])cnt[j]=8;
 let n=0;
 for(let i=1;i<m.length;i+=2)for(const j of hits[m[i]]){
  const t=++cnt[j];if(t===4||(t===3&&++n===2))return forced(m);
 }
}
const report=[],summary={};
function test(stage,id,m,status=''){
 const h=quick(m),q=summary[stage]??={total:0,white:0};q.total++;
 if(h){q.white++;report.push([stage,id,m.filter((_,i)=>i%2===0).map(xy).join(' '),m.filter((_,i)=>i%2===1).map(xy).join(' '),status,...h]);}
}
const taken=new Map();
function mark(r){let x=taken.get(r[1]);if(!x)taken.set(r[1],x=new Set());x.add(point(r[2]))}
const v='map/wl_v74_h8_33_mono_fast_few_sym_same',a=v+'_v75',bb=load(v).map(fromCsv),p=new Map();
bb.forEach((m,i)=>test('v74',i,m));
each(a+'_fill',r=>{
 mark(r);const m=[...bb[+r[1]],point(r[2]),point(r[3])];
 if(r[7]==='EXPAND')p.set(r[0],m);
 test('v75_fill',r[0],m,r[7])
});
each(a+'_fill_e1',r=>mark(r)||test('v75_e1',r[0],[...p.get(r[1]),point(r[2]),point(r[3])],r[6]));


function omitted(stage,r,m,b,n){
 const x=taken.get(r[0])||new Set();let num=0;
 for(let w=0;w<225;w++)if(!m.includes(w)&&!x.has(w)){
  const k=point(b);check(!m.includes(k)&&w!==k);num++;
  test(stage,r[0]+'/'+xy(w),[...m,w,k],'DEFAULT');
 }
 check.equal(num,+n)
}
each(a,r=>omitted('fillDefault',r,bb[+r[0]],r[7],r[10]));
each(a+'_fill',r=>{if(p.has(r[0]))omitted('e1Default',r,p.get(r[0]),r[11],r[14])});
console.log(summary);
const ids=new Set(report.filter(r=>r[0]==='v75_e1').map(r=>r[1]));
const c=load('map/h8_v82_trace').filter(r=>r[2]==='WHITE_3');
check.equal(c.length,86);for(const r of c)check(ids.has(r[8]));
check.equal(report.length,285);check(report.every(r=>r[4]==='99'));
const old='map/wl_h8_blackleaf_fast_few_sym_same',plus=[],e1=[];
each(old+'_plus2',r=>{let m=fromCsv(r);plus[+r[0]]=m;test(+r[0]<4790?'v65':'plus2',r[0],m)});
each(old+'_plus2_plus2',r=>{
 const b=plus[+r[0]],exc=new Map(r[5].split(' ').filter(Boolean).map(x=>x.split('=')));let id=+r[1];
 for(let w=0;w<225;w++)if(!b.includes(w))test('plus2_plus2',id++,[...b,w,point(exc.get(xy(w))||r[3])]);
});
const o=load(old+'_v73').map(fromCsv);
each(old+'_v73_e1',r=>{let m=[...o[+r[2]],point(r[3]),point(r[4])];e1[+r[0]]=m;test('v73_e1',r[0],m,r[9])});
each(old+'_v73_e1_e2',r=>test('v73_e2',r[0],[...e1[+r[2]],point(r[3]),point(r[4])],r[9]));
console.log(summary);
check.equal(report.length,326);
fs.writeFileSync('map/h8_v82_white.csv','\uFEFFstage,id,black_set,white_set,old_status_or_bound,white_move,end1,end2\n'+report.map(x=>x.join(',')).join('\n')+'\n');
