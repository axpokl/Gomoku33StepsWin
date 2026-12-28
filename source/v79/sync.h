#pragma once
#include "base.h"
#include "../v78/compact.h"
typedef struct {int p,from,to,prior,lim,n; U w,was,now;} Delta79;
static Delta79 deltas[210000];
static volatile LONG count79,ok79,seenjobs79;
static int alive79[MAXID],total79[MAXID],known79[MAXID];
static void change79(int i,Answer olda,Answer a,int n){
 int j=InterlockedIncrement(&count79)-1;CHECK(j<210000);
 deltas[j]=(Delta79){i,olda.type==CHILD?olda.ref:-1,a.type==CHILD?a.ref:-1,olda.limit,a.limit,n,olda.w,olda.b,a.b};
}
static int cmpdelta(const void *x,const void *y){
 const Delta79 *a=x,*b=y;return a->p==b->p?(int)a->w-b->w:a->p-b->p;
}
static int maximum79(int a,int b){return a>b?a:b;}
static void back79(int i){
 if(alive79[i]){CHECK(alive79[i]==2);return;}
 alive79[i]=1;State77 *s=state[i];CHECK(s);
 U used[N]={0};int remap[N],nt=0,need=0,max=0,all=1;
 for(int j=0;j<s->used;j++){
  Answer *a=s->edge+j;int d=0;
  if(a->type==CHILD){
   back79(a->ref);a->limit=state[a->ref]->limit;d=total79[a->ref];
   max=maximum79(max,known79[a->ref]);
  }else if(a->type==CERT){
   used[a->ref]=1;d=a->limit=s->pkt[a->ref].d;
  }else if(a->type==DONE5)d=a->limit=s->depth+2;
  else CHECK(a->type==GAP);
  CHECK(a->limit<=33&&a->limit>=s->depth+2);
  need=maximum79(need,a->limit);max=maximum79(max,d);all&=!!d;
 }
 for(int j=0;j<s->nt;j++)if(used[j]){remap[j]=nt;s->pkt[nt++]=s->pkt[j];}
 for(int j=0;j<s->used;j++)if(s->edge[j].type==CERT)s->edge[j].ref=remap[s->edge[j].ref];
 s->nt=nt;
 /* A partial budget is not a proved win. Raise all incoming edges even for shared children. */
 s->limit=all?max:maximum79(s->limit,need);known79[i]=max;total79[i]=all?max:0;
 CHECK(s->limit>=need&&s->limit<=33);alive79[i]=2;
}
static void publish79(const char *prefix){
 back79(0);char file[180];snprintf(file,sizeof file,"%s_updates.csv",prefix);FILE *f=openfile(file,"wb");
 fputs("id,old_cap,updated_cap,old_total,proven_total,longest_known,flag\n",f);
 int count=0,gaps=0,closed=0,raised=0,skipped=0,retired=0,solved=0;
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];
  if(!alive79[i]){state[i]=NULL;retired++;continue;}
  count++;closed+=!!total79[i];if(oldcap[i]){CHECK(!before[i]||total79[i]);raised+=s->limit>oldcap[i];solved+=!before[i]&&total79[i];}
  for(int j=0;j<s->used;j++)gaps+=s->edge[j].type==GAP;
  if(!oldcap[i]||oldcap[i]!=s->limit||before[i]!=total79[i])
   fprintf(f,"%d,%d,%d,%d,%d,%d,%s\n",i,oldcap[i],s->limit,before[i],total79[i],known79[i],
    !oldcap[i]?"NEW_RELAXED33":s->limit>oldcap[i]?"RAISED_RELAXED33":s->limit<oldcap[i]?"SHORTENED":"CLOSED");
 }
 done(f);snprintf(file,sizeof file,"%s_moves.csv",prefix);f=openfile(file,"wb");
 fputs("parent,white_stored,previous_black,new_black,old_child,new_child,old_edge_cap,new_total,extra_groups,flag\n",f);
 qsort(deltas,count79,sizeof(Delta79),cmpdelta);
 for(int j=0;j<count79;j++){
  Delta79 x=deltas[j];if(!alive79[x.p]){skipped++;continue;}
  int cap=x.to>=0?total79[x.to]:x.lim;CHECK(cap&&cap<=33);
  fprintf(f,"%d,%s,%s,%s,%d,%d,%d,%d,%d,%s\n",x.p,coord[x.w],coord[x.was],coord[x.now],x.from,x.to,x.prior,cap,x.n,cap>x.prior?"DEEPER_RELAXED33":"WITHIN_OLD");
 }
 done(f);snprintf(file,sizeof file,"%s.proof",prefix);compact78(file);
 printf("parents=%d closed=%d newly_closed=%d gaps=%d changes=%ld ignored_unreachable=%d retired=%d raised_caps=%d\n",count,closed,solved,gaps,count79,skipped,retired,raised);
}
static void hints79(void){
 FILE *f=openfile(BASE79 "_ai.csv","r");char buf[512];CHECK(fgets(buf,sizeof buf,f));
 for(int j=0;j<ntasks;j++){
  int k,side,i,p,depth,prior,d;char m[6],w[6];
  CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%d,%5[^,],%d,%d,%5[^,],%*[^,],%d",&k,&side,&i,&p,w,&depth,&prior,m,&d)==9);
  Job73 *t=tasks+j;
  CHECK(k==j&&side==side79[j]&&t->k==i&&p==t->id&&t->ply==depth&&t->w==pt77(w)&&oldcap[i]==prior);
  t->a.move=pt77(m);t->a.mate=d;CHECK(t->a.move<N&&free_at(&t->b,t->a.move));
 }
 CHECK(fgetc(f)==EOF);done(f);
}
static void resume79(const char *name){
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];for(int j=0;j<s->nt;j++)free(s->pkt[j].p);
  free(s->pkt);free(s->edge);free(s);state[i]=NULL;
 }
 memset(seen78,0,sizeof seen78);memset(refs78,0,sizeof refs78);memset(gaps78,0,sizeof gaps78);memset(sub78,0,sizeof sub78);
 load79(name);Board b={0};put(&b,0,112);layout78(0,b);
}
