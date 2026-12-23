const fs=require('fs'),ok=require('assert/strict'),dir='map/v90/variant/';
const read=f=>fs.readFileSync(f,'utf8').trimEnd().split(/\r?\n/);
const patches=read(dir+'replacements.csv').slice(1).concat(fs.existsSync(dir+'upstream_replacements.csv')?read(dir+'upstream_replacements.csv').slice(1):[]).map(x=>x.split(','));
const maps=[new Map(),new Map()];
for(const [layer,id,w,old,m,c,d,k,kind] of patches){
 let group=maps[+layer].get(id);if(!group){group=new Map();maps[+layer].set(id,group)}ok(!group.has(w));group.set(w,[old,m,+c,+d]);
}
function apply(line,layer){
 let r=line.split(','),changes=maps[layer].get(r[0]);if(!changes)return line;
 let a=new Map(),def=layer?r[5]:r[9],cap=+r[layer?2:5];
 const add=(w,m,d)=>{ok(w!==m&&!a.has(w)&&+d<=cap);a.set(w,[m,+d])};
 if(layer){for(const s of r[6].split(' ')){const [w,d]=s.split(':');add(w,def,d)}
  if(r[7])for(const s of r[7].split(' '))add(...s.split(':'));}
 else{for(const s of r[10].split(' | ')){const [d,points]=s.split('=');for(const w of points.split(' '))add(w,def,d)}
  if(r[11])for(const s of r[11].split(' '))add(...s.split(':'));}
 for(const [w,[old,m,c,d]] of changes){ok.deepEqual(a.get(w),[old,c]);if(!layer)ok(!r[12].split(' ').some(s=>s.startsWith(w+':')));a.set(w,[m,d]);}
 const freq=new Map();for(const [m] of a.values())freq.set(m,(freq.get(m)||0)+1);
 let top=0;for(const [m,n] of freq)if(n>top||n===top&&m===def){def=m;top=n;}
 const ds=[],ex=[],groups=new Map();let worst=0;
 for(const [w,[m,d]] of a){worst=Math.max(worst,d);if(m===def){ds.push(w+':'+d);if(!groups.has(d))groups.set(d,[]);groups.get(d).push(w)}else ex.push([w,m,d].join(':'));}
 ok(ds.length===top&&ds.length+ex.length===a.size);
 if(layer){r[3]=String(worst);r[5]=def;r[6]=ds.join(' ');r[7]=ex.join(' ');}
 else{r[9]=def;r[10]=[...groups].map(([d,p])=>d+'='+p.join(' ')).join(' | ');r[11]=ex.join(' ');}
 return r.join(',');
}
const inputs=['map/v88/variant/wl_v87_reselected.csv','map/v88/variant/wl_v87_fill_vct1s_wb1.csv'];
const outputs=['wl_v88_reselected_v90_base.csv','wl_v88_reselected_v90_first.csv'];
const deadOld=new Set(read(dir+'inactive_old.csv').slice(1).map(x=>x.split(',')[1]));
for(let layer=0;layer<2;layer++){
 const [head,...rows]=read(inputs[layer]),out=rows.filter(s=>!layer||!deadOld.has(s.split(',')[0])).map(s=>apply(s,layer));fs.writeFileSync(dir+outputs[layer],head+'\r\n'+out.join('\r\n')+'\r\n');
 console.log('patched',layer,maps[layer].size)
}
const [routeHead,...routeRows]=read('map/v88/variant/routes.csv');
const removedRoutes=[];
const routeOut=routeRows.filter(s=>{
 const r=s.split(',');if(maps[0].get(r[0])?.has(r[1])){removedRoutes.push(s+',reselected');return false;}
 if(deadOld.has(r[5])){removedRoutes.push(s+',unreachable');return false;}
 return true;
});
fs.writeFileSync(dir+'removed_old_routes.csv',routeHead+',reason\r\n'+removedRoutes.join('\r\n')+'\r\n');
fs.writeFileSync(dir+'wl_v88_reselected_v90_routes.csv',routeHead+'\r\n'+routeOut.join('\r\n')+'\r\n');
console.log('removed old routes',routeRows.length-routeOut.length,'removed old expanded rows',deadOld.size);
const inactive=new Set(read(dir+'inactive.csv').slice(1).map(x=>x.split(',')[0]));
const source=fs.readdirSync(dir).filter(x=>/^expansion_\d+\.csv$/.test(x)).sort();
let buffer=[],idx=0,header='';const write=()=>{if(!buffer.length)return;fs.writeFileSync(dir+'wl_v88_reselected_v90_second_'+String(++idx).padStart(2,'0')+'.csv',header+'\r\n'+buffer.join('\r\n')+'\r\n');buffer=[];};
let kept=0,removed=0;
for(const file of source){const [h,...rows]=read(dir+file);if(!header)header=h;ok(h===header);for(const row of rows){if(inactive.has(row.split(',')[0])){removed++;continue;}buffer.push(row);kept++;if(buffer.length===10000)write();}}
if(fs.existsSync(dir+'branchfix_active.csv'))for(const row of read(dir+'branchfix_active.csv').slice(1)){buffer.push(row);kept++;if(buffer.length===10000)write();}
write();ok(removed===inactive.size);console.log({kept,removed,shards:idx});
