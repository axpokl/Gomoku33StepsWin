// Inspect the remaining fourth-ply replies twice, with and without committing to black 5.
const cp=require('child_process'),fs=require('fs');
const jobs=fs.readFileSync('map/v121/opening_white4.csv','utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(',')).filter(x=>x[6]!='B'||Number(x[7])>31);
const out=['opening,white2,black3,white4,black5,mode,best_black5,winner,total,ev,pv'];
Promise.all(jobs.flatMap(([op,w,b,v,t])=>[true,false].map(fixed=>new Promise(resolve=>{
 cp.execFile(process.execPath,['AI/probe.cjs','board','H8'+b+(fixed?t:''),w+v,'--ms','125000'],{windowsHide:true},(e,o)=>{
 if(!e){
 const r=JSON.parse(o).results[0].rapfi;
 const line=[op,w,b,v,t,fixed?'fixed':'free',fixed?t:r.move,r.mate?.winner||'?',r.mate?.total||'',r.ev,r.pv.join(' ')].join(',');
 console.log(line);out.push(line);
 fs.writeFileSync('map/v121/opening_deep.csv',out.join('\n')+'\n');
 }else console.error(e.message);
 resolve();
 });
}))))
