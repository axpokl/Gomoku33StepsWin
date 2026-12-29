const cp=require('child_process'), fs=require('fs');
const all=['H7','I7'];for(let d=1;d<=7;d++)for(let r=0;r<=d;r++){
 let w=String.fromCharCode(72+r)+(8-d);if(!all.includes(w))all.push(w)
}
const table=Object.fromEntries(fs.readFileSync('map/v119/H8.csv','utf8').trim().split(/\r?\n/).slice(1).map(x=>{let c=x.split(',');return [c[1],c[2]]}))
let output='white,black,ms,winner,total,first_response,ev,pv\n';
async function loop(){
 while(all.length){
 let w=all.shift(),b=table[w],ms=['H7','I7'].includes(w)?65000:8500;
 try{let data=await new Promise((resolve,reject)=>cp.execFile(process.execPath,['AI/probe.cjs','board','H8'+b,w,'--ms',String(ms)],{windowsHide:true},(e,o)=>e?reject(e):resolve(JSON.parse(o).results[0].rapfi)));
 let line=[w,b,ms,data.mate?.winner||'?',data.mate?.total||'',data.move,data.ev,data.pv.join(' ')].join(',');console.log(line);output+=line+'\n';fs.writeFileSync('map/v121/opening_rapfi.csv',output);
 }catch(e){console.log('failed',w,e.message)}
 }
}
Promise.all(Array.from({length:6},loop));
