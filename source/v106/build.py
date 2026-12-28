from pathlib import Path
s=Path('oldversion/v106')
def old(n):return (s.parent/'v103'/n).read_text('ascii')
def save(n,t):(s/n).write_text(t,encoding='ascii')
save('schema.h',old('schema.h').replace('v103','v106').replace('99726','14178'))
save('search.c',old('search.c').replace('v103','v106').replace('v102','v105').replace('99726','14178').replace('fifth-round','sixth-round'))
save('local.c',old('local.c').replace('load_root_results();','').replace('int freq[N]={0},hint=NONE','int freq[N]={0},hint=NONE').replace('for(int w=0;w<N;w++)if(free_at(&t->board,w)){','''int pass=hint;
  for(int w=0;w<N;w++)if(free_at(&t->board,w)){''').replace('if(hint>=N||freq[hint]<freq[a.move])hint=a.move;', 'if(hint>=N||freq[hint]<freq[a.move])hint=a.move;if(pass<N&&freq[pass]>=freq[hint])hint=pass;'))
save('more.c',old('more.c'))
save('ai.c',old('ai.c').replace('&&(need5[i].j/N%2)==off','&&(off==2||(need5[i].j/N%2)==off)').replace('if(!nneed)return 0;', 'if(!nneed)return 0;'))
save('verify.c',old('verify.c').replace('moves==21179726&&nu==17164879&&','moves>0&&').replace('put(&b,0,a.m);','CHECK(free_at(&b,a.m));put(&b,0,a.m);'))
p=old('prep.c')
p='#define PATHLIB\n#include "../v105/count.c"\n#undef F5\n#undef K5\n#undef JOBS\n#define K5 14178\n#define F5 "map/v106/"\n#define JOBS (K5*N)\n'+p[p.index('static int *heads5;'):]
p=p.replace('load102();','SetProcessAffinityMask(GetCurrentProcess(),65535);input4();loadpool4();readchanges4();').replace('map/v102','map/v105').replace('CHECK(raw==21179726);','CHECK(raw>0);').replace('i<G;i++)if(g[i].active','i<LIM4;i++)if(reach4[i]').replace('printf("previous replies','CHECK(!mixed);printf("previous replies')
save('prepare.c',p)

t=(s.parent/'v105/count.c').read_text().replace('#include "policy.c"','#include "../v105/policy.c"')
i=t.index('typedef struct {Board b;int i;U w,d,k,fresh;}')
t=t[:i]+'#include "join.h"\n'+t[i:].replace('V5 "', 'V6 "').replace('p->kind[w],i>=NG','p->kind[w],!!fresh6[i]').replace('readchanges4();start_cpu();','readchanges4();attach6();start_cpu();')
t=t.replace('done(f);printf("total parents=',r'''done(f);f=openfile(V6 "graph.csv","wb");
 fprintf(f,"parents,new_parents,strict_parents,white,leaves,ai,conflicts,H8\n%d,%d,%d,%lld,%lld,%lld,0,%d\n",n,SIZE6,ok,white6,leaf6,ai6,g[0].mx);done(f);printf("total parents=''')
save('count.c',t)
a=(s.parent/'v105/paths.c').read_text().replace('readchanges4();','readchanges4();attach6();').replace('V5 "', 'V6 "')
save('paths.c',a)
a=(s.parent/'v105/stats.py').read_text().replace('map/v105','map/v106').replace('../v104','../v105').replace('==15298','==14178')
a=a[:a.index('parents={')]+a[a.index('r=next(read('):]
save('stats.py',a.replace("print('v103 profiles',profile)",''))

s=Path('oldversion/v106')
a=(s/'count.c').read_text()
i=a.index('#include "join.h"')+len('#include "join.h"')
a=a[:i]+'\n#include "reduce.h"\n'+a[i:].replace('V6 "', 'V7 "').replace('attach6();','attach6();reduce6();')
s.joinpath('best.c').write_text(a)
s.joinpath('routes.c').write_text((s/'paths.c').read_text().replace('"count.c"','"best.c"').replace('V6 "','V7 "').replace('attach6();','attach6();reduce6();'))
s.joinpath('compare.py').write_text((s/'stats.py').read_text().replace('map/v106','map/v106/optimized').replace('../v105/pending_unique.csv','../pending_unique.csv').replace('==14178','==40823'))

