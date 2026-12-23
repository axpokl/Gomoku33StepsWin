'use strict';
const fs=require('fs'),ok=require('assert/strict'),dir='map/v87/';
const read=f=>fs.readFileSync(f,'utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const raw=read('map/v86/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi.csv'),res=read('map/v86/paths.csv');
const out=raw.map((r,i)=>({i,cap:+r[6],ply:+r[2],leaf:+r[7]===0,src:+r[1],path:res[i][3],d:0,count:0,ms:0,max:0,loss:false,ev:'',line:'',score:'',record:''}));
let calls=0,time=0,bad=0;
for(const f of ['rapfi','deep','extra']){
 const file=dir+f+'.csv';if(!fs.existsSync(file))continue;
 for(const [idx,r] of read(file).entries()){
  ok.equal(r.length,13);
  const id=+r[0],p=out[id],b=raw[id],d=+r[7],score=r[6],m=r[10],cap=+r[4];
  ok.equal(+r[1],p.ply);ok.equal(+r[2],p.cap);ok.equal(b[3]+'/'+b[4],r[3]);ok([33,p.cap].includes(cap));
  ok(/^[a-o](?:[1-9]|1[0-5])$/.test(m));ok(!r[3].match(/[a-o]\d+/g).includes(m));
  const aligned=m===r[12].split(' ')[0].toLowerCase();ok.equal(+r[11],+aligned);
  const t=aligned&&/^-M[1-9]\d*$/.test(score)?p.ply+Number(score.slice(2)):0;
  ok.equal(d,t>p.ply&&t<=cap&&t%2===1?t:0);
  if(!aligned&&score.includes('M'))bad++;
  if(aligned&&/^\+M\d+$/.test(score))p.loss=true;
  if(d&&(!p.d||d<p.d)){p.d=d;p.record=f+'.csv#'+(idx+2);p.ev=score;p.move=m}
  p.count++;p.ms+=+r[8];p.max=Math.max(p.max,+r[5]);p.score=score;p.line=f+'.csv#'+(idx+2);calls++;time+=+r[8];
 }
}
const csv=(f,cols,rows)=>fs.writeFileSync(dir+f+'.csv','\uFEFF'+cols+'\r\n'+rows.map(x=>x.join(',')+'\r\n').join(''));
for(const p of out){ok(p.count);if(p.loss){p.d=0;p.record='';p.ev='';p.move=''}}
const status=p=>p.loss?'出现白杀信号':!p.d?'未直接确认':p.d>p.cap?'超过原限':'符合';
const cols='编号,直接黑胜总手数,上限,类型,原库编号,路径,结论,最终杀分,白招,采用证据,查询次数,最大单次节点预算,累计毫秒,最近评分,最近证据';
const rows=a=>a.map(p=>[p.i,p.d||0,p.cap,p.leaf?'叶子':'父节点',p.src,p.path,status(p),p.ev,p.move||'',p.record,p.count,p.max,p.ms,p.score,p.line]);
const stats=[];
for(const [s,a] of [['父节点',out.filter(p=>!p.leaf)],['叶子',out.filter(p=>p.leaf)],['全部',out]]){
 const n=[s,a.length,...[p=>p.d,p=>p.d&&p.d<=p.cap,p=>p.d>p.cap,p=>!p.d,p=>p.loss].map(f=>a.filter(f).length)];stats.push(n);console.log(n.join(' '));
}
const pending=out.filter(p=>!p.d||p.d>p.cap);
console.log('pending',pending.length,pending.slice(0,12).map(p=>p.i));console.log({calls,ms:time,misaligned:bad});
if(!process.argv.includes('preview')){
 csv('direct',cols,rows(out));csv('direct_pending',cols,rows(pending));
 csv('direct_summary','类型,局面,黑胜不超过33,满足新版上限,超限,未直接确认,其中有白杀信号',stats);
}
module.exports=out;
