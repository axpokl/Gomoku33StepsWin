#define MAXID 200000
/* No engine, database, score or search code in this executable. */
#define __USE_MINGW_ANSI_STDIO 1
#include <windows.h>
#include <process.h>
#include "../v65/board.h"
#include "../v77/format.h"
#include "read.h"
#define LINES 572
static struct {U cell[5];} line5[LINES];
#include "../v68/replay.h"
static void geometry(void){
 int n=0;
 for(int step=0;step<4;step++)for(int y=0;y<15;y++)for(int x=0;x<15;x++){
  int dx=step!=0,dy=step==0?1:step-2;
  if(x+4*dx>=15||y+4*dy<0||y+4*dy>=15)continue;
  CHECK(n<LINES);
  for(int k=0;k<5;k++)line5[n].cell[k]=x+dx*k+15*(y+dy*k);
  n++;
 }
 CHECK(n==LINES);
}
static int take77(Bytes *p){CHECK(p->at<p->n);return p->p[p->at++];}
static int unpack77(Bytes *p,Trace *t,int left,int top){
 int count=take77(p),head=0;U seen[256]={0};
 CHECK(count<=N+1&&(!count||left>=2));
 for(int k=0;k<count;k++){
  int w=take77(p),b=take77(p);CHECK(!seen[w]++&&(w<N||(top&&w==NONE))&&b<N);
  int next=unpack77(p,t,left-2,0);int attack=link_step(t,b,next,0);head=link_step(t,w,attack,head);
 }
 return head;
}
typedef struct {
 int seen,bound,missing,open,via,defaults,frame,packet,refcount,mark;
 char path[192];
} Info77;
static Info77 report77[MAXID];
static int visits,packets77,proofs77,won77,lost77,pending77,arcs77,defaults77,solved77,links77;
static int inspect(int id,Board b,int ply,int cap,int frame,const char *path){
 State77 *s=state[id];Info77 *v=report77+id;
 CHECK(s&&s->depth==ply&&s->limit<=cap);
 if(v->seen){CHECK(v->seen==2&&same(&s->board,&b));return v->bound;}
 v->seen=1;visits++;v->frame=frame;s->board=b;
 CHECK(strlen(path)<sizeof v->path);strcpy(v->path,path);
 CHECK(s->def==NONE||free_at(&b,s->def));
 packets77+=s->nt;
 int worst=0,j=0;U used[N]={0};
 for(int w=0;w<N;w++)if(free_at(&b,w)){
  CHECK(j<s->used);Answer a=s->edge[j++];CHECK(a.w==w);arcs77++;
  Board c=b;put(&c,1,w);
  if(five(&c,1,w)){CHECK(a.type==LOST&&a.b==NONE);lost77++;v->open++;v->missing++;continue;}
  CHECK(a.type!=LOST&&a.b<N&&free_at(&c,a.b));put(&c,0,a.b);
  int d=0;
  if(five(&c,0,a.b)){CHECK(a.type==DONE5);d=ply+2;won77++;}
  else if(a.type==CHILD){
   Board next=turn(&c,a.tr);char steps[192];int invt=inv[frame];
   int l=snprintf(steps,sizeof steps,"%s %s %s",path,coord[rot[invt][w]],coord[rot[invt][a.b]]);
   CHECK(l>0&&l<(int)sizeof steps);
   links77++;v->via++;report77[a.ref].refcount++;
   d=inspect(a.ref,next,ply+2,a.limit,compose[a.tr][frame],steps);
  }else if(a.type==CERT){
   Bytes *p=s->pkt+a.ref;d=p->d;CHECK(d<=a.limit);
   /* Validated in parallel before any report can be published. */
   proofs77++;used[a.ref]=1;
  }else{CHECK(a.type==GAP);pending77++;v->open++;}
  if(!d)v->missing++;
  else{CHECK(d<=a.limit&&d>=ply+2);if(d>worst)worst=d;if(a.b==s->def){v->defaults++;defaults77++;}}
 }
 CHECK(j==s->used);
 for(int k=0;k<s->nt;k++)CHECK(used[k]);
 v->seen=2;v->bound=v->missing?0:worst;solved77+=!!v->bound;return v->bound;
}
static volatile LONG nextslot=-1;
static unsigned __stdcall validate(void *arg){
 (void)arg;
 for(;;){
  int i=InterlockedIncrement(&nextslot);if(i>=MAXID)break;
  State77 *s=state[i];if(!s||!s->nt)continue;
  Trace *t=calloc(s->nt,sizeof *t);CHECK(t);
  for(int j=0;j<s->nt;j++){
   Bytes *p=s->pkt+j;t[j].active=1;
   t[j].last=unpack77(p,t+j,p->d-s->depth-2,1);CHECK(p->at==p->n);
  }
  for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];if(a.type!=CERT)continue;
   Board b=s->board;put(&b,1,a.w);put(&b,0,a.b);
   Bytes *p=s->pkt+a.ref;
   if(!replay_win(t+a.ref,&b,1,p->mode,p->d-s->depth-2)){
    fprintf(stderr,"Rejected VCT witness id=%d w=%s b=%s\n",i,coord[a.w],coord[a.b]);exit(2);
   }
  }
  for(int j=0;j<s->nt;j++)free(t[j].v);
  free(t);
 }
 return 0;
}
static void verify_all(void){
 HANDLE th[12];
 for(int j=0;j<12;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,validate,NULL,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(12,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<12;j++){DWORD rc;CHECK(GetExitCodeThread(th[j],&rc)&&rc==0);CloseHandle(th[j]);}
}
static char prefix78[96];
static FILE *report78(const char *suffix,const char *mode){
 char file[150];snprintf(file,sizeof file,"%s%s",prefix78,suffix);return openfile(file,mode);
}
#define REPORT77(name) report78(name,"wb")
static int edgevalue(State77 *s,Answer a){
 return a.type==CHILD?report77[a.ref].bound:a.type==CERT?s->pkt[a.ref].d:a.type==DONE5?s->depth+2:0;
}
static void remaining(int i,int tag,int *groups,int *missing,int *hard){
 Info77 *v=report77+i;if(v->mark==tag||v->bound)return;
 v->mark=tag;*groups+=!!v->open;*missing+=v->open;*hard+=v->open>=200;
 State77 *s=state[i];for(int j=0;j<s->used;j++)if(s->edge[j].type==CHILD)remaining(s->edge[j].ref,tag,groups,missing,hard);
}
static void write_reports(int rootbound){
 FILE *f=REPORT77("_nodes.csv"),*g=REPORT77("_pending.csv");
 fputs("id,example_path,ply,cap,default_black,legal_white,verified_default,linked,unresolved_white,direct_gaps,proven_total,incoming\n",f);
 fputs("parent_id,example_path,white,black_candidate,cap,after_white_ply,local_missing,reason\n",g);
 int h=0,hg=0,one=0,two=0,un=0;
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];Info77 v=report77[i];int r=inv[v.frame];
  fprintf(f,"%d,%s,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d\n",i,v.path,s->depth,s->limit,s->def<N?coord[rot[r][s->def]]:"",s->used,v.defaults,v.via,v.missing,v.open,v.bound,v.refcount);
  if(v.open){un++;one+=v.open==1;two+=v.open==2;if(v.open>=200){h++;hg+=v.open;}}
  for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];if(a.type!=GAP&&a.type!=LOST)continue;
   fprintf(g,"%d,%s,%s,%s,%d,%d,%d,%s\n",i,v.path,coord[rot[r][a.w]],a.b<N?coord[rot[r][a.b]]:"",a.limit,s->depth+1,v.open,a.type==LOST?"WHITE_WIN":s->depth+2==a.limit?"DEADLINE":"NO_CERTIFICATE");
  }
 }
 done(f);done(g);
 FILE *a=REPORT77("_openings.csv");
 fputs("representative,white_points,count,proven_count,example_reply,total,first_unresolved_white,open_parents,open_moves,large_parents\n",a);
 int orbits=0,good=0,wm=0;
 State77 *s=state[0];
 for(int w=0;w<N;w++)if(free_at(&s->board,w)){
  U set[N]={0};int lo=N;
  for(int r=0;r<8;r++){int x=rot[r][w];set[x]=1;if(x<lo)lo=x;}
  if(w!=lo)continue;
  orbits++;char points[90]="";int cnt=0,ok=0,worst=0,example=-1,groups=0,gaps=0,large=0,bad=-1;
  for(int j=0;j<s->used;j++){
   Answer m=s->edge[j];if(!set[m.w])continue;
   if(m.w==w)example=m.b;
   if(cnt)strcat(points," ");
   strcat(points,coord[m.w]);cnt++;
   int d=edgevalue(s,m);ok+=!!d;if(d>worst)worst=d;
   if(!d){
    if(bad<0)bad=m.w;
    if(m.type==CHILD)remaining(m.ref,orbits,&groups,&gaps,&large);else gaps++;
   }
  }
  CHECK(cnt&&example>=0);good+=ok==cnt;wm+=ok;
  fprintf(a,"%s,%s,%d,%d,%s,%d,%s,%d,%d,%d\n",coord[w],points,cnt,ok,example<N?coord[example]:"",cnt==ok?worst:0,bad<0?"":coord[bad],groups,gaps,large);
 }
 done(a);
 CHECK(s->used==N-s->depth&&!!rootbound==(wm==s->used)&&!!rootbound==(!pending77&&!lost77));
 FILE *m=REPORT77("_summary.txt");
 fprintf(m,"proof_root_ok=%d\nroot_total=%d\nwhite_first_moves=%d\nproven_first_moves=%d\nclasses=%d\nproven_classes=%d\n",!!rootbound,rootbound,s->used,wm,orbits,good);
 fprintf(m,"reachable_groups=%d\nclosed_groups=%d\nlegal_edges=%d\nproof_packets=%d\nverified_vct_vcf=%d\nimmediate_fives=%d\nchild_edges=%d\nverified_default=%d\nwhite_wins=%d\nmissing_certificates=%d\n",visits,solved77,arcs77,packets77,proofs77,won77,links77,defaults77,lost77,pending77);
 fprintf(m,"parents_with_direct_gaps=%d\none_gap=%d\ntwo_gaps=%d\nlarge_groups=%d\nlarge_group_gaps=%d\n",un,one,two,h,hg);done(m);
 printf("proof_root_ok=%d total=%d first=%d/%d classes=%d/%d groups=%d/%d edges=%d certificates=%d pending=%d\n",!!rootbound,rootbound,wm,s->used,good,orbits,solved77,visits,arcs77,proofs77,pending77);
}
/* Optional comparison only. The standalone proof check reads no CSV. */
static void compare77(void){
 static U pending[MAXID][N],legacy_limit[MAXID][N],strict[MAXID];
 char buf[4096];int prior=0;
 FILE *f=openfile(PREFIX "_old_gaps_pending.csv","r");CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  int i;char m[6];CHECK(sscanf(buf,"%d,%*[^,],%5[^,],",&i,m)==2&&i>=0&&i<MAXID);
  int w=pt77(m);CHECK(w<N&&!pending[i][w]);pending[i][w]=1;prior++;
 }
 done(f);
 f=openfile("map/wl_v74_excluded.csv","r");CHECK(fgets(buf,sizeof buf,f));
 FILE *out=REPORT77("_legacy.csv");
 fputs("parent_id,original_path,white_stored,old_reason,discarded_white_total,v75_pending,reachable,proven_total,within_discarded_total,actual_parent_path,actual_white,actual_black\n",out);
 int count=0,reach=0,valid=0,historical=0,active=0,slow=0,old=0;
 while(fgets(buf,sizeof buf,f)){
  char *v[12]={buf};for(int j=1;j<12;j++){
   char *sep=strchr(v[j-1],',');CHECK(sep);*sep=0;v[j]=sep+1;
  }
  int i=atoi(v[0]),w=pt77(v[6]),d=0,cap=atoi(v[8]);
  CHECK(i>=0&&i<MAXID&&w<N);count++;
  State77 *s=state[i];char *white="",*black="";int prev=pending[i][w];old+=prev;
  if(s){
   if(cap>0&&cap<=s->limit)legacy_limit[i][w]=cap;
   int j=0;while(j<s->used&&s->edge[j].w!=w)j++;
   CHECK(j<s->used);Answer a=s->edge[j];d=edgevalue(s,a);
   int t=inv[report77[i].frame];white=coord[rot[t][w]];
   if(a.b<N)black=coord[rot[t][a.b]];
   reach++;valid+=!!d;active+=prev;historical+=prev&&d;
   slow+=cap>0&&d>cap;
  }
  fprintf(out,"%d,%s,%s,%s,%d,%d,%d,%d,%s,%s,%s,%s\n",i,v[2],v[6],v[10],cap,prev,!!s,d,!d||cap<=0?"":d<=cap?"1":"0",report77[i].path,white,black);
 }
 done(f);done(out);CHECK(prior==old);
 /* Sensitivity to discarded white totals. Recompute every ancestor. */
 int closed=0,stopped=0;
 for(int depth=31;depth>0;depth-=2)for(int i=0;i<MAXID;i++)if(state[i]&&state[i]->depth==depth){
  State77 *s=state[i];int complete=1,worst=0;
  for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];int bound=a.type==CHILD?strict[a.ref]:edgevalue(s,a);
   int cap=legacy_limit[i][a.w];
   if(cap&&bound>cap){bound=0;stopped++;}
   if(!bound)complete=0;
   else if(bound>worst)worst=bound;
  }
  if(complete){strict[i]=worst;closed++;}
 }
 FILE *limits=REPORT77("_strict_summary.txt");
 fprintf(limits,"additional_check=discarded_white_totals\nclosed_groups=%d\nblocked_edges=%d\nproof_root_ok=%d\n",closed,stopped,!!strict[0]);done(limits);
 printf("prior exclusions=%d reachable=%d proved=%d above discarded total=%d old pending=%d reachable=%d proved=%d\n",count,reach,valid,slow,prior,active,historical);
}
int main(int argc,char **argv){
 DWORD start=GetTickCount();init();geometry();
 if(argc==2&&strlen(argv[1])>1){
  int n=load77(argv[1]);Board b={0};put(&b,0,112);int d=inspect(0,b,1,33,0,"h8");
  CHECK(visits==n);verify_all();
  printf("standalone replay OK, groups=%d, gaps=%d, proof_root_ok=%d, total=%d\n",visits,pending77,!!d,d);
  return d?0:1;
 }
 CHECK(argc==2&&strlen(argv[1])==1&&argv[1][0]>='1'&&argv[1][0]<='9');
 snprintf(prefix78,sizeof prefix78,"map/h8_v78_r%s",argv[1]);
 char path[128];snprintf(path,sizeof path,"%s.proof",prefix78);
 int n=load77(path);Board b={0};put(&b,0,112);
 int d=inspect(0,b,1,33,0,"h8");CHECK(visits==n);
 verify_all();DWORD elapsed=GetTickCount()-start;printf("Replay %.3fs\n",elapsed/1000.);
 write_reports(d);compare77();
 FILE *meta=report78("_summary.txt","ab");
 fprintf(meta,"replay_ms=%lu\nleaves=%d\nverified_leaves=%d\n",elapsed,arcs77-links77,proofs77+won77);done(meta);
 return d?0:1;
}
