'use strict';
const fs=require('fs'),check=require('assert/strict');
const base='map/h8_v81_rapfi33';
const file=f=>fs.existsSync(f)?f:'history/rejected_v82/'+f.slice(4)+'.rejected';
const load=f=>fs.readFileSync(file(f+'.csv'),'utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const read=s=>load(base+'_'+s);

const xy=v=>String.fromCharCode(97+v%15)+(1+Math.floor(v/15));
function point(s){const q=s.charCodeAt(0)-97+15*(Number(s.slice(1))-1);check(q>=0&&q<225&&xy(q)===s);return q}
const rotations=Array.from({length:8},(_,t)=>Array.from({length:225},(_,i)=>{
 let x=t&1?Math.floor(i/15):i%15,y=t&1?i%15:Math.floor(i/15);
 return (t&2?14-x:x)+15*(t&4?14-y:y)
}));

const lines=[];
for(let y=0;y<15;y++)for(let x=0;x<15;x++)for(let [dx,dy] of [[1,0],[0,1],[1,1],[1,-1]]){
 if(x+dx*4>14||y+dy*4>14||y+dy*4<0)continue;
 lines.push([0,1,2,3,4].map(z=>x+z*dx+15*(y+dy*z)));
}
check.equal(lines.length,572);
function forced(m){
 check(new Set(m).size===m.length);const b=new Uint8Array(225);m.forEach((p,i)=>b[p]=1+(i%2));
 const block=new Set(),threat=new Map();
 for(const l of lines){
  let black=0,white=0,u=-1,v=-1;
  for(const p of l)if(b[p]===1)black++;else if(b[p]===2)white++;else{v=u;u=p}
  check(black<5&&white<5);
  if(white===4&&!black)return [xy(u),'',''];
  if(black===4&&!white)block.add(u);
  if(white===3&&!black)for(const [k,z] of [[u,v],[v,u]]){
    if(!threat.has(k))threat.set(k,new Set());threat.get(k).add(z);
  }
 }
 for(const [k,ends] of threat)if(ends.size>=2&&(!block.size||block.size===1&&block.has(k)))return [xy(k),...[...ends].slice(0,2).map(xy)];
 return null
}

const v='map/wl_v74_h8_33_mono_fast_few_sym_same',a=v+'_v75',o=load(v),p=load(a+'_fill'),e=load(a+'_fill_e1');
const ai1=new Map(load(a+'_rapfi').map(r=>[r.slice(0,2).join('/'),r])),ai2=new Map(load(a+'_fill_e1_rapfi').map(r=>[r.slice(0,4).join('/'),r]));
const first=new Map(p.map(r=>[r[0],r])),second=new Map(e.map(r=>[r[1]+'/'+r[2],r]));
const fromCsv=r=>{
 const b=(r[3].match(/[a-o]\d+/g)||[]).map(point),w=(r[4].match(/[a-o]\d+/g)||[]).map(point);
 return b.flatMap((x,i)=>i<w.length?[x,w[i]]:[x]);
}
const b74=o.map(fromCsv),b75=new Map();
const ex=p.filter(r=>r[7]==='EXPAND');
let fail=0,white=0,over=0;
for(const r of ex){
 const z=ai1.get(r.slice(1,3).join('/'));check(z);check.equal(z[2],r[3]);
 if(!+z[5]||+z[5]>33)fail++;if(z[3].startsWith('-M'))white++;if(+z[5]>33)over++;
 b75.set(r[0],[...b74[+r[1]],point(r[2]),point(r[3])]);
}
const iswhite=m=>forced(m)!==null;
console.log({v74:b74.filter(iswhite).length,v75:[...b75.values()].filter(iswhite).length,fail,white,over});
let ss=0,sf=0,none=0;
for(const r of e)if(+r[6]===99){
 const parent=first.get(r[1]),hint=ai2.get([...parent.slice(1,4),r[2]].join('/'));
 if(!hint)none++;else if(hint[4]===r[3]&&+hint[7]&&+hint[7]<=33)ss++;else sf++;
}
console.log({ss,sf,none});
const sig=m=>m.map((x,i)=>x+(i%2)*225).sort((a,b)=>a-b).join('.');
const raw=read('review'),rows=[],targets=new Map();
for(const r of raw){
 const m=r[2].split(' ').map(point),id=r[1],parent=first.get(id),c=b75.get(id);
 let z,T;
 for(let t=0;t<8;t++){
  const mm=m.map(x=>rotations[t][x]);
  if(sig(mm.slice(0,-2))!==sig(c))continue;
  const u=second.get(id+'/'+xy(mm.at(-2)));
  if(u&&u[3]===xy(mm.at(-1))){z=u;T=t;break}
 }
 check(z,'v75 record missing');
 const h1=ai1.get(parent.slice(1,3).join('/')),h2=ai2.get([...parent.slice(1,4),z[2]].join('/'));
 const hm=!h2?'NOT_QUERIED':h2[4]!==z[3]?'OTHER_MOVE':+h2[7]>0&&+h2[7]<=33?'BLACK_BY_33':'NO_BLACK_MATE';
 const result=[r[1],r[2],r[12],parent[1],parent[2],parent[3],h1[3],h1[5],z[0],z[2],z[3],z[6],z[7],hm,h2?.[5]||'',h2?.[7]||'',T,0];
 check.equal(z[6],'99');check.equal(z[7],'0');
 if(r[12]==='WHITE_3')check(forced(m));
 rows.push(result);if(!targets.has(+id))targets.set(+id,new Map());targets.get(+id).set(point(z[2]),result);
}
const stat=x=>x.reduce((m,r)=>{let k=r[12]+'/'+r[13];m[k]=(m[k]||0)+1;return m},{});
console.log('traced',rows.length,stat(rows),stat(rows.filter(r=>r[2]==='WHITE_3')));
const stages=load('map/h8_v81_history').slice(2);
for(const [,f] of stages){
 const buf=fs.readFileSync(file('map/'+f)),u=k=>buf.readUInt32LE(k);let pos=8,seen=0;
 const coded=u(0)===0x38374847;check(coded||u(0)===0x37374847);
 for(let i=0;i<u(4);i++){
  const id=u(pos),n=buf[pos+7],nt=buf[pos+8],map=targets.get(id);pos+=9;
  for(let j=0;j<nt;j++)pos+=6+u(pos+2);
  if(!map&&!coded){pos+=9*n;continue}
  for(let j=0;j<n;){
   const span=coded?buf[pos++]:1;check(span>0);
   if(map)for(let w=buf[pos];w<buf[pos]+span;w++){
    let r=map.get(w);if(!r)continue;
    check.equal(buf[pos+1],point(r[10]));check.equal(buf[pos+3],0);seen++;r[17]++;
   }
   j+=span;pos+=9;
  }
 }
 check.equal(buf.length,pos);check.equal(seen,rows.length);
}
console.log('proofs',stages.length,'traces',rows.length);
check.equal(stages.length,26);check.equal(rows.length,1209);
const target='map/h8_v82_trace.csv';
fs.writeFileSync(target,'\uFEFF父编号,完整路径,v81分类,v74编号,v75白1,v75黑1,首层Rapfi评分,首层总手数,v75末端编号,v75白2,v75黑2,v75状态,已证总手数,末端Rapfi记录,末端评分,末端总手数,旋转编号,保留为GAP的版本数\n'+rows.map(r=>r.join(',')).join('\n')+'\n');
