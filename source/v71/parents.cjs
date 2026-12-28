const fs=require('fs'),base="map/v65-v68/wl_h8_blackleaf_fast_few_sym_same_plus2_plus2",read=s=>fs.readFileSync(base+s+".csv","utf8").trim().split(/\r?\n/).slice(1).map(x=>x.split(","));
let r=read("_rapfi_added_pending"),a=new Set(read("_rapfi_added").map(x=>x[0])),v=read("_vct71_pending");
let ids=read('_rapfi_parents'),baseRows=read(''),mis=new Set(r.map(x=>x[0]));
let counts={};for(let x of v){if(!a.has(x[0]))throw Error("missing reference");let y=counts[x[1]]??=[0,0,0,0];y[0]++;y[1]+=+(x[5]=='LIMIT');y[2]+=+(x[6]>33);y[3]+=+mis.has(x[0]);}
let rows=ids.map((x,k)=>{let z=counts[x[0]]??[0,0,0,0],n=+baseRows[k][2];if(x[0]!=baseRows[k][0])throw Error('alignment');return [x[0],x[1],x[2],n,n-z[0],...z,x[3],x[4],x[5],x[12]]}).sort((a,b)=>b[5]-a[5]||a[0]-b[0]);
console.log(rows.slice(0,2),rows.reduce((s,x)=>s+x[4],0),new Set(v.filter(x=>mis.has(x[0])).map(x=>x[1])).size);
fs.writeFileSync(base+'_by_parent.csv','id,previous_parent_id,ply,legal_white,strict_33,pending,limit,over_33,rapfi_added_pending,parent_ev,parent_rapfi_total,parent_rapfi_status,game_path\n'+rows.map(x=>x.join(',')).join('\n')+'\n');
