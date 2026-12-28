'use strict';
const fs=require('fs'),ok=require('assert/strict'),dir='map/v74/check/',v='map/v74/wl_v74_h8_33_mono_fast_few';
function read(f){return fs.readFileSync(f+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(s=>s.split(','))}
const base=read(v+'_sym_same'),paths=read(v+'_paths');
ok.equal(base.length,2747);
function point(s){ok.match(s,/^[a-o]([1-9]|1[0-5])$/);return s.charCodeAt(0)-97+15*(+s.slice(1)-1)}
function sign(b,w){return [b,w].map(c=>c.slice().sort((x,y)=>x-y).join('.')).join('/')}
function rot(p,t){let x=p%15,y=Math.floor(p/15);if(t&1)[x,y]=[y,x];return (t&2?14-x:x)+15*(t&4?14-y:y)}
function coord(i){return String.fromCharCode(97+i%15)+(Math.floor(i/15)+1)}
const index=new Map();
for(const r of paths){if(!index.has(r[1]))index.set(r[1],[]);index.get(r[1]).push(r[2].split(' ').map(point))}
function path(r){
 const bb=[3,4].map(i=>(r[i].match(/[a-o]\d+/g)||[]).map(point));
 const key=sign(...bb);
 for(const p of index.get(r[1])||[])for(let t=0;t<8;t++){
  const m=p.map(z=>rot(z,t));
  if(sign(m.filter((_,i)=>!(i%2)),m.filter((_,i)=>i%2))===key){
   ok.equal(m.length,+r[2]);ok.equal(new Set(m).size,m.length);ok.equal(m[0],112);
   return m.map(coord).join(' ').toUpperCase()
  }
 }
 throw Error('No H8 path for '+r[0])
}
const all=base.map((r,i)=>{ok.equal(+r[0],i);return {id:i,ply:+r[2],cap:+r[6],type:+r[7]?'父节点':'叶子',path:path(r),a:[],v:[]}});
for(const name of ['rapfi','deep','vct']){
 const ai=name!=='vct';
 for(const r of read(dir+name)){
  ok.equal(r.length,13);
  const i=+r[0],u=all[i],b=base[i],t=+r[4],d=+r[7];
  ok.equal(r[3],b[3]+'/'+b[4]);ok.equal(u.ply,+r[1]);ok.equal(u.cap,+r[2]);ok(t===33||t===u.cap);
  if(ai){
   point(r[10]);ok(!(r[3].match(/[a-o]\d+/g)||[]).includes(r[10]));
   const first=r[12].split(' ')[0].toLowerCase();
   ok.equal(+(first===r[10]),+r[11]);
   let want=0;
   if(/^-M\d+$/.test(r[6])&&+r[11]){
    const n=+r[6].slice(2);if(n>=2&&n%2===0&&n+u.ply<=t)want=n+u.ply;
   }
   ok.equal(want,d)
  }else ok.equal(!!d,['VCF','VCT'].includes(r[6]));
  if(d)ok(d>u.ply&&d<=t&&d%2===1);
  (ai?u.a:u.v).push({d,score:r[6],ms:+r[8],target:t,nodes:+r[5]})
 }
}
function best(a){return a.filter(x=>x.d).sort((a,b)=>a.d-b.d)[0]}
function sum(a){return a.reduce((s,x)=>s+x.ms,0)}
for(const u of all){
 ok(u.a.length&&u.v.length);
 u.ai=best(u.a)?.d||0;u.strict=best(u.v)?.d||0;
 u.conflict=u.a.some(x=>/^\+M/.test(x.score));
 if(u.conflict)u.ai=0;
 u.reason=u.conflict?'引擎报白胜，需复查':!u.ai?'未报33手内黑杀':u.ai>u.cap?'满足33手，超过原限':'满足原限'
}
const headers='编号,原库编号,类型,H8路径,已下手数,原限,引擎黑胜总手数,引擎结论,引擎最近评分,批量搜索次数,批量累计毫秒,严格算杀,严格总手数,严格满足原限,严格累计毫秒,一秒内严格通过33,一秒内严格满足原限';
function write(name,values){fs.writeFileSync(dir+name+'.csv','\uFEFF'+headers+'\r\n'+values.map(u=>[u.id,base[u.id][1],u.type,u.path,u.ply,u.cap,u.ai||'',u.reason,u.a.at(-1).score,u.a.length,sum(u.a),best(u.v)?.score||'未证',u.strict||'',u.strict&&u.strict<=u.cap?1:0,sum(u.v),+u.v.some(x=>x.d&&x.ms<=1000),+u.v.some(x=>x.d&&x.d<=u.cap&&x.ms<=1000)].join(',')).join('\r\n')+'\r\n')}
write('results',all);write('pending',all.filter(u=>!u.ai||u.ai>u.cap));
const counts=[];
for(const type of ['父节点','叶子','全部']){
 const a=all.filter(u=>u.type===type||type==='全部');
 const row=[type,a.length,...[u=>u.ai,u=>u.ai&&u.ai<=u.cap,u=>!u.ai,u=>u.strict,u=>u.strict&&u.strict<=u.cap,u=>!u.strict,u=>u.conflict].map(f=>a.filter(f).length)];
 counts.push(row);console.log(row.join(' | '));
}
for(const u of all.filter(u=>!u.ai||u.ai>u.cap))console.log(u.id,u.type,u.path,u.cap,u.ai,u.strict,u.a.at(-1).score);
for(const tag of ['a','v']){
 const jobs=all.flatMap(u=>u[tag]);console.log(tag,jobs.length,sum(jobs),Math.max(...jobs.map(r=>r.ms)))
}
console.log('strict by type',all.filter(u=>best(u.v)?.score==='VCF').length,all.filter(u=>best(u.v)?.score==='VCT').length)

const line=(r)=>'| '+r.join(' | ')+' |';
const md=[
 '# v74 原局面复算',
 '',
 '仅检查原有的 2,747 个黑棋落子后局面，均轮到白走。没有加招，没有更改节点手数，也没有回标父节点。原限是各局面在 v74 标注的获胜总手数。',
 '',
 '| 范围 | 总数 | Rapfi ≤33 | Rapfi 满足原限 | 未报 ≤33 | 本地回放 ≤33 | 本地回放满足原限 | 本地未证 ≤33 | 引擎报白杀 |',
 '|---|---:|---:|---:|---:|---:|---:|---:|---:|',
 ...counts.map(line),'',
 'Rapfi 与本地回放分开统计，不能相加。已下手数与剩余杀法之和不得超过对应上限。普通评分或超时不能判为白胜。父节点在这里是直接算杀，尚未验证通往它的全部路径和所有白防。',
 '',
 '## 没有达到原谱限额的局面',
 '',
 '| 编号 | 类型 | 走子顺序 | 原限 | Rapfi 最佳黑胜总手数 |',
 '|---:|---|---|---:|---:|',
 ...all.filter(u=>!u.ai||u.ai>u.cap).map(u=>line([u.id,u.type,u.path,u.cap,u.ai||'未报出'])),'',
 '## 复核依据',
 '',
 '- [逐点结果](results.csv) 给出路径、成绩、限额和用时。[缺口清单](pending.csv) 仅列 Rapfi 未达到原限的项目。严格验证缺口请在逐点结果中筛选“严格满足原限”为 0 的行。',
 '- 叶子中，'+all.filter(u=>u.type==='叶子'&&u.v.some(x=>x.d&&x.ms<=1000)).length+' 个至少有一次在 1 秒内通过 33 手算杀，'+all.filter(u=>u.type==='叶子'&&u.v.some(x=>x.d&&x.d<=u.cap&&x.ms<=1000)).length+' 个在 1 秒内同时满足原限。计时取单次本地搜索及回放，受机器负载影响。',
 '- [Rapfi 日志](rapfi.csv) 与 [长时搜索](deep.csv) 共 '+all.flatMap(u=>u.a).length+' 次查询，逐局用时相加为 '+(all.reduce((t,u)=>t+sum(u.a),0)/1000).toFixed(1)+' 秒。各局并行，累计用时不同于实际经过时间。预算不是实际访问的节点数。两份单独试算日志未计入批量时间。',
 '- [本地算杀日志](vct.csv) 包括 VCF 和 VCT。用项目根目录的 `check74.exe check` 可以直接复核 [本地证明](vct.proof)，无需启动引擎。详见[程序说明](../../../oldversion/v83/README.md)。',
 '',
 '当前结果不能证明 H8 全盘 33 手必胜。初始剪枝时排除的白防和原谱没有记录的白招仍待后续处理。'
];
fs.writeFileSync(dir+'README.md',md.join('\n')+'\n');
