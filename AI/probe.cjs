'use strict';
// Node.js 18+, Windows. Only stdout contains results. No map files are written.
const fs = require('node:fs'), path = require('node:path'), cp = require('node:child_process');
const root = __dirname;
const args = process.argv.slice(2);
function option(key, fallback) {
  const i = args.indexOf('--' + key);
  if (i < 0) return fallback;
  if (!args[i+1]) throw Error('Missing --' + key + ' value');
  return args.splice(i,2)[1];
}
const ms=Number(option('ms',1000)), white=option('white',null);
if(option('engine','rapfi')!=='rapfi') throw Error('Only Rapfi is installed');
if(!Number.isInteger(ms)||ms<50||ms>600000)throw Error('--ms must be 50..600000');
if(white!==null && !/^[a-o](1[0-5]|[1-9])$/i.test(white))throw Error('Expected one white reply, A1..O15');
function readRows(suffix) {
  const file=path.join(root,'..','map','wl_h8_blackleaf_fast_few_sym_same'+suffix+'.csv');
  // The first numeric and coordinate fields in this project are unquoted.
  const lines=fs.readFileSync(file,'utf8').trim().split(/\r?\n/);
  const names=lines.shift().split(',');
  return new Map(lines.map(line=>{
    const fields=line.split(',');
    return [fields[0],Object.fromEntries(names.map((k,i)=>[k,fields[i]]))];
  }));
}
function leaves(ids) {
  const boards=readRows(''), check=readRows('_vct');
  return ids.map(id=>{
    const b=boards.get(id), c=check.get(id);
    if(!b || !c || b.defenses!=='0' || b.source_index!==c.source_index || b.ply!==c.ply)
      throw Error('Not a matching leaf id: '+id);
    return {name:'leaf-'+id,black:b.black,white:b.white,localStatus:c.status,localBound:+c.total_bound||null};
  });
}
function splitStones(s) {
  if(s==='-')return [];
  const a=s.toLowerCase().match(/[a-o](?:1[0-5]|[1-9])/g)||[];
  if(a.join('')!==s.toLowerCase()) throw Error('Invalid coordinates: '+s);
  return a.map(c=>[c.charCodeAt(0)-97,+c.slice(1)-1]);
}
const coord=(x,y)=>String.fromCharCode(65+x)+(y+1);
function position(p){
  const b=splitStones(p.black),w=splitStones(p.white), diff=b.length-w.length;
  if(diff!==0 && diff!==1)throw Error('Black must have the same number as white or one more');
  const seen=new Map(), stones=[];
  for(let i=0;i<b.length;i++)for(const [m,color] of [[b[i],'B'],[w[i],'W']]){
    if(!m)continue;
    const [x,y]=m;
    if(seen.has(m.join()))throw Error('Duplicate stone '+m);
    seen.set(m.join(),color);
    stones.push({x,y,color});
  }
  for(const {x,y,color} of stones)for(const [dx,dy] of [[1,0],[0,1],[1,1],[1,-1]]){
    if([1,2,3,4].every(i=>seen.get([x+i*dx,y+i*dy].join())===color))
      throw Error('Game already ended: '+p.name);
  }
  return {...p,ply:stones.length,turn:diff?'W':'B',stones};
}
function run(p){
  const cwd=path.join(root,'Rapfi');
  const file=path.join(cwd,'pbrain-rapfi-windows-avx2.exe');
  const input=['START 15','INFO rule 0','INFO timeout_turn '+ms,'INFO time_left '+Math.max(60000,ms*50),'BOARD',
    ...p.stones.map(({x,y,color})=>[x,y,color===p.turn?1:2].join(',')),'DONE','END'];
  return new Promise(resolve=>{
    const child=cp.spawn(file,[],{cwd,windowsHide:true});
    const start=Date.now(),out={move:null,ev:null,pv:[],mate:null};
    let buf='',ready=false;
    const timer=setTimeout(()=>{out.error='process timeout';child.kill();},ms+12000);
    child.on('error',e=>out.error=e.message);
    child.stdin.on('error',e=>out.error=e.message);
    child.stderr.on('data',c=>process.stderr.write(c));
    child.stdout.setEncoding('utf8').on('data',c=>{
      const lines=(buf+c).split(/\r?\n/);buf=lines.pop();
      for(const line of lines){
        const score=/^MESSAGE .*\bev\s+(\S+)/.exec(line);
        if(score){
          out.ev=score[1];
          out.pv=line.match(/\bpv\s+(.+)/)?.[1].trim().split(/\s+/)??[];
        }
        if(/^(ERROR|UNKNOWN)\b/.test(line))out.error=line;
        if(!ready && line==='OK'){
          ready=true;
          child.stdin.write(input.slice(1,-1).join('\n')+'\n');
        }
        const move=/^(\d+),(\d+)$/.exec(line.trim());
        if(move && !out.move){
          const x=+move[1],y=+move[2];
          if(x>=15||y>=15||p.stones.some(m=>m.x===x&&m.y===y))out.error='illegal move';
          out.move=coord(x,y);
          child.stdin.end('END\n');
        }
      }
    });
    child.on('close',code=>{
      clearTimeout(timer);
      out.elapsedMs=Date.now()-start;
      if(code!==0 || !out.move) out.error??='exit '+code+' or missing move';
      if(out.error)process.exitCode=1;
      const mate=out.ev?.match(/^([+-])M(\d+)$/);
      if(!out.error && mate){
        const winner=mate[1]==='+'?p.turn:(p.turn==='B'?'W':'B');
        const plies=Number(mate[2]), total=p.ply+plies;
        out.mate={winner,plies,total,blackBy33:winner==='B' && total<=33};
      }
      resolve(out);
    });
    child.stdin.write('START 15\n');
  });
}
async function main(){
  let jobs;
  if(args[0]==='leaf'&&args.length>1)jobs=leaves(args.slice(1));
  else if(args[0]==='board'&&args.length===3&&white===null)jobs=[{name:'custom',black:args[1],white:args[2]}];
  else throw Error('Usage: run.cmd leaf ID ... [--white H10] [--ms 1000] | run.cmd board BLACK WHITE [--ms 1000]');
  const results=[];
  for(const job of jobs){
    const leaf=position(job);
    if(white!==null && leaf.turn!=='W')throw Error('Not white to move');
    const p=white===null?leaf:position({...job,white:job.white+white,whiteReply:white.toUpperCase()});
    const {stones,...result}=p;
    result.rapfi=await run(p);
    results.push(result);
  }
  console.log(JSON.stringify({ms,results},null,2));
}
main().catch(e=>{console.error(e.message);process.exitCode=1;});
