const fs=require('fs'),ok=require('assert/strict');
const read=name=>fs.readFileSync('map/v85/'+name+'.csv','utf8').trim().split(/\r?\n/).slice(1).map(x=>x.split(','));
const a=read('wl_v74_fix_h8_33_mono_fast_few_sym_same_fill'),seen=new Set();
function walk(i){
 if(seen.has(i))return;seen.add(i);const r=a[i];
 ok.equal(+r[8],0,'reachable missing '+i);
 for(const l of r[12].split(' ').filter(Boolean))walk(+l.split(':')[1]);
}
walk(0);
for(const [i,w,m,cap] of [[0,'h7','g7',31],[0,'g7','i7',33],[1080,'h9','g9',31],[3985,'j10','f6',27]]){
 const r=a[i],opts=[];
 for(const [t,v] of r[10].split(' | ').filter(Boolean).map(x=>x.split('=')))if(v.split(' ').includes(w))opts.push([r[9],+t]);
 for(const [x,y,t] of r[11].split(' ').filter(Boolean).map(s=>s.split(':')))if(w===x)opts.push([y,+t]);
 ok.deepEqual(opts,[[m,cap]]);console.log(i,w,m,cap);
}
ok(seen.has(1651)&&seen.has(1977));
const problems=read('branch_issues');
ok(problems.every(r=>r[0]==='其他'&&!seen.has(+r[1])));
ok(read('unresolved').length===0&&read('base_pending').length===0);
for(const r of read('branch_summary').slice(0,5)){ok.equal(r[3],r[4]);ok.equal(r[5],'0');ok.equal(r[6],'0')}
for(const i of [30490,2211,30603,30607])ok(!a.some(r=>+r[1]===i));
console.log('active original links',seen.size,'unreachable over limit',problems.length);
