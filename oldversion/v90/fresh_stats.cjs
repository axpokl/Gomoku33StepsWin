const fs=require('node:fs'),readline=require('node:readline'),assert=require('node:assert/strict');
const dir='map/v90/variant/';
const files=fs.readdirSync(dir).filter(x=>/^leaf_status_\d+\.csv$/.test(x)).sort();
const sum=fs.readFileSync(dir+'leaf_summary.csv','utf8').trim().split(/\r?\n/)[1].split(',').map(Number);
const fresh=fs.readFileSync(dir+'fresh_summary.csv','utf8').trim().split(/\r?\n/)[1].split(',').map(Number);
const hist=Array.from({length:5},()=>[0,0,0]),limits=[1000,10000,50000,100000,Infinity];
let n=0,success=0,totalProof=0,ai=0,prior=0,missing=0,localSlowProof=0;
const out=fs.createWriteStream(dir+'fresh_pending.csv',{encoding:'utf8'});
out.write('layer,id,white,black,limit,local_total,rapfi_total,prior_total,verified_status,actual_references,bucket,record,fresh_us,fresh_stop\n');
(async()=>{
 for(const file of files){
  let first=true;const rl=readline.createInterface({input:fs.createReadStream(dir+file),crlfDelay:Infinity});
  for await(const line of rl){
   if(first){first=false;continue;}
   const r=line.split(',');assert.equal(r.length,18);let cap=+r[4],status=+r[8],kind=+r[12],d=+r[13],us=+r[14],stop=+r[17];
   assert(cap<=33&&cap%2===1);n++;
   if(status>=1&&status<=3){assert(+r[5]>0&&+r[5]<=cap);totalProof++;}
   else if(status===4){assert(+r[6]>0&&+r[6]<=cap);ai++;}
   else if(status===5){assert(+r[7]>0&&+r[7]<=cap);prior++;}
   else missing++;
   const b=limits.findIndex(t=>us<=t);hist[b][0]++;
   if(kind){assert(d>0&&d<=cap&&us<=100000&&!stop);hist[b][1]++;success++;}
   else{assert(!d);hist[b][2]++;if(status>=1&&status<=3)localSlowProof++;
    if(!out.write([...r.slice(0,12),r[14],r[17]].join(',')+'\n'))await new Promise(resolve=>out.once('drain',resolve));
   }
  }
 }
 out.end();await new Promise((resolve,reject)=>{out.on('finish',resolve);out.on('error',reject)});
 assert.equal(n,sum[0]);assert.equal(success,fresh[1]+fresh[2]+fresh[3]);assert.equal(totalProof,sum[2]);assert.equal(ai,sum[6]);assert.equal(prior,sum[7]);assert.equal(missing,sum[8]);assert.equal(n-success,fresh[0]+fresh[4]+fresh[5]);
 const buckets=['<=1ms','1-10ms','10-50ms','50-100ms','>100ms'];
 fs.writeFileSync(dir+'fresh_timing.csv','range,all,success,failed\r\n'+hist.map((r,i)=>[buckets[i],...r].join(',')).join('\r\n')+'\r\n');
 fs.writeFileSync(dir+'fresh_compare.csv','all,fresh_100ms,local_certificate_100ms_including_fresh,local_certificate_but_fresh_failed,new_Rapfi,prior_hybrid,unverified\r\n'+[n,success,totalProof,localSlowProof,ai,prior,missing].join(',')+'\r\n');
 console.log({n,success,totalProof,localSlowProof,ai,prior,missing,hist});
})().catch(e=>{console.error(e);process.exit(1)});
