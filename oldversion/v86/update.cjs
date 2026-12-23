'use strict';
const fs=require('fs'),ok=require('assert/strict'),dir='map/v86/',src=dir+'source/wl_v74_fix2',stem=src+'_h8_33_mono_fast_few_sym_same',old='map/v85/';
const read=f=>fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const raw=read(stem),moves=read(src+'_moves'),prev=read(old+'node_audit'),orig=read(old+'wl_v74_fix_h8_33_mono_fast_few_sym_same'),by=new Map(orig.map((r,i)=>[+r[1],i])),paths=read(dir+'paths');
const point=s=>s.charCodeAt(0)-97+15*(+s.slice(1)-1);
function rot(m,t){let x=m%15,y=Math.floor(m/15);if(t&1)[x,y]=[y,x];return (t&2?14-x:x)+15*(t&4?14-y:y)}
const bits=(r,t)=>[3,4].map(n=>(r[n].match(/[a-o]\d+/g)||[]).map(x=>rot(point(x),t)).sort((x,y)=>x-y).join('.')).join('/');
const nodes=raw.map((r,i)=>{
 const id=by.get(+r[1]),d=prev[id],cap=+r[6],ply=+r[2],src=+r[1],direct=d?+d[6]:0;
 ok.equal(+r[0],i);ok.equal(+paths[i][1],src);
 if(d){
  ok.equal(+d[2],src);ok.equal(+d[5],cap);ok(Array.from({length:8},(_,t)=>bits(orig[id],t)).includes(bits(r,0)));ok(i===0||direct&&direct<=cap);
 }else ok([30621,31391].includes(src));
 const target=src===30621?17:src===31391?19:direct||33;
 return {i,id,src,cap,ply,d:direct,best:direct,ev:d?d[8]:'',target,edges:[],path:paths[i][3]};
});
const oldEdges=new Map(read(old+'wl_v74_fix_moves').map(r=>[[r[1],r[5],r[8]].join('/'),true]));
for(const r of moves){
 const p=nodes[+r[0]],q=nodes[+r[10]];ok.equal(p.src,+r[1]);ok.equal(q.src,+r[8]);ok.equal(q.ply,p.ply+2);
 if(p.id!==undefined&&q.id!==undefined)ok(oldEdges.has([r[1],r[5],r[8]].join('/')));
 p.edges.push({r,q});
}
for(const p of [...nodes].sort((a,b)=>a.ply-b.ply))for(const {q} of p.edges)q.target=Math.min(q.target,p.target);
const jobs=nodes.filter(p=>p.id===undefined||p.target<p.d||[183441,183437,403718].includes(p.src));
for(const p of jobs)ok(p.target>p.ply);
if(process.argv.includes('plan')){
 fs.writeFileSync(dir+'jobs.csv','id,target,source,previous_direct\n'+jobs.map(p=>[p.i,p.target,p.src,p.d].join(',')).join('\n')+'\n');
 console.log('fixed positions',jobs.length);process.exit(0);
}
const bySource=new Map(nodes.map(p=>[p.src,p]));
function record(p,d,ev){
 ok(d>p.ply&&d%2&&d<=33);
 if(!p.best||p.best>d){p.best=d;p.ev=ev}
}
let matched=0;
for(const [line,r] of read(old+'edge_audit').entries()){
 if(!r[14])continue;
 const v=orig[+r[1]],p=bySource.get(+v[1]);if(!p)continue;
 const id=+r[0],w=r[3].toLowerCase(),b=r[4].toLowerCase();
 const link=orig[id][9].split(' | ').find(x=>x.startsWith(b+'='+w+':'+r[1]+':'));
 ok(link);const t=+link.split(':')[2],added=orig[id].slice();
 added[3]+=b;added[4]+=w;ok.equal(bits(added,t),bits(v,0));
 if(+r[14]<p.best){record(p,+r[14],'v85/edge_audit.csv#'+(line+2));matched++}
}
console.log('same black better',matched);
const before=nodes.map(p=>p.best);
for(const name of ['rapfi','deep'])if(fs.existsSync(dir+name+'.csv'))for(const [line,r] of read(dir+name).entries()){
 const i=+r[0],p=nodes[i],d=+r[7],b=raw[i];ok.equal(r.length,13);ok.equal(r[3],b[3]+'/'+b[4]);ok.equal(+r[1],p.ply);ok.equal(+r[2],p.cap);
 if(!d)continue;
 ok.equal(r[6],'-M'+(d-p.ply));ok(d<=+r[4]);ok.equal(+r[11],1);ok.equal(r[12].split(' ')[0].toLowerCase(),r[10]);ok(![b[3],b[4]].some(s=>s.match(/[a-o]\d+/g)?.includes(r[10])));
 record(p,d,name+'.csv#'+(line+2));
}
for(const [i,name] of [[433,'i8parent'],[433,'i8base'],[433,'i8'],[1132,'g9base'],[1132,'g9'],[433,'i8mirror'],[1132,'g9mirror']]){
 const p=nodes[i],s=fs.readFileSync(dir+name+'.log','utf8').replace(/\r/g,'');
 const hit=s.match(/FINAL depth=\d+ ev=-M(\d+) move=([a-o]\d+) black_total=(\d+) ms=\d+\nBEST total=(\d+) white_move=([a-o]\d+) pv=([A-O]\d+).*\nHIT target=(\d+) best_total=(\d+)/);
 if(!hit)continue;
 ok.equal(+hit[3],+hit[1]+5);ok.equal(hit[3],hit[4]);ok.equal(hit[4],hit[8]);ok(+hit[7]>=+hit[8]);ok.equal(hit[2],hit[5]);ok.equal(hit[5],hit[6].toLowerCase());ok(!p.path.toLowerCase().split(" ").includes(hit[2]));
 record(p,+hit[3],name+'.log')
}
const top=[...nodes].sort((a,b)=>a.ply-b.ply);
for(const p of nodes){ok(p.i===0||p.best);p.aim=Math.min(p.best||33,p.src===30621?17:p.src===31391?19:33)}
for(const p of top)for(const {q} of p.edges)q.aim=Math.min(q.aim,p.aim);
const need=nodes.filter(p=>p.aim<p.best);
console.log('need',need.length,'depth',need.filter(p=>p.aim<=p.ply).length,'new',need.filter(p=>p.aim<p.target).length);
if(process.argv.includes('closer')){
 const a=need.filter(p=>p.id!==undefined&&(p.best>p.aim+2||p.aim<p.target));
 fs.writeFileSync(dir+'closer.csv','id,target,source,current\n'+a.map(p=>[p.i,p.best-2,p.src,p.best].join(',')).join('\n')+'\n');
 console.log('closer',a.length);process.exit(0)
}
if(process.argv.includes('again')){
 const now=need.filter(p=>p.aim>p.ply&&![433,1132].includes(p.i));
 fs.writeFileSync(dir+'again.csv','id,target,source,current\n'+now.map(p=>[p.i,p.aim,p.src,p.best].join(',')).join('\n')+'\n');
 console.log(now.map(p=>[p.i,p.aim,p.best].join(':')).join(' '));process.exit(0)
}
function matches(p){
 const v=orig[p.id];if(p.id===undefined)return true;
 const z=(s,t)=>s?s.split(" | ").map(x=>{const [m,y]=x.split('='),[w]=y.split(':');return rot(point(w),t)*225+rot(point(m),t)}).sort((a,b)=>a-b):[];
 const a=z(raw[p.i][9],0);
 return Array.from({length:8},(_,t)=>t).some(t=>{
 if(bits(v,t)!==bits(raw[p.i],0))return false;
 const b=z(v[9],t);
 if(p.src===2218||p.src===2208){
 const w=point(p.src===2218?'g7':'e5'),m=point(p.src===2218?'h10':'j7'),n=point(p.src===2218?'i8':'g9');
 if(!b.includes(w*225+m))return false;
 b[b.indexOf(w*225+m)]=w*225+n;
 }
 return a.join(',')===b.join(',')
 })
}
const diffs=nodes.filter(p=>!matches(p));
console.log('diffs',diffs.length,diffs.slice(0,6).map(p=>p.src));
ok.equal(diffs.length,0);
ok.equal(nodes.length,6554);ok.equal(moves.length,7173);
for(const x of [29784,28881,30490,2211,30603,30607])ok(!bySource.has(x));
const repl=nodes.filter(p=>p.id===undefined);ok.deepEqual(repl.map(p=>p.src),[30621,31391]);
for(const p of top.slice().reverse()){
 p.down=Math.max(0,...p.edges.map(e=>e.q.bound));
 // With at least one omitted white reply, keep the fixed-position mate
 // bound as well as the worst of the retained continuations.
 p.bound=Math.max(p.best||33,p.down);
 ok(p.bound>p.ply&&p.bound%2&&p.bound<=33);
 if(p.id!==undefined)ok(p.bound<=p.cap);
 p.score=p.bound-p.ply-30000;
}
for(const [id,white,black,child] of [[424,'g7','i8',433],[1080,'e5','g9',1132]]){
 const p=nodes[id],q=nodes[child],e=p.edges.filter(x=>x.r[4]===white);
 ok.equal(e.length,1);ok.equal(e[0].q,q);ok.equal(e[0].r[7],black);
 ok(q.bound<p.bound&&q.bound<=+prev[child][6]);ok.equal(q.edges.length,2)
}
const fmt=(xs)=>xs.map(x=>x.join(',')).join('\n')+'\n';
const output=(f,h,rows)=>fs.writeFileSync(dir+f+'.csv','\uFEFF'+h+'\n'+fmt(rows));
const out=dir+'wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi';
const header=fs.readFileSync(stem+'.csv','ascii').split(/\r?\n/)[0];
const tree=fs.readFileSync(stem+'.tree');
ok.equal(tree.readUInt32LE(0),0x6401);ok.equal(tree.readUInt32LE(4),2);ok.equal(tree.readUInt32LE(8),nodes.length);ok.equal(tree.readUInt32LE(12),moves.length);
let off=16;
const final=nodes.map(p=>{
 const r=raw[p.i].slice();ok.equal(tree.readInt32LE(off+4),p.src);ok.equal(tree.readInt32LE(off+8),+r[5]);ok.equal(tree.readInt32LE(off+12),p.ply);ok(tree[off+80]<8);ok.equal(tree[off+81],p.edges.length);
 tree.writeInt32LE(p.score,off+8);off+=82+p.edges.length*7;
 r[5]=p.score;r[6]=p.bound;return r
});
ok.equal(off,tree.length);
const flags=p=>p.i===0?'根节点保留33':p.id===undefined?'替换':p.bound<p.cap?'缩短':'保持';
const row=p=>[p.i,p.src,p.path,p.id??'',p.id===undefined?'':p.cap,p.d||'',p.best||'',p.down||'',p.bound,p.ev,p.edges.length,flags(p)];
const cols='编号,原库编号,路径,v85编号,原限,原单点,同局面最短实测,已有子节点最大总手数,新总手数,实测来源,现有防点数,处理';
const kept=nodes.filter(p=>p.id!==undefined),short=kept.filter(p=>p.bound<p.cap),hold=kept.filter(p=>p.best&&p.best<p.bound);
const stronger=kept.filter(p=>p.d&&p.d<p.cap);
const changed=nodes.filter(p=>p.id===undefined||p.cap!==p.bound);
const whiteRows=moves.map(r=>{
 const p=nodes[+r[0]],q=nodes[+r[10]];ok(p.bound>=q.bound);
 return [p.i,p.src,p.path,p.bound,r[4],r[5],q.bound,r[7],q.src,q.bound,q.i];
});
const replaceRows=repl.map(p=>{
 const i=p.i,d=prev[i],up=nodes[i===433?424:1080];
 return [i,d[3],d[2],d[5],d[6],p.path,p.src,p.cap,p.best,p.bound,up.i,up.bound,p.bound<=+d[6]?1:0,p.bound<=+d[5]?1:0,p.bound<up.bound?1:0]
});
const counts=a=>[a.length,a.filter(p=>p.d&&p.d<p.cap).length,a.filter(p=>p.bound<p.cap).length,a.filter(p=>p.bound===p.cap).length,a.filter(p=>p.best&&p.best<p.bound).length];
const summary=[['保留父节点',...counts(kept.filter(p=>p.edges.length))],['保留叶子',...counts(kept.filter(p=>!p.edges.length))],['合计',...counts(kept)]];
console.log(summary,replaceRows,'earlier faster fully applied',stronger.filter(p=>p.bound<=p.d).length,'partly',stronger.filter(p=>p.bound>p.d&&p.bound<p.cap).length,'kept',stronger.filter(p=>p.bound===p.cap).length,'extra',short.filter(p=>p.d===p.cap).length,'direct vs old',kept.filter(p=>p.best&&p.d&&p.best<p.d).length);
if(process.argv.includes('preview'))process.exit(0);
output('node_status',cols,nodes.map(row));output('changed',cols,changed.map(row));
output('limited_by_children',cols+',限制提速的子编号',hold.map(p=>row(p).concat(p.edges.filter(e=>e.q.bound===p.bound).map(e=>e.q.i).join(' '))));
output('corrections','编号,旧路径,旧原库编号,旧标注,旧实测,新路径,新原库编号,新原库标注,新单点,新总手数,父编号,父总手数,不劣于旧实测,达到旧标注,严格小于父限',replaceRows);
output('summary','范围,局面,原单点更短,实际缩短,保持,子节点制约',summary);
fs.writeFileSync(out+'_moves.csv','parent_id,parent_source,example_path,parent_total,white,white_source,white_total,black,black_source,black_total,child_id\n'+fmt(whiteRows));
fs.writeFileSync(out+'.csv',header+'\n'+fmt(final));fs.writeFileSync(out+'.tree',tree);
