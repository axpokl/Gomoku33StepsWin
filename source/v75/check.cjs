const fs=require("fs"),ok=require("assert"),base="map/v74/wl_v74_h8_33_mono_fast_few_sym_same",p=base+"_v75";
const read=(file)=>fs.readFileSync(file+".csv","ascii").trimEnd().split(/\r?\n/).slice(1).map(x=>x.split(","));
const old=read(base),parents=read(p),first=read(p+"_fill"),second=read(p+"_fill_e1"),pending=new Set(read(p+"_pending").map(x=>+x[0])),tr=fs.readFileSync(p+"_fill_e1.tree");
const pt=s=>s?s.charCodeAt(0)-97+15*(Number(s.slice(1))-1):255;
let checked=0,omitted=0,closed=0,solved=0;
function binary(id,par,w,b,c,state,bound,def,nd){
 let off=24+16*id;ok(tr.readInt32LE(off)===par&&tr[off+8]===pt(w)&&tr[off+9]===pt(b)&&tr[off+10]===+c&&tr[off+12]===state&&tr[off+13]===+bound&&tr[off+14]===pt(def)&&tr[off+15]===+nd);
}
ok(tr.length===24+16*(parents.length+first.length+second.length)&&tr.readInt32LE(0)===0x7501);
const groups=new Map(),links=new Map();
function group(id,occupied,c,def,num,omit,explicit,miss){
 const legal=new Set();
 for(let x=0;x<225;x++)if(!occupied.has(x))legal.add(x);
 ok(legal.has(pt(def))&&legal.size===+num&&+num===+omit+ +explicit);
 groups.set(id,{occupied,legal,c:+c,def:pt(def),omit:+omit,miss:+miss,found:0,before:0});checked+=+num;omitted+=+omit;
}
for(let i=0;i<parents.length;i++){
 let r=parents[i],s=old[i];ok(+r[0]===i&&r[1]===s[1]&&r[3]===s[3]&&r[4]===s[4]&&r[5]===s[6]&&+r[6]===0&&+r[5]<=33);
 let board=new Set((r[3]+r[4]).match(/[a-o]\d+/g).map(pt));ok(board.size===+r[2]);
 group(i,board,r[5],r[7],r[9],r[10],r[11],r[13]);
 binary(i,-1,"","",r[5],+r[15],r[16],r[7],r[8]);
 if(s[9])for(let item of s[9].split(" | ")){let [b,rest]=item.split("="),[w,to]=rest.split(":");links.set(i+"/"+w,[b,to])}
}
function visit(r,depth,idx){
 const id=+r[0],par=+r[1],g=groups.get(par),w=pt(r[2]),b=pt(r[3]),c=+r[5],st=+r[depth?6:9],d=+r[depth?7:10];
 ok(id===parents.length+(depth?first.length:0)+idx&&g&&g.legal.delete(w)&&c===g.c);
 ok(b<225&&b!==w&&!g.occupied.has(b)&&+r[4]===g.occupied.size+2);
 ok(st===99?d===0:(d%2===1&&d>=+r[4]&&d<=c));g.found+=+(st===99);
 if(depth){ok(st===1||st===99);binary(id,par,r[2],r[3],c,st,d,"",0);return}
 binary(id,par,r[2],r[3],c,st,d,r[11],r[12]);
 if(r[7]==="BOOK"){let [m,to]=links.get(par+"/"+r[2]);ok(r[3]===m&&r[6]===to&&st===0&&old[+to][6]===r[10])}
 if(+r[17])ok(+r[17]<=c&&+r[17]>=+r[4]&&+r[17]%2===1);
 ok((st===99)===pending.has(id));
 if(+r[8]===99){
  g.before++;ok(+r[13]>0&&st===(+r[16]?99:1));if(st===1)closed++;
  const board=new Set(g.occupied);board.add(w).add(b);group(id,board,c,r[11],r[13],r[14],r[15],r[16]);
 }else ok(st===0&&!+r[13]);
}
first.forEach((r,i)=>visit(r,0,i));second.forEach((r,i)=>visit(r,1,i));
for(const [id,g] of groups){
 ok(g.found===g.miss&&g.legal.size===g.omit&&!g.legal.has(g.def));
 if(id<parents.length){const r=parents[id];ok(g.before===+r[12]&&+r[15]===(g.found?99:g.before?1:0));solved+=+(g.found===0)}
}
console.log({checked,omitted,closed,solved,pending:pending.size,explicit:first.length+second.length});

// Match the previously excluded defenses in the stored parent frame.
const exceptions=new Map(first.map(row=>[row[1]+"/"+row[2],row]));
const missing=["parent_id,parent_path,white,black_candidate,cap,old_reason,old_white_source,old_white_total,old_best_black_total,fill_id,remaining_after_expansion"];
const stats=[0,0,0,0];
for(const [i,src,path,black,white,c,w,key,wt,bt,reason] of read("map/v74/wl_v74_excluded")){
 const row=exceptions.get(i+"/"+w),o=parents[+i];ok(o[1]===src&&o[3]===black&&o[4]===white&&o[5]===c);
 ok(!row||row[7]!=="BOOK");
 const k=!row?0:row[9]==="0"?1:row[9]==="1"?2:3;stats[k]++;
 if(k===3)missing.push([i,path,w,row[3],c,reason,key,wt,bt,row[0],row[16]].join(","));
}
fs.writeFileSync(p+"_old_gaps_pending.csv",missing.join("\n")+"\n","ascii");
console.log("old gaps (default, other, expanded, pending)",stats);
