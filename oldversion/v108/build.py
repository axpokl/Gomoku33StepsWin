from pathlib import Path
d=Path(__file__).resolve().parent
def prev(n):return (d.parent/'v107'/n).read_text()
def out(n,s):(d/n).write_text(s,encoding='ascii')
p=prev('policy.c').replace('#include "../v104/extensions.h"','#include "input.h"\nstatic int initial4;').replace('map/v107/extended/','map/v108/').replace('1419726','1454726').replace('NG+MAXB4','NG+MAXB4+1').replace('#define LIMITGROUP 7200000','#define LIMITGROUP 24000000').replace('#define LIMITEDGE 9000000','#define LIMITEDGE 32000000')
# Increase only the policy arrays, leaving the shared solver untouched.
p=p.replace('#undef D4','''#undef MAXB4
#define MAXB4 102000
static Source4 origins8[MAXB4];
#define src4 origins8
#undef D4''')
p=p.replace('#include "pool.h"','').replace('t>=initial4&&!direct4[t].total','!one4[t]&&!direct4[t].total')
p=p[:p.index('#ifndef MERGELIB')]
p=p.replace("int cnt=0;fputc(',',f);", "char buf8[8192],*s8=buf8;int cnt=0;*s8++=',';")
start=p.index("    if(cnt++)fputc(' ',f);")
end=p.index('  }fputc(10,f);',start)
p=p[:start]+"""    if(cnt++)*s8++=' ';
    for(int a=0;a<=ex;a++){const char *token=coord[a?p->m[w]:w];while(*token)*s8++=*token++;*s8++=':';}
    if(p->d[w]>=10)*s8++='0'+p->d[w]/10;
    *s8++='0'+p->d[w]%10;*s8++=':';*s8++='0'+p->kind[w];
    if(p->to[w])s8+=sprintf(s8,":%d",p->to[w]);
   }
   CHECK(s8-buf8<sizeof(buf8));*s8=0;fputs(buf8,f);
""" + p[end:]
p=p.replace(" for(int i=0;i<NG;i++)if(g[i].active&&count4",''' // Seed every legacy position whose white responses disagree under D4.
 FILE*seed8=openfile(D4 "legacy.csv","rb");char line8[256],*v8[10];CHECK(fgets(line8,sizeof line8,seed8));
 U*indexed8=calloc((size_t)NG*N,1);CHECK(indexed8);int loaded8=0;
 while(fgets(line8,sizeof line8,seed8)){
  CHECK(fields76(line8,v8)==6);int i=atoi(v8[3]),w=point(v8[4]);
  CHECK(i>=0&&i<NG&&g[i].active&&w<N&&g[i].d[w]);if(indexed8[i*N+w])continue;
  indexed8[i*N+w]=1;loaded8++;index4(add(boardhash4(g[i].b),1,w),i*N+w,g[i].ply+2,1,0);
 }done(seed8);CHECK(loaded8==88711);
 for(int i=0;i<NG;i++)if(g[i].active&&count4''').replace('if(g[i].d[w])index4(add(h,1,w),i*N+w,g[i].ply+2,0,0)','if(g[i].d[w]&&!indexed8[i*N+w])index4(add(h,1,w),i*N+w,g[i].ply+2,0,0)').replace('free(hashes4);','free(indexed8);free(hashes4);')
v=prev('extended.c')
a=v[v.index('static int read7'):v.index('int main')]
a+='static void base8(void){int *mem=dest5;\n'+v[v.index(' FILE *f=openfile'):v.index(' int size=')].replace('map/v107/scratch_graph','map/v108/scratch_graph').replace('LIM4','1419726').replace('L7','NG').replace('DIR7','PRE')+'}\n'
b=v[v.index('static U live7'):v.index('static int read7')].replace('L7','LIM4').replace('DIR7','D4')
b+='static void play8(void){int i;FILE*f;char row[32768],*v[32];\n'+v[v.index(' int size='):].replace('L7','LIM4').replace('if(g[i].active&&g[i].ply','if(reach4[i]&&g[i].ply').replace('DIR7','D4')
s=prev('sweep.c')
x=s[s.index('static U saved4'):s.index('#ifndef PATHLIB')]
x=x.replace('t<nums4','t<nums4').replace('int n=0,edges=0','int n=0,edges=0')
main='''int main(int argc,char**argv){
 CHECK(argc==2);load8(atoi(argv[1]));group4();decide4();validate4();save4();
 free(choices4);free(refs4);free(patch4);free(origin4);
 memset(reach4,0,sizeof reach4);memset(g,0,sizeof(Vertex)*LIM4);base8();copy8();
 readchanges4();play8();start_cpu();count5();
'''+s[s.index(' int n=0,ok=0,hard=0;'):s.rindex('#endif')]
out('merge.c',p+a+b+(d/'reader.h').read_text()+'\n'+x+main)
out('stats.py',prev('extended.py').replace('map/v107/extended','map/v108').replace('../../v106/optimized','../v107/extended').replace('40038','16792'))
out('check.py',prev('check.py').replace('max(hist)','max(hist,default=0)').replace('map/v107/extended','map/v108'))
