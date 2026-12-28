const fs = require('node:fs');
const readline = require('node:readline');
const assert = require('node:assert/strict');
const dir = 'map/v89/';
const columns = 'id,origin,parent,white,black,transform,ply,limit,base_uses,expansion_uses,internal_tight,kind,total,proof_nodes,us,search_nodes,stop';
const graph = fs.readFileSync(dir+'graph.csv','utf8').trim().split(/\r?\n/)[1].split(',').map(Number);
const delays = new Uint32Array(graph[7]);
const wins = new Uint32Array(graph[7]);
const kinds = ['not_found','five','VCF','VCT','timeout','node_limit'];
const groups = ['base_only','expansion_only','both','internal_tight'];
const stats = groups.map(() => ({n:0,a:[0,0,0,0,0,0],base:0,extra:0,us:0,work:0,tree:0}));
const fast = [0,0,0,0,0,0,0], slowWin = [0,0,0,0,0,0,0];
const limits = [1000,10000,100000,250000,500000,1000000,Infinity];
let count=0,good=0,failed=0,real=0,maxSuccess=0;
(async () => {
 for (const chunk of fs.readdirSync(dir).filter(x => /^leaves_\d+\.csv$/.test(x)).sort()) {
  const rl = readline.createInterface({input:fs.createReadStream(dir+chunk),crlfDelay:Infinity});
  let first=true;
  for await (const line of rl) {
   if(first){assert.equal(line,columns);first=false;continue;}
   const r=line.split(',');
   assert.equal(r.length,17);
   const [ply,cap,oldUses,newUses,tight,kind,total,tree,us,work,stop]=r.slice(6).map(Number);
   assert(cap>=ply&&cap<=33&&cap%2===1&&ply%2===1);
   const group=tight?3:oldUses&&newUses?2:oldUses?0:1;
   const s=stats[group],k=kind||(!stop?0:stop===1?4:5);
   s.n++;s.a[k]++;s.base+=oldUses;s.extra+=newUses;s.us+=us;s.work+=work;s.tree+=tree;
   if(!tight)real+=oldUses+newUses;
   delays[count++]=us;
   const bucket=limits.findIndex(t=>us<=t);fast[bucket]++;
   if(kind){
    assert(total>=ply&&total<=cap&&total%2===1&&tree>0&&us<=1000000&&stop===0);
    wins[good++]=us;slowWin[bucket]++;maxSuccess=Math.max(maxSuccess,us);
   }else{assert(total===0&&tree===0);failed++;}
  }
 }
 assert(count===graph[7]&&real===graph[5]&&count===good+failed);
 delays.sort();const sortedWins=wins.subarray(0,good);sortedWins.sort();
 const percentile = (values,p) => values[Math.max(0,Math.ceil(values.length*p/100)-1)];
 const csv = (name,head,rows) => fs.writeFileSync(dir+name+'.csv',head+'\r\n'+rows.map(r=>r.join(',')).join('\r\n')+'\r\n');
 csv('by_origin','origin,unique,'+kinds.join(',')+',base_references,expansion_references,sum_us,search_nodes,proof_nodes',stats.map((s,i)=>[groups[i],s.n,...s.a,s.base,s.extra,s.us,s.work,s.tree]));
 const perc=[50,75,90,95,99,99.9,100].map(p=>[p,percentile(delays,p),percentile(sortedWins,p)]);
 csv('percentiles','percentile,all_us,successful_us',perc);
 console.log({count,good,failed,real,maxSuccess,fast,slowWin,perc,stats});
})().catch(e=>{console.error(e);process.exit(1)});
