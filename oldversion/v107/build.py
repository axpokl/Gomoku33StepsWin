from pathlib import Path
S=Path('oldversion/v107')
def old(name):return (S.parent/'v104'/name).read_text('ascii')
def put(n,x):(S/n).write_text(x,encoding='ascii')
p=old('policy.c').replace('#include "extensions.h"','''#include "../v104/extensions.h"
#undef D4
#undef LIM4
#undef NG
#define D4 "map/v107/"
#define NG 1419726
#define LIM4 (NG+MAXB4)''')
p=p[:p.index('static void loadpool4')]+'#include "loader.h"\n'+p[p.index('static Board origboard4'):]
p=p.replace('s.origin==3?"special":s.origin?"sub":"cover"','"plan"')
p=p[:p.index(' f=openfile(D4 "impact.csv"')]+r'''
 printf("edits=%d replacement=%d\n",nedit,nbranch);
}
#ifndef MERGELIB
int main(void){SetProcessAffinityMask(GetCurrentProcess(),65535);load7();group4();decide4();validate4();save4();return 0;}
#endif
'''
p=p.replace('firstGap4[a.j]<13','firstGap4[a.j]<15')
put('merge.c',p)
p=old('count.c').replace('#include "policy.c"','#include "merge.c"').replace('input4();loadpool4();','load7();')
p=p.replace('reach4[0]=1;int count=',r'''FILE *links=openfile(D4 "bounds.csv","wb");fputs("parent,white,child,before,after\n",links);
 reach4[0]=1;int count=''').replace('p->d[w]=g[j].mx;',r'''if(p->d[w]!=g[j].mx)fprintf(links,"%d,%s,%d,%d,%d\n",i,coord[w],j,p->d[w],g[j].mx);p->d[w]=g[j].mx;''').replace('printf("checked parents=', 'done(links);printf("checked parents=')
put('count.c',p)
put('paths.c',old('paths.c').replace('input4();loadpool4();','load7();'))
p=(S.parent/'v106/stats.py').read_text().replace('map/v106','map/v107').replace('../v105/','../v106/optimized/').replace('==14178','==40038')
put('stats.py',p)

