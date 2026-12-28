const fs=require('fs'),ok=require('assert'),base='map/v65-v68/wl_h8_blackleaf_fast_few_sym_same_v73';
function rows(ext,cb){const s=fs.readFileSync(base+ext+'.csv','ascii').trimEnd();let p=s.indexOf('\n')+1;while(p<s.length){let e=s.indexOf('\n',p);if(e<0)e=s.length;cb(s.slice(p,e).trimEnd().split(','));p=e+1}}
const orig=[],first=[],pending=new Set(),coords=new Set(Array.from({length:225},(_,i)=>String.fromCharCode(97+i%15)+(1+Math.floor(i/15))));
let pass=[0,0,0],lf=[0,0,0],st1=0,st12=0,st2=0,total2=0,capfail=0,alone=0,aiPending=0;
rows('',r=>{let [i,,ply,b,w,,hint,n,,group,g,c,,x,y,z,start,count,m1,m2,rap,ref]=r;ok(+i===orig.length&&+g===0&&+c===Math.min(33,+hint||33));ok(+ref===Number(+rap>0&&+rap<=+c));const occ=(b+w).match(/[a-o]\d+/g);ok(new Set(occ).size===+ply);const edges=group?group.split(' | ').map(a=>+a.split(':')[1]):[];ok(edges.length===+n);orig.push({occ,edges,c:+c,ply:+ply,bounds:[+x,+y,+z],start:+start,n:+count,m1:+m1,m2:+m2,ref:+ref})});
let par=-1,legal;
function step(r,gen,p,id) {
 let [i,g,pid,w,b,ply,c,m,d,f]=r;ok(+i===id&&+g===gen&&p.c===+c&&+ply===p.ply+2&&(!+d||+d>=+ply&&+d<=+c&&+d%2===1)&&((+m===1||+m===3)===!!+d));
 if(+pid!==par){if(legal)ok(!legal.size);par=+pid;legal=new Set(coords);for(const m of p.occ)ok(legal.delete(m));ok(legal.size===p.n&&p.start===id)}
 ok(legal.delete(w)&&coords.has(b)&&b!==w&&!p.occ.includes(b));
}
rows('_e1',r=>{let p=orig[+r[2]];step(r,1,p,orig.length+first.length);const [,,,,,ply,c,,d,f,start,n]=r;ok(!p.edges.length&&!p.bounds[0]);if(+d)st1++;if(+f)st12++;ok(+d?+d===+f&&+n===0:+n===225-ply);
 first.push({ply:+ply,c:+c,d:+d,f:+f,start:+start,n:+n,occ:+n?p.occ.concat(r[3],r[4]):null,worst:0,missing:0})
});ok(!legal.size);par=-1;
rows('_e1_e2',r=>{let p=first[+r[2]-orig.length];step(r,2,p,orig.length+first.length+total2++);let d=+r[8];ok(d===+r[9]);if(d)st2++;else p.missing++;p.worst=Math.max(p.worst,d)});ok(!legal.size);
for(const p of first)ok(p.f===(p.d||(p.missing?0:p.worst)));
rows('_pending',r=>pending.add(+r[0]));
for(const [id,p] of orig.entries()){
 let a=p.bounds;for(let j=0;j<3;j++){if(a[j]){pass[j]++;ok(a[j]>=p.ply&&a[j]<=p.c&&a[j]%2===1)}}
 if(p.edges.length){
  for(let j=0;j<3;j++){const child=p.edges.map(i=>orig[i].bounds[j]),d=Math.max(...child);if(j===2&&child.every(Boolean)&&d>p.c)capfail++;ok(a[j]===(child.every(Boolean)&&d<=p.c?d:0))}
 }else{
  ok(pending.has(id)===!a[2]);if(!a[2]&&p.ref)aiPending++;
  for(let j=0;j<3;j++)lf[j]+=+!!a[j];
  if(a[0]){ok(!p.n&&a[0]===a[1]&&a[1]===a[2]);continue}
  const kids=first.slice(p.start-orig.length,p.start-orig.length+p.n);ok(kids.length===225-p.ply);
  if(p.m2===1)alone++;
  for(const [j,key,m] of [[1,'d',p.m1],[2,'f',p.m2]]){const ds=kids.map(x=>x[key]);ok(ds.filter(v=>!v).length===m&&a[j]===(m?0:Math.max(...ds)))}
 }
}
console.log({pass,lf,st1,st12,st2,total2,capfail,alone,aiPending,pending:pending.size,root:orig[0].bounds})
