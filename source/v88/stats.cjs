const fs=require("fs"),assert=require("node:assert/strict"),base='map/v88/';
function read(p){return fs.readFileSync(p+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(r=>r.split(','))}
let by=Array.from({length:5},()=>Array(7).fill(0)),sp=0,sid=0,st=0,it=0,names=['未找到','成五','VCF','VCT','超时'];
const list=fs.readFileSync(base+'leaves.csv','ascii').trimEnd().split(/\r?\n/);
for(let k=1;k<list.length;k++){
 const [id,i,w,m,t,p,c,num,kind,d,n,us,vis,timeout]=list[k].split(',').map(Number);
 assert.equal(id,k+6554);assert(kind||!d);if(kind)assert(!timeout&&d<=c&&us<=1000000&&n>0);
 const z=by[timeout?4:kind];z[0]++;z[1]+=num;z[2]+=us;z[3]+=vis;z[4]+=n;z[5]=Math.max(z[5],us);z[6]=Math.max(z[6],n);
 if(kind&&us>sp){sp=us;sid=id}if(n>st){st=n;it=id}
}
const out=(f,h,l)=>fs.writeFileSync(base+f+'.csv','\uFEFF'+h+'\r\n'+l.map(r=>r.join(',')).join('\r\n')+'\r\n');
out('timing','结果,去重叶子,实际路径,累计微秒,搜索黑节点,证明树节点,最大微秒,最大树节点',by.map((a,i)=>[names[i],...a]));
const sum=read(base+'summary')[0].map(Number),parents=read(base+'parents'),routes=read(base+'routes');
const maps=read('map/v87/supplement'),old=new Map(maps.map(r=>[r[0]+r[2],r]));
const timedout=new Set(),uses=new Set(),other=new Set(),admitted=new Set();
for(const r of routes){
 const k=+r[4],x=list[k-6554].split(',').map(Number);
 assert(!x[8]);if(x[13])timedout.add(k);uses.add(k);
 if(+r[8])admitted.add(k);
 const rec=old.get(r[0]+r[1]);if(!rec)other.add(k);else assert.equal(rec[3],r[2]);
}
assert.equal(uses.size,by[0][0]+by[4][0]);assert.equal(uses.size,parents.length);
assert.equal(admitted.size,sum[1]);assert.equal(timedout.size,by[4][0]);
let white=0,gaps=0,legal=0,activated=0,one=0,two=0;
for(const r of parents){
 let [i,id,,cap,n,a,l,d,,freq,prior,local,rap,ok]=r.map(Number);
 assert(d<=cap&&cap<=33&&n===a+l&&prior+local+rap===a&&freq<=a&&ok===+(l===0));
 white+=a;gaps+=l;legal+=n;activated+=ok;if(l===1)one++;if(l===2)two++;
}
assert.deepEqual([activated,legal,white,gaps],[sum[1],sum[2],sum[3],sum[4]]);
console.log({sum,one,two,sp,sid,st,it,oldLocal:other.size,by});
