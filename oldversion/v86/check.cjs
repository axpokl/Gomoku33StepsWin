const fs=require("fs"),ok=require("assert");
function rows(name,fn){const s=fs.readFileSync("map/"+name+".csv","ascii");let i=s.indexOf("\n")+1;while(i<s.length){let j=s.indexOf("\n",i);if(j<0)j=s.length;fn(s.slice(i,j).trimEnd().split(","));i=j+1}}
const sz=1350000,t=new Int32Array(sz),source=new Int32Array(sz),isExact=new Uint8Array(sz),link=new Map(),ch=new Map();let n=0;
rows("original/wl",r=>{const i=++n;source[i]=+r[0];link.set(source[i],i);const ply=+r[7],v=+r[4];if(Math.abs(v)>10000&&((ply%2&&r[3]==="w"&&v<0)||(!(ply%2)&&r[3]==="l"&&v>0))){t[i]=ply+30000-Math.abs(v);isExact[i]=+(r[6]==="exact");ok(+r[10]===t[i])}});
ok.equal(t[link.get(10647)],21);t[link.get(10647)]=t[link.get(31432)];isExact[link.get(10647)]=0;
for(const [s,b] of [[10813,30621],[10401,31391]]){ok.equal(t[link.get(s)]+2,t[link.get(b)]);t[link.get(s)]=t[link.get(b)];isExact[link.get(s)]=0}
for(const r of [29784,28881,30490,2211,30603,30607])t[link.get(r)]=0;
rows("original/wl_h8",r=>{let i=+r[0];ok(source[i]===+r[1]);if(t[i]&&t[i]<=33&&+r[7])ch.set(i,r[8].split(" ").map(x=>+x.split(":")[1]))});
const prefix="v86/source/wl_v74_fix2", pm=new Map(),freq=new Map(),key=(i,l)=>i+"-"+l;
const log=(i,l)=>{const k=key(i,l);freq.set(k,(freq.get(k)||0)+1)};
let leaves=0,kept=0,excluded=0,exact=0,eq=0,inc=0,exacts=0;
rows(prefix+"_h8_33_mono_fast_few_sym_same",r=>{let i=link.get(+r[1]);ok(t[i]===+r[6]&&t[i]>0&&t[i]<=33&&t[i]>=+r[2]&&t[i]%2===1);pm.set(+r[0],i);leaves+=+(+r[7]===0);exact+=isExact[i];if(!+r[7])exacts+=isExact[i]});
function best(l){return Math.min(...(ch.get(l)||[]).map(u=>t[u]||Infinity))}
rows(prefix+"_moves",r=>{const i=pm.get(+r[0]),l=link.get(+r[5]),u=pm.get(+r[10]);ok(source[i]===+r[1]&&source[u]===+r[8]&&ch.get(i).includes(l)&&ch.get(l).includes(u));ok(t[i]===+r[3]&&t[l]===+r[6]&&t[u]===+r[9]&&best(l)===t[u]&&t[u]<=t[l]&&t[l]<=t[i]);eq+=+(t[l]===t[i]);kept++;log(i,l)});
rows(prefix+"_excluded",r=>{const i=pm.get(+r[0]),l=link.get(+r[7]);ok(source[i]===+r[1]&&ch.get(i).includes(l)&&+r[5]===t[i]&&+r[8]===(t[l]||-1));ok(!t[l]||t[l]>t[i]||best(l)>t[l]);inc+=+(t[l]>t[i]);excluded++;log(i,l)});
for(const i of pm.values())for(const l of ch.get(i)||[]){let k=key(i,l);ok(freq.get(k));freq.set(k,freq.get(k)-1)}
ok([...freq.values()].every(x=>!x));console.log({n,optimized:pm.size,leaves,exact,exacts,kept,eq,inc,excluded});
