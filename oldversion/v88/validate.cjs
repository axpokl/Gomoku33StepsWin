const fs=require('fs'),assert=require('assert/strict'),base='map/v88/variant/';
const read=f=>fs.readFileSync(base+f+'.csv','utf8').trimEnd().split(/\r?\n/).slice(1).map(s=>s.split(','));
const r=read('routes'),a=read('wl_v87_reselected'),p=read('parents'),e=read('wl_v87_fill_vct1s_wb1'),s=read('summary')[0].map(Number),u=read('rollup');
const idx=new Map(p.map(x=>[x[0],x])),ref=new Map(e.map(x=>[x[0],x])),used=new Set();
let nested=0,full=0,links=0,real=0,def=0,rep=0;
for(const x of a){assert(x[9]&&!x[9].includes(' '));links+=x[12]?x[12].split(' ').length:0;full+=+x[7];assert.equal(+x[8],0)}
for(const [i,w,m,t,k,j,path,isdef,live] of r){
 let q=a[i],v=ref.get(j);assert(v&&v[1]===k&&v[0]===j&&+live===1);let d;
 for(const z of q[10].split(' | ')){const [n,ws]=z.split('=');if(ws.split(' ').includes(w)){assert.equal(m,q[9]);d=+n;}}
 if(!d){let x=q[11].split(' ').find(c=>c.split(':')[0]===w).split(':');assert.equal(x[1],m);d=+x[2]}
 assert(+v[3]<=d&&d<=+q[5]);assert.equal(+(m===q[9]),+isdef);used.add(j);nested+=+isdef;
}
assert.equal(links,7173);assert.equal(used.size,p.length);assert.equal(e.length,p.length);
for(let l of e){
 const [i,id,cap,d,n,m,list,extra]=l,b=idx.get(i);assert(b&&b[1]===id&&b[3]===cap&&b[4]===n&&b[6]==='0');assert(+d<=+cap&&+cap<=33);assert.equal(m,b[8]);
 let z=list.split(' ').length,y=extra?extra.split(' ').length:0;
 assert.equal(z+y,+n);assert.equal(z,+b[9]);real+=+n;def+=z;rep+=+b[12]
}
assert.equal(u.length,6554);assert(u.every(b=>b[3]==='0'&&+b[6]<=+b[2]&&+b[6]>0));assert.equal(+u.find(b=>b[0]==='0')[6],33);
assert.equal(real,s[2]);assert.equal(def,s[8]);assert.equal(nested,s[10]);assert.equal(read('pending').length,0);
const result={baseRows:a.length,baseEdges:full,links,extraRows:p.length,attached:r.length,real,def,nested,rep,defaultsPct:def/real*100,root:33};
console.log(result)
