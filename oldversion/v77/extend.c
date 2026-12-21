/* Trial expansion of a gap. Only retain fully proved child groups. */
#define EXTEND77
#include "refine.c"
static State77 *result[MAXTASK];
static int new_id[MAXTASK],tested[MAXTASK],num_trials;
static State77 *trial77(Search *q,Search *nil,Task77 *p,int id){
 int cap=p->cap,depth=p->ply+1;
 Board b=p->b;put(&b,0,p->ai);CHECK(!five(&b,0,p->ai));
 State77 *s=calloc(1,sizeof *s);CHECK(s);
 s->depth=depth;s->board=b;s->limit=cap;s->used=N-depth;
 s->edge=calloc(s->used,sizeof *s->edge);s->pkt=calloc(N,sizeof *s->pkt);CHECK(s->edge&&s->pkt);
 int def=NONE,nd=prove(nil,&b,depth+1,cap,32000,&def);
 if(!nd){
  Option moves[N];int n=choices(&b,moves,12);
  for(int i=0;i<n&&!nd;i++){
   def=moves[i].m;nd=use_move(nil,b,depth+1,cap,def,8000);
  }
 }
 s->def=nd?def:NONE;
 int j=0,packet=-1;
 for(int w=0;w<N;w++)if(free_at(&b,w)){
  Answer *a=s->edge+j++;a->w=w;a->limit=cap;
  Board z=b;put(&z,1,w);tested[id]++;
  if(five(&z,1,w))goto failed;
  if(nd&&w!=def){
   Board y=z;put(&y,0,def);
   if(five(&y,0,def)){a->b=def;a->type=DONE5;continue;}
   if(nd>depth+2&&replay_win(&nil->tr,&y,1,nil->vct,nd-depth-2)){
    if(packet<0)packet=pack77(s,nil,nd);
    a->b=def;a->type=CERT;a->ref=packet;continue;
   }
  }
  int m=NONE,d=prove(q,&z,depth+1,cap,36000,&m);
  if(!d&&nd&&w!=def){m=def;d=use_move(q,z,depth+1,cap,m,36000);}
  if(!d){
   Option v[N];int n=choices(&z,v,14);
   for(int k=0;k<n&&!d;k++){
    m=v[k].m;if(nd&&m==def)continue;
    d=use_move(q,z,depth+1,cap,m,10000);
   }
  }
  if(!d)goto failed;
  a->b=m;
  if(d==depth+2)a->type=DONE5;
  else{a->type=CERT;a->ref=pack77(s,q,d);}
 }
 CHECK(j==s->used);return s;
failed:
 for(int k=0;k<s->nt;k++)free(s->pkt[k].p);
 free(s->pkt);free(s->edge);free(s);return NULL;
}
static unsigned __stdcall expand77(void *arg){
 (void)arg;Search *q=workspace(),*nil=workspace();
 for(;;){
  int r=InterlockedIncrement(&cur);if(r>=num_trials)break;
  int i=schedule77[r];result[i]=trial77(q,nil,&work[i],i);
  if(result[i])InterlockedIncrement(&successful);
 }
 release(q);release(nil);return 0;
}
static int seen77[MAXID];
static void rebuild77(int i,Board b){
 State77 *s=state[i];CHECK(s);if(seen77[i]){CHECK(same(&s->board,&b));return;}
 seen77[i]=1;s->board=b;
 for(int j=0;j<s->used;j++){
  Answer a=s->edge[j];if(a.type!=CHILD)continue;
  Board c=b;put(&c,1,a.w);put(&c,0,a.b);rebuild77(a.ref,turn(&c,a.tr));
 }
}
#include "probe.h"
int main(void){
 setbuf(stdout,NULL);init();init_lines();read75();load77(V77 ".proof");
 Board b={0};put(&b,0,112);reconstruct(0,b);
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];for(int j=0;j<s->nt;j++)free(s->pkt[j].p);
  free(s->pkt);free(s->edge);free(s);state[i]=NULL;
 }
 load77(V77 "_refined.proof");
 /* Restore boards separately without changing the baseline task numbers. */
 rebuild77(0,b);
 FILE *f=openfile(V77 "_ai.csv","r");char buf[256];CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  int i,l,c,d;char m[6];
  CHECK(sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&i,&l,&c,m,&d)==5&&i>0&&i<=amount);
  Task77 *p=work+i;CHECK(l==p->ply&&c==p->cap&&p->hard<=2);p->ai=pt77(m);p->aid=d;
  CHECK(p->ai<N&&free_at(&p->b,p->ai));
 }
 done(f);
 for(int i=0;i<first75;i++)if(state[i]){
  State77 *s=state[i];
  for(int j=0;j<s->used;j++)if(s->edge[j].type==GAP){
   Gap77 g=todo[i][j];CHECK(g.key);Task77 *p=work+g.key;
   if(p->selected||p->aid<=p->ply+1||p->aid>p->cap)continue;
   if(binding(i,s->edge[j].w,rot[inv[g.t]][p->ai])<p->cap)continue;
   p->selected=1;schedule77[num_trials++]=g.key;
  }
 }
 DWORD t=GetTickCount();vcf_limit=1024;printf("trial tasks=%d\n",num_trials);
 pool(12,expand77);int next=first75,added=0,examined=0;
 f=openfile(V77 "_trials.csv","wb");fputs("task,ply,cap,reported_total,white_checked,complete_child\n",f);
 for(int j=0;j<num_trials;j++){
  int i=schedule77[j];Task77 *p=work+i;examined+=tested[i];
  if(result[i]){CHECK(next<MAXID&&!state[next]);state[next]=result[i];new_id[i]=next++;}
  fprintf(f,"%d,%d,%d,%d,%d,%d\n",i,p->ply,p->cap,p->aid,tested[i],new_id[i]);
 }
 done(f);
 for(int i=0;i<first75;i++)if(state[i]){
  State77 *s=state[i];
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=GAP)continue;
   Gap77 g=todo[i][j];Task77 *p=work+g.key;if(!new_id[g.key])continue;
   int m=rot[inv[g.t]][p->ai];if(binding(i,a->w,m)<p->cap)continue;
   a->b=m;a->ref=new_id[g.key];a->type=CHILD;a->tr=g.t;added++;
  }
 }
 hard77();
 save77(V77 "_extended.proof");
 printf("closed=%ld replaced=%d examined=%d seconds=%.3f\n",successful,added,examined,(GetTickCount()-t)/1000.);return 0;
}
