const fs=require("fs"),ok=require("assert/strict"),dir="map/v88/variant/",file="wl_v87_reselected.csv";
const load=f=>fs.readFileSync(f,'utf8').trimEnd().split(/\r?\n/),read=f=>load(f).slice(1).map(r=>r.split(','));
const [head,...raw]=load('map/v87/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi_fill.csv');
const patches=read(dir+"replace.csv"),trial=load("map/v88/trial.csv"),changes=new Map();
function moves(r){
 let a=new Map();
 let add=(w,m,d)=>{ok(w!==m&&!a.has(w)&&+d<=+r[5]&&+d>+r[2]&&+d%2);a.set(w,[m,+d])};
 for(const item of r[10].split(' | ')){let [d,g]=item.split('=');for(const w of g.split(' '))add(w,r[9],d)}
 if(r[11])for(let item of r[11].split(' '))add(...item.split(':'));
 ok.equal(a.size,225-Number(r[2]));return a
}
for(const [id,w,m,newm,cap,d,k,row] of patches){
 const rec=(k==='k6'?load('map/v88/k6.csv'):trial)[row-1].split(',');ok((k==='k6'?rec[1]==='68':rec[0]===k)&&rec[6]===d&&rec[7]===rec[8]&&rec[5].startsWith('-M'));
 ok(+d<=+cap);if(!changes.has(id))changes.set(id,new Map());let a=changes.get(id);ok(!a.has(w));a.set(w,[m,newm,+cap,+d]);
}
function revised(i){
 let r=raw[i].split(','),a=moves(r),p=changes.get(String(i));
 if(p)for(const [w,[m,y,c,d]] of p){ok.deepEqual(a.get(w),[m,c]);ok(!r[12].split(' ').some(s=>s.startsWith(w+':')));a.set(w,[y,d]);}
 return [r,a,p];
}
const fd=fs.openSync(dir+file,'w');fs.writeSync(fd,head+'\r\n');
for(let i=0;i<raw.length;i++){
 let [r,a,p]=revised(i);
 if(p){
  let f=new Map(),x=[],g=new Map();
  for(const [m,d] of a.values())f.set(m,(f.get(m)||0)+1);
  ok(f.has(r[9]));
  for(const [w,[m,d]] of a){if(m===r[9]){if(!g.has(d))g.set(d,[]);g.get(d).push(w)}else x.push([w,m,d].join(':'))}
  r[10]=[...g].map(([d,b])=>d+'='+b.join(' ')).join(' | ');r[11]=x.join(' ');
 }
 fs.writeSync(fd,r.join(',')+'\r\n');
}
fs.closeSync(fd);
let actual=read(dir+file),n=0;ok.equal(actual.length,raw.length);
for(let i=0;i<actual.length;i++){
 const [r,a]=revised(i),b=moves(actual[i]);ok.equal(actual[i][12],r[12]);
 for(const [w,[m,d]] of a){const [z,e]=b.get(w);ok(z===m&&e===d);n++}
}
ok.equal(n,1402772);console.log("base readback",n,"changes",patches.length,"parents",changes.size);
