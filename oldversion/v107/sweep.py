from pathlib import Path
s=Path('oldversion/v107')
def src(n):return (s/n).read_text('ascii')
def write(n,t):(s/n).write_text(t,encoding='ascii')
p=src('parallel.h').replace('offset7[41]','offset7[61]').replace('>=40','>=60').replace('parts==40','parts==60').replace('h<40','h<60').replace('offset7[40]','offset7[60]').replace('D7 "%s_', '"map/v107/refine/%s_').replace('h<20?"cut":"long"','h<20?"cut":h<40?"long":"wide"')
write('batch.h',p)
p=src('all.h').replace('#include "focus.h"','#include "hard.h"').replace('parallel.h','batch.h').replace('parallel7(40)','parallel7(60)').replace('h<40;h++','h<60;h++').replace('h<20?"map/v107/":D7','h<20?"map/v107/":h<40?"map/v107/refine/":D7').replace('c<x.weight&&m!=x.old','c<x.weight&&(m!=x.old||t>=28449)')
write('pool.h',p)
p=src('final.c').replace('map/v107/final/','map/v107/extended/').replace('"all.h"','"pool.h"')
p=p.replace('static int firstGap4', '''#undef JOB4
#define JOB4 720000
static Answer hits7[JOB4];
#define direct4 hits7
static int firstGap4''')
write('policy.c',p)
p=src('verify.c').replace('"final.c"','"policy.c"')
d=src('route.c')
route=d[d.index('static int from4'):].replace('int main(void){','static void paths7(void){').replace('SetProcessAffinityMask(GetCurrentProcess(),65535);load7();readchanges4();','').replace('"ranked.csv"','"priority.csv"').replace('fields76(line,v)==11','fields76(line,v)==9').replace('point(v[6])','point(v[4])').replace('atoi(v[5])','atoi(v[3])').replace('return 0;','return;')
init=r'''
 SetProcessAffinityMask(GetCurrentProcess(),65535);load7();group4();decide4();validate4();save4();
 free(choices4);free(refs4);free(patch4);free(origin4);
 memset(reach4,0,sizeof reach4);
 FILE *snapshot=openfile("map/v107/scratch_graph.bin","rb");int slot7,count7=0;
 while(fread(&slot7,4,1,snapshot)==1){
  CHECK(slot7>=0&&slot7<NG&&count7<649845);
  Vertex *p=g+slot7;CHECK(fread(p,sizeof *p,1,snapshot)==1);
  p->to=dest5+count7++*N;CHECK(fread(p->to,4,N,snapshot)==N);
 }
 CHECK(count7==649845);done(snapshot);
 for(int j=1;j<=top4;j++){int i=NG+j;g[i]=raw4[j];g[i].to=arena4+j*N;
  for(int w=0;w<N;w++)g[i].to[w]=raw4[j].to[w]?NG+raw4[j].to[w]:0;
 }
 readchanges4();start_cpu();count5();
'''
p=p.replace('#ifndef PATHLIB',route+'\n#ifndef PATHLIB').replace('SetProcessAffinityMask(GetCurrentProcess(),65535);load7();readchanges4();start_cpu();count5();',init)
p=p.replace('n,ok,hard);return 0;', 'n,ok,hard);paths7();return 0;')
assert init in p and 'paths7();' in p
write('sweep.c',p)
write('extended.c',src('play.c').replace('map/v107/final/','map/v107/extended/'))
write('extended.py',src('total.py').replace('map/v107/final','map/v107/extended'))
write('track.py',src('trace.py').replace('map/v107/final','map/v107/extended'))
write('check.py',src('cross.py').replace('map/v107/final','map/v107/extended').replace('len(seen)==9384 and n==18001 and len(need)==17913','len(seen)==len(list(rows("ranked.csv")))'))

