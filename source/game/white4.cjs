// Run from the repository root after pack.cpp. Only evaluate the black move in the book.
const fs=require('fs'),cp=require('child_process'),file=fs.readFileSync('map/v121/game.book');
const coord=z=>String.fromCharCode(65+z%15)+(1+Math.floor(z/15));
let jobs=[],rows=['opening,white2,black3,white4,black5,bound,rapfi_winner,rapfi_total,ev,reply'];
for(let off=8;off<file.length;){
 const id=file.readUInt32LE(off),len=file.readUInt32LE(off+4);
 off+=8;const b=file.subarray(off,off+len);off+=len;
 if(![1977,1080].includes(id))continue;
 let k=2,m=Array(225).fill(b[0]),cap=Array(225).fill(b[1]);
 for(const a of [m,cap])for(let r=b[k++];r-->0;)a[b[k++]]=b[k++];
 for(let z=0;z<225;z++)if(cap[z]>31)jobs.push([id===1977?'Hua':'Pu',id===1977?'H7':'G7',id===1977?'G7':'I7',coord(z),coord(m[z]),cap[z]]);
}
async function worker(){
 for(;;){
 let task=jobs.shift();if(!task)return;let [op,w,b,v,t]=task;
 try{
 const r=await new Promise((res,rej)=>cp.execFile(process.execPath,['AI/probe.cjs','board','H8'+b+t,w+v,'--ms','22000'],{windowsHide:true},(e,o)=>e?rej(e):res(JSON.parse(o).results[0].rapfi)));
 rows.push([...task,r.mate?.winner||'?',r.mate?.total||'',r.ev,r.move].join(','));
 }catch(e){rows.push([...task,'?','','error',''].join(','))}
 fs.writeFileSync('map/v121/opening_white4.csv',rows.join('\n')+'\n');
 }
}
console.log('defenses',jobs.length);Promise.all(Array.from({length:12},worker));
