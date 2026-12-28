from pathlib import Path
S=Path('oldversion/v106')
old=S.parent/'v104'
s=(old/'hint.c').read_text().replace('#include "core.h"','#define LIBPROBE\n#include "../v104/probe.c"\n#undef D4\n#define D4 "map/v106/"')
s=s.replace('prime4();','''setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);
 FILE *f=openfile(D4 "early.csv","rb");char buf[512],*v[16];jobs4=calloc(JOB4,sizeof(Trial));CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){buf[strcspn(buf,"\\r\\n")]=0;CHECK(fields76(buf,v)==5);Trial *a=jobs4+nums4++;a->b=parse_board(v+3);a->old=point(v[2]);a->ply=atoi(v[1]);a->weight=atoi(v[0]);}
 done(f);''')
s=s.replace('||jobs4[t].weight<30','').replace('if(!a.depth||a.ply<5)continue;','').replace('Option opts[5]','Search *unused=NULL;Option opts[5]').replace('int move;','int move;').replace('int b=j==0?8000:a.weight>=1000?750000:a.weight>=100?210000:50000;', 'int b=j==0?20000:a.ply==3?1800000:a.ply==5?320000:90000;')
s=s.replace('launch(e);','Search *q=workspace();sprintf(fn,D4 "screen_%02d.csv",tid);FILE *check=openfile(fn,"wb");launch(e);').replace('CHECK(move<N&&free_at(&a.b,move));','''CHECK(move<N&&free_at(&a.b,move));
   Board z=a.b;put(&z,0,move);int seq[N],num=order4(q,z,seq),good=0,def=NONE,used=0;
   for(int h=0;h<num;h++){
    Board y=z;put(&y,1,seq[h]);Answer ans={0};
    if(five(&y,1,seq[h]))continue;
    if(reply4(q,y,a.ply+2,def,8,500,&ans)){
     good++;if(def==NONE)def=ans.move;if(ans.move==def)used++;
    }
   }
   fprintf(check,"%d,%d,%d,%d,%d,%d,%d,%d,%d\\n",t,b,a.old,move,a.ply,num,good,def,used);
''').replace('done(f);return 0;', 'done(f);done(check);release(q);return 0;')
(S/'opening.c').write_text(s)
import csv,re
from collections import Counter,defaultdict
def read(p):
 with open('map/'+p,encoding='utf-8-sig')as f:yield from csv.reader(f)
def key(moves):
 def tr(p,t):
  x,y=ord(p[0])-97,int(p[1:])-1
  if t&1:x,y=y,x
  return (14-x if t&2 else x)+15*(14-y if t&4 else y)
 return min(tuple(tuple(sorted(tr(p,t)for p in a))for a in (moves[::2],moves[1::2]))for t in range(8))
seen={};cost=Counter()
for r in list(read('v105/paths.csv'))[1:]:
 if r[1]!='11':continue
 p=r[4].split()
 for n in (3,5,7):
  k=key(p[:n-1]);seen[k]=p[:n];cost[k]+=int(r[3])
with open('map/v106/early.csv','w',newline='')as f:
 w=csv.writer(f);w.writerow(['weight','ply','old','black','white'])
 for k,c in cost.most_common():
  p=seen[k]
  if len(p)>3 and c<20:continue
  w.writerow([c,len(p),p[-1],''.join(p[:-1:2]),''.join(p[1::2])])
