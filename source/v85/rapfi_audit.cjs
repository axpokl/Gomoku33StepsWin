const fs=require('fs'),ok=require('assert/strict'),dir='map/v85/',book='h8_33_mono_fast_few_sym_same';
const read=f=>fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const B=read(dir+'wl_v74_fix_'+book),F=read(dir+'wl_v74_fix_'+book+'_fill'),O=read('map/v74/wl_v74_'+book),map=read(dir+'id_map'),P=read(dir+'paths'),M=read(dir+'wl_v74_fix_moves'),R=read(dir+'base_review'),A=read('map/v74/check/results');
const sym=(s,t)=>{let x=s.charCodeAt(0)-97,y=+s.slice(1)-1;if(t&1)[x,y]=[y,x];return String.fromCharCode(97+(t&2?14-x:x))+(1+(t&4?14-y:y))};
const key=(r,t=0)=>[3,4].map(j=>(r[j].match(/[a-o]\d+/g)||[]).map(x=>sym(x,t)).sort().join('')).join('/');
const longer=[];
const N=B.map((r,i)=>({i,src:+r[1],path:P[i][3],ply:+r[2],cap:+r[6],parent:+r[7]>0,ref:[],links:[],d:0,ds:'',late:+F[i][8],max:0,n:0,more:0}));
const old=new Map;
for(const [s,i,j,c] of map)if(c==='retained'){
 ok.equal(O[i][1],s);ok.equal(B[j][1],s);ok.equal(O[i][6],B[j][6]);
 ok(Array.from({length:8},(_,t)=>key(O[i],t)).includes(key(B[j])));old.set(+i,+j)
}
for(const [prefix,rows] of [['map/v74/check/',O],[dir,B]])for(const f of ['rapfi','deep']){
 const data=read(prefix+f);
 for(const [idx,r] of data.entries()){
  const id=+r[0],i=prefix===dir?id:old.get(id);if(i===undefined)continue;
  const b=rows[id],p=N[i],d=+r[7];ok.equal(b[3]+'/'+b[4],r[3]);ok.equal(+r[1],p.ply);ok.equal(+r[2],p.cap);
  if(!d)continue;
  ok.equal(r[6],'-M'+(d-p.ply));ok(d%2&&d>p.ply&&d<=+r[4]&&d<=33);ok.equal(+r[11],1);ok.equal(r[10],r[12].split(' ')[0].toLowerCase());
  if(!p.d||d<p.d){p.d=d;p.ds=prefix+f+'.csv#'+(idx+2)}
 }
}
for(const [i,f] of [[1651,'g9'],[1977,'g7_deep']]){
 const p=N[i],log=fs.readFileSync(dir+f+'.log','utf8').replace(/\r/g,'');
 ok(log.includes('HIT target=31 best_total=31'));ok(log.includes('ev=-M'+(31-p.ply)+' move='));
 p.d=31;p.ds=dir+f+'.log'
}
for(const [id,i] of old)if(i!==1651)ok.equal(+A[id][6],N[i].d);
for(const r of R)ok.equal(+r[4],N[+r[0]].d);
for(const r of M){
 const u=N[+r[0]],v=N[+r[10]];
 ok.equal(+r[3],u.cap);ok.equal(+r[9],v.cap);ok.equal(+r[1],u.src);ok.equal(+r[8],v.src);
 u.ref.push({u,v,w:r[4],m:r[7],wc:+r[6]});
}
const moves=N.flatMap(p=>p.ref);
const active=new Set();
function visit(i){if(active.has(i))return;active.add(i);for(const k of N[i].links)visit(k)}
let rawMore=0,shorter=0,matches=0,linkN=0,linkMore=0,linkCap=0;
for(const p of N){
 const r=F[p.i],t=new Map;
 ok.equal(+r[0],p.i);ok.equal(+r[5],p.cap);ok.equal(+r[6],225-p.ply);
 const put=(w,m,d)=>{ok(!t.has(w)&&+d<=33&&+d>p.ply&&+d%2);t.set(w,[m,+d]);p.max=Math.max(p.max,+d);p.n++;if(+d>p.cap)rawMore++;if(p.d&&+d>p.d){p.more++;longer.push([p.i,p.d,p.cap,w,m,+d,+d-p.d])}if(+d<p.cap)shorter++;if(+d===p.cap)matches++};
 if(r[10])for(const cell of r[10].split(' | ')){const [d,ws]=cell.split('=');for(const w of ws.split(' '))put(w,r[9],d)}
 if(r[11])for(const cell of r[11].split(' '))put(...cell.split(':'));
 ok.equal(p.n,+r[7]);ok.equal(p.n+p.late,225-p.ply);
 if(r[12])for(const cell of r[12].split(' ')){const [w,c]=cell.split(':');p.links.push(+c);linkN++;const edge=p.ref.find(e=>e.w===w&&e.v.i===+c);ok(edge);ok.equal(edge.m,t.get(w)[0]);edge.live=true;edge.fd=t.get(w)[1];if(edge.fd>edge.v.cap)linkCap++;if(p.d&&edge.fd>p.d)linkMore++}
}
visit(0);
const stat=a=>[a.length,a.filter(p=>p.d).length,a.filter(p=>!p.d).length,a.filter(p=>p.d&&p.d<p.cap).length,a.filter(p=>p.d===p.cap).length,a.filter(p=>p.d>p.cap).length,a.filter(p=>p.late).length,a.reduce((t,p)=>t+p.more,0),a.filter(p=>p.more).length];
const edgeStat=a=>[a.length,a.filter(e=>!e.u.d).length,a.filter(e=>e.v.cap>e.wc||e.wc>e.u.cap).length,a.filter(e=>e.v.d>e.u.cap).length,a.filter(e=>e.u.d&&e.v.d>e.u.d).length,new Set(a.filter(e=>e.u.d&&e.v.d>e.u.d).map(e=>e.u.i)).size];
const linked=moves.filter(e=>e.live),reachable=linked.filter(e=>active.has(e.u.i));
for(const p of N)p.exits=[];
for(const p of N){
 const r=F[p.i],t=new Map();
 if(r[10])for(const cell of r[10].split(' | ')){const [d,ws]=cell.split('=');for(const w of ws.split(' '))t.set(w,[r[9],+d])}
 if(r[11])for(const cell of r[11].split(' ')){const [w,m,d]=cell.split(':');t.set(w,[m,+d])}
 for(const e of p.ref)if(e.live){ok(t.delete(e.w));ok.equal(e.v.ply,p.ply+2)}
 p.exitMax=0;for(const [m,d] of t.values())p.exitMax=Math.max(p.exitMax,d)
}
for(const p of [...N].sort((a,b)=>b.ply-a.ply)){
 const to=p.ref.filter(e=>e.live).map(e=>e.v.roll);
 p.roll=p.late||to.includes(null)?null:Math.max(p.exitMax,...to);
 if(p.roll)ok(p.roll<=p.cap)
}
const csv=(f,h,rows)=>fs.writeFileSync(dir+f+'.csv','\uFEFF'+[h,...rows.map(r=>r.join(','))].join('\r\n')+'\r\n');
const bit=x=>x?'是':'否',live=N.filter(p=>active.has(p.i)),notOk=N.filter(p=>!p.d||p.d>p.cap);
const nh='编号,类型,原库编号,路径,H8按保留链接可达,原总手数,单点Rapfi总手数,单点结论,证据文件与行,合法白防,已入谱,超原限未入谱,已入谱白防最大总手数,高于单点实测的白防数,按补白谱回推总手数';
const nrows=a=>a.map(p=>[p.i,p.parent?'父节点':'叶子',p.src,p.path,bit(active.has(p.i)),p.cap,p.d||'',!p.d?'未直接报杀':p.d>p.cap?'超原限':p.d===p.cap?'相同':'更短',p.ds,225-p.ply,p.n,p.late,p.max,p.d?p.more:'',p.roll||'']);
const eh='父编号,子编号,父路径,白招,黑招,父原限,白原限,子原限,父单点,子单点,子单点超过父单点,子单点超过父原限,保留原链接,从根可达且保留,补白应手记录,应手记录超过子原限,子下一层最大手数,下一层超过应手记录,父回推,子回推,子回推超过应手记录';
const erows=a=>a.map(e=>[e.u.i,e.v.i,e.u.path,e.w.toUpperCase(),e.m.toUpperCase(),e.u.cap,e.wc,e.v.cap,e.u.d||'',e.v.d||'',e.u.d?bit(e.v.d>e.u.d):'',bit(e.v.d>e.u.cap),bit(e.live),bit(e.live&&active.has(e.u.i)),e.fd||'',e.live?bit(e.fd>e.v.cap):'',e.v.max,e.live?bit(e.v.max>e.fd):'',e.u.roll||'',e.v.roll||'',e.live?bit(e.v.roll>e.fd):'']);
const greater=moves.filter(e=>e.u.d&&e.v.d>e.u.d);
const count=(a,f)=>a.filter(f).length;
const late=read(dir+'over_limit');
ok.equal(late.length,N.reduce((s,p)=>s+p.late,0));ok.equal(read(dir+'unresolved').length,0);ok.equal(rawMore,0);
ok.equal(live.length,6152);ok.equal(N[0].roll,33);ok(live.every(p=>p.roll&&p.roll<=p.cap));
ok.deepEqual(notOk.map(p=>[p.i,p.d,p.cap]),[[0,0,33],[433,27,17],[1132,33,19]]);
ok.equal(greater.length,48);ok.equal(linkCap,3);ok.equal(moves.length,7169);ok.equal(N.length,6554);
csv('node_audit',nh,nrows(N));csv('node_exceptions',nh,nrows(notOk));
csv('edge_audit',eh,erows(moves));csv('direct_increases',eh,erows(greater));
csv('reply_increases','父编号,父单点,父原限,白招,黑招,补白总手数,多出手数,从根可达',longer.map(r=>[...r,bit(active.has(r[0]))]));
const fmt=x=>x.toLocaleString('en-US'),row=(s,...v)=>'| '+[s,...v.map(fmt)].join(' | ')+' |';
const table=(label,a)=>{const [n,d,u,f,t,h]=stat(a);return row(label,n,d,f,t,h,u,f+t)};
const linktable=(s,a)=>{const [n,u,r,c,h,p]=edgeStat(a);return row(s,n,n-u,r,h,p,c)};
const lines=[
'# v85 修正谱 · Rapfi 手数核对',
'',
'按 H8 为第 1 手，黑白各算一手。这里统计现有日志中每个盘面已经找到的最短合格黑杀，不保证是理论最短。未改写任何棋谱。先看单点，再看同一条路线能否按所写的手数走完。',
'',
'## 一、逐节点直接算杀',
'',
'父节点、叶子按重剪谱原有分支分类。原限是 v85 修正后的总手数。旧节点通过原库编号和旋转镜像后的完整棋盘对应，新增节点按 v85 搜索日志复核。两处改招使用单独深搜结果。',
'',
'| 范围 | 节点 | 直接 ≤33 | 短于原限 | 等于原限 | 超原限 | 未直接报杀 | 符合原限 |',
'|---|---:|---:|---:|---:|---:|---:|---:|',
table('父节点',N.filter(p=>p.parent)),table('叶子',N.filter(p=>!p.parent)),table('全谱',N),table('保留链接可达',live),
'',
'| 编号 | 路径 | 原限 | 单点结果 | 处理 |',
'|---:|---|---:|---:|---|',
'| 0 | H8 | 33 | 未直接报杀 | 224 个真实白点全部达标，分支回推为 33 |',
'| 433 | H8 F5 I9 G7 H10 | 17 | 27 | 超 10 手。上游 424 在白 G7 后已改走 H9 |',
'| 1132 | H8 G7 I7 E5 J7 | 19 | 33 | 超 14 手。上游 1080 在白 E5 后已改走 G9 |',
'',
'433 和 1132 已无法沿补白谱保留的原链接从 H8 到达。两个旧局面下分别还有 17 和 6 个白防候选超原限，未写入补白谱。原白 H9 的 21 手记录已在修正时改为 31 手，见[改招记录](corrections.csv)。',
'',
'## 二、父节点和子节点的总手数',
'',
'| 原谱父子关系 | 总数 | 两端有直接结果 | 原限递增 | 子单点高于父单点 | 涉及父节点 | 子单点高于父原限 |',
'|---|---:|---:|---:|---:|---:|---:|',
linktable('重剪谱',moves),linktable('补白后保留原招',linked),linktable('其中从 H8 可达',reachable),
'',
'原限比较同时检查父黑、白防和下一手黑棋。只有 424 → 433 的子单点 27 超过父原限 25，这条原招已替换。直接算杀可能采用另一条更快路线，例如 507、508 的原限均为 25，单点分别为 21、25。直接报杀的短手数不能自动作为指定棋谱的保证。',
'',
'## 三、补白谱每一层是否接得上',
'',
'- 全盘共 '+fmt(N.reduce((s,p)=>s+p.n+p.late,0))+' 个白防。正式入谱 '+fmt(matches+shorter)+' 个，超过所在行父原限 0 个，未确认 0 个，超限隔离 '+late.length+' 个。',
'- 若用父局面单点报杀代替原限，有 '+fmt(longer.length)+' 个已入谱应手更慢，涉及 '+fmt(count(N,p=>p.more))+' 个局面。H8 无直接报杀，未计入这项比较。',
'- '+linkCap+' 条保留链接的应手记录超过所指子节点的原限。'+linked.filter(e=>e.fd>e.v.cap).map(e=>e.u.i+' → '+e.v.i+'（记录 '+e.fd+'，子原限 '+e.v.cap+'）').join('、')+'。均没有超过父行原限，且所指子节点另有满足原限的直接结果。',
'- 从根可达的 '+fmt(reachable.length)+' 条原链接中，'+fmt(count(reachable,e=>e.v.max>e.fd))+' 条的下一层存在比入口标注更长的应手。例如 H8 后白 H5 黑 G9 记为 23 手，接到 556 后所列应手最大为 27 手。直接拼接会出现总手数递增。',
'',
'## 四、按实际应手从下往上重算',
'',
'只跟随补白谱明确保留的链接。遇到新应手或没有后续链接的黑招，以该应手通过的 Rapfi 总手数为终点。有后续链接时，使用下级按同样方法回推的总手数。每个白防局面取所有合法应手中最晚的总手数，缺任一白防则不计完成。',
'',
'按这个方法，从 H8 能到达的 '+fmt(live.length)+' 个原局面全部符合各自原限，根为 '+N[0].roll+' 手。'+fmt(count(reachable,e=>e.v.roll>e.fd))+' 条链接所需的回推手数高于入口记录。若按回推值统一标注，子节点超过父节点的关系有 '+count(reachable,e=>e.v.roll>e.u.roll)+' 条。这是依赖 Rapfi 的计算，不能替代所有末端的严格 VCT 证明。原文件的入口记录未被修改。',
'',
'[完整节点表](node_audit.csv) · [单点例外](node_exceptions.csv) · [全部父子关系](edge_audit.csv) · [48 条单点递增](direct_increases.csv) · [补白应手与父单点比较](reply_increases.csv) · [超限白防](over_limit.csv)'
];
fs.writeFileSync(dir+'rapfi_audit.md',lines.join('\n')+'\n');
console.log(lines.filter(x=>x.startsWith('|')).join('\n'));
