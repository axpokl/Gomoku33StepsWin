#define FOCUSLIB
#include "survey.c"
#include "again.h"
static void extra104(void){
 remaining4();loadfixed();choicesfocus();
 Trace tr={0};tr.active=1;int accepted=0,best[3]={0},wins=0;
 for(int h=0;h<20;h++){
  char name[128],line[512],*v[24];sprintf(name,D4 "again_%02d.csv",h);FILE *f=openfile(name,"rb");
  sprintf(name,D4 "again_%02d.proof",h);FILE *pf=openfile(name,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==7);int t=atoi(v[0]);CHECK(t>=initial4&&t<nums4&&!direct4[t].total);
   Trial a=jobs4[t];Answer z={atoi(v[1]),atoi(v[2]),atoi(v[3]),atoi(v[6]),atoi(v[5]),atoi(v[4]),0};
   replay4(pf,&tr,t,a.w,a.b,a.ply,z.move,z.total,z.kind,z.us,z.tree);direct4[t]=z;tailfile4[t]=h;wins++;
  }CHECK(fgetc(pf)==EOF);done(pf);done(f);
  sprintf(name,D4 "special_%02d.csv",h);f=openfile(name,"rb");
  sprintf(name,D4 "special_%02d.proof",h);pf=openfile(name,"rb");
  sprintf(name,D4 "eval_%02d.csv",h);FILE *log=openfile(name,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==8);if(atoi(v[3]))continue;
   int id=atoi(v[0]),t=atoi(v[1]),m=atoi(v[2]),miss=atoi(v[4]),mx=atoi(v[5]);long at=atol(v[6]),end=atol(v[7]);
   CHECK(id>=0&&id<nf4&&tests4[id].t==t&&tests4[id].m==m&&ftell(pf)==at);
   Focus s=tests4[id];int j=++top4;CHECK(j<MAXB4&&j+NG<LIM4);src4[j]=(Source4){id,t,3,m,h,jobs4[t].depth,jobs4[t].weight,at,end};
   Vertex *p=raw4+j;p->to=calloc(N,4);CHECK(p->to);p->b=s.b;put(&p->b,0,m);p->ply=s.ply;p->active=1;
   for(int k=0;k<N-s.ply;k++){
    int w=get83(pf),v1=get83(pf),kind=get83(pf),d=get83(pf),us,tree;
    CHECK(w<N&&v1<N&&fread(&us,4,1,pf)==1&&fread(&tree,4,1,pf)==1&&!p->d[w]&&d>=s.ply+2&&d<=33&&d%2);
    Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w)&&free_at(&b,v1));
    if(kind==4){
     put(&b,0,v1);CHECK(!five(&b,0,v1)&&d>s.ply+2);int ok=0;
     while(fgets(line,sizeof line,log)){
      CHECK(fields76(line,v)==11);if(atoi(v[0])!=id*N+w||atoi(v[1])!=v1||atoi(v[6])!=d)continue;
      char *e;int move=atoi(v[7]);CHECK(atoi(v[2])==s.ply+2&&atoi(v[3])==33&&v[5][0]=='-'&&v[5][1]=='M'&&strtol(v[5]+2,&e,10)==d-s.ply-2&&!*e);
      CHECK(move==atoi(v[8])&&move>=0&&move<N&&free_at(&b,move));ok=1;break;
     }CHECK(ok);p->cost++;
    }else replay4(pf,&tr,id,w,b,s.ply+2,v1,d,kind,us,tree);
    p->d[w]=d;p->kind[w]=kind;p->m[w]=v1;if(p->mx<d)p->mx=d;
   }
   CHECK(p->cost==miss&&p->mx==mx&&ftell(pf)==end);int slot=t==147?0:t==800?1:2;
   int z=best[slot];if(!z||miss<raw4[z].cost||(miss==raw4[z].cost&&mx<raw4[z].mx))best[slot]=j;
   accepted++;
  }
  CHECK(fgetc(pf)==EOF);done(f);done(pf);done(log);
 }
 printf("second local=%d valid full plans=%d\n",wins,accepted);free(tr.v);
 for(int k=0;k<3;k++)if(best[k]){
  int j=best[k],t=src4[j].t;Vertex *q=raw4+j;
  if(k<2){
   int ix=0;for(int i=1;i<=top4;i++)if(src4[i].t==t&&!src4[i].origin)ix=i;
   CHECK(ix);Focus s=tests4[src4[j].id];Hole4 h=holes4[s.anchor];int w=h.w;Vertex *p=raw4+ix;
   Board b=p->b;put(&b,1,w);CHECK(same(&b,&s.b));p->active=1;p->m[w]=s.m;p->d[w]=q->mx;p->kind[w]=8;p->to[w]=j;p->mx=0;p->cost=q->cost;
   for(int x=0;x<N;x++)if(p->d[x]){CHECK(p->kind[x]>=1&&p->kind[x]<=8);if(p->d[x]>p->mx)p->mx=p->d[x];}
   one4[t]=ix;
  }else one4[t]=j;
  printf("special task=%d selected=%s cost=%d upper=%d\n",t,coord[src4[j].move],q->cost,q->mx);
 }
}
