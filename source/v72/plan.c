#define __USE_MINGW_ANSI_STDIO 1
#include <windows.h>
#include <process.h>
#include "../v65/board.h"
#include "../v68/threat.h"
#define ROOT "map/v65-v68/wl_h8_blackleaf_fast_few_sym_same"
#define BOOK ROOT "_plus2"
#define REPORT BOOK "_vct70"
typedef struct {Board b; int raw,ply,view,first,n,in,parent,frame,w,m;Result fast,best;int retry;} Row;
typedef struct {int w,m,t,id;} Edge70;
static Row *row;
static Edge70 *arc;
static int nodes,arcs,base,leaves,extended;

static double seconds(void){
 LARGE_INTEGER t,f;CHECK(QueryPerformanceFrequency(&f)&&QueryPerformanceCounter(&t));
 return (double)t.QuadPart/f.QuadPart;
}
static void readbook(void){
 int hd[4];FILE *f=openfile(BOOK ".tree","rb");CHECK(fread(hd,sizeof hd,1,f)==1&&hd[0]==0x6401&&hd[1]==2);
 nodes=hd[2];arcs=hd[3];CHECK(nodes>0&&nodes<1500000&&arcs>0&&arcs<2000000);
 row=calloc(nodes,sizeof *row);arc=calloc(arcs,sizeof *arc);CHECK(row&&arc);
 int used=0;
 for(int i=0;i<nodes;i++){
  int key[4];Row *s=row+i;
  CHECK(fread(key,sizeof key,1,f)==1&&fread(&s->b,sizeof(Board),1,f)==1);
  s->raw=key[1];s->ply=key[3];s->view=fgetc(f);s->n=fgetc(f);s->first=used;
  if(s->raw<0&&!base)base=i;
  CHECK(s->raw>=0?!base:(s->raw==-i&&!s->n&&!s->view));
  CHECK(s->view>=0&&s->view<8&&s->n>=0&&s->n<N&&used+s->n<=arcs);
  CHECK(s->ply>0&&s->ply<=33&&(s->ply&1));
  if(!s->n)leaves++;
  U seen[N]={0};
  for(int j=0;j<s->n;j++){
   Edge70 *e=&arc[used++];e->w=fgetc(f);e->m=fgetc(f);e->t=fgetc(f);
   CHECK(fread(&e->id,4,1,f)==1&&e->id>0&&e->id<nodes);
   CHECK(e->w>=0&&e->w<N&&e->m>=0&&e->m<N&&e->t>=0&&e->t<8&&!seen[e->w]++);
   Row *c=row+e->id;
   if(!c->in++){c->parent=i;c->w=e->w;c->m=e->m;c->frame=e->t;}
  }
 }
 CHECK(fgetc(f)==EOF&&used==arcs&&base>0);done(f);
 Board first={0};put(&first,0,112);CHECK(same(&row[0].b,&first)&&row[0].ply==1);
 for(int i=0;i<nodes;i++){
  Row *s=row+i;CHECK(!i||s->in>0);
  if(i>=base)CHECK(s->in==1&&s->frame==0);
  if(!s->n)continue;
  int expanded=arc[s->first].id>=base;
  if(expanded){extended++;CHECK(s->n==N-s->ply);}
  for(int j=0;j<s->n;j++){
   Edge70 e=arc[s->first+j];CHECK((e.id>=base)==expanded);
   Board b=s->b;put(&b,1,e.w);CHECK(!five(&b,1,e.w));put(&b,0,e.m);
   Board child=turn(&b,e.t);
   CHECK(same(&child,&row[e.id].b)&&s->ply+2==row[e.id].ply);
  }
 }
 printf("nodes=%d arcs=%d leaves=%d base=%d extended=%d\n",nodes,arcs,leaves,base,extended);
}

#define PLUS BOOK "_plus2"
#define MAXE 1600000
#define MAXP 280000
typedef struct {int id,w,b,d,type,calls;} Job;
static Job J[MAXE];
static int nj,np,start[MAXP],ids[MAXP];
static volatile LONG cur=-1,finished,successful;
static void load_inputs(void){
 init();init_lines();vct_limit=32000;readbook();CHECK(nodes<MAXP);
 FILE *f=openfile(REPORT ".csv","r");char buf[512];CHECK(fgets(buf,sizeof buf,f));
 for(int i=0;i<nodes;i++){
  Row *p=row+i;if(p->n)continue;
  int id,src,ply,pass,bound;
  CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%*[^,],%d,%d",&id,&src,&ply,&bound,&pass)==5);
  CHECK(id==i&&src==p->raw&&ply==p->ply&&pass==(bound&&bound<=33));
  if(pass)continue;
  ids[np++]=i;start[i]=nj+1;CHECK(p->ply+2<=33);
  for(int w=0;w<N;w++)if(free_at(&p->b,w)){
   CHECK(!five(&p->b,1,w)&&nj<MAXE);
   J[nj++]=(Job){i,w,NONE,0,0,0};
  }
  CHECK(nj-start[i]+1==N-p->ply);
 }
 CHECK(fgetc(f)==EOF);done(f);
 printf("Expanding %d parents into %d new leaves\n",np,nj);
}
static Board after_white(Job j){Board b=row[j.id].b;put(&b,1,j.w);return b;}
static void pool(int nt,unsigned (__stdcall *fn)(void*)){
 HANDLE th[20];CHECK(nt>=1&&nt<=20);cur=-1;finished=0;
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,fn,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(nt,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<nt;j++)CloseHandle(th[j]);
}

#define NEXT PLUS "_v72"
static int def[MAXP];
static int coord_index(const char *a){
 for(int i=0;i<N;i++)if(!strcmp(a,coord[i]))return i;
 return NONE;
}
static U selected[MAXE];
static void readmoves(int compare){
 char buf[4096];FILE *f=openfile(PLUS ".csv","r");CHECK(fgets(buf,sizeof buf,f));
 int k=0;
 for(int n=0;n<np;n++){
  int i,first,size,hits,off=0,map[N];char name[5];
  CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%4[^,],%d,%n",&i,&first,&size,name,&hits,&off)==5&&off>0);
  CHECK(i==ids[n]&&first==nodes+k&&size==N-row[i].ply);
  int m=coord_index(name);CHECK(m<N);for(int u=0;u<N;u++)map[u]=m;
  for(char *a=strtok(buf+off," \r\n");a;a=strtok(NULL," \r\n")){
   char *p=strchr(a,'=');CHECK(p);*p++=0;
   int w=coord_index(a),b=coord_index(p);
   CHECK(w<N&&b<N&&map[w]==m&&b!=m&&free_at(&row[i].b,w));map[w]=b;
  }
  int used=0;
  for(int w=0;w<N;w++)if(free_at(&row[i].b,w)){
   CHECK(k<nj&&J[k].id==i&&J[k].w==w);
   Board b=after_white(J[k]);put(&b,0,map[w]);selected[k]=map[w];
   (void)compare;def[i]=m;
   used+=map[w]==m;k++;
  }
  CHECK(used==hits);
 }
 CHECK(k==nj&&fgetc(f)==EOF);done(f);
}
static int game_path(int i,char *out){
 int steps[40],len=0,t=0;
 while(i){CHECK(len<40);steps[len++]=i;i=row[i].parent;}
 strcpy(out,"h8");
 while(len){
  Row r=row[steps[--len]];
  sprintf(out+strlen(out)," %s %s",coord[rot[t][r.w]],coord[rot[t][r.m]]);
  t=compose[t][inv[r.frame]];
 }
 return t;
}
static void addpair(char *path,int t,int w,int m){
 sprintf(path+strlen(path)," %s %s",coord[rot[t][w]],coord[rot[t][m]]);
}
static void stones(Board b,int c,char *a){
 *a=0;for(int x=0;x<N;x++)if(has(&b,c,x))strcat(a,coord[x]);
}
static U missing[MAXE],candidate[MAXP],defbad[MAXE];
static int prevbad[MAXP];
static void read_old(void){
 load_inputs();readmoves(0);char buf[1024];
 FILE *f=openfile(PLUS "_vct71.csv","r");CHECK(fgets(buf,sizeof buf,f));int k=0;
 while(fgets(buf,sizeof buf,f)){
  int id,ply,pass;CHECK(sscanf(buf,"%d,%d,%*[^,],%*d,%d",&id,&ply,&pass)==3);
  if(id<nodes){CHECK(pass);continue;}
  CHECK(id==nodes+k&&k<nj);missing[k]=!pass;prevbad[J[k].id]+=!pass;k++;
 }
 CHECK(k==nj);done(f);
}
static int valid(Search *q,const Board *b,int ply){
 Result r=evaluate_leaf(q,b,ply,vcf_limit,vct_limit);
 return won(r)&&ply+r.depth<=33?ply+r.depth:0;
}
static void clearstone(Board *b,int side,int m){CHECK(has(b,side,m));b->a[side][m/64]^=(Q)1<<(m%64);}
static volatile LONG solved,tests;
static unsigned __stdcall analyze(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=q->quick=1;
 for(;;){
  int n=InterlockedIncrement(&cur);if(n>=np)break;
  int i=ids[n],lo=start[i]-1;Row *p=row+i;
  for(int k=lo;k<lo+N-p->ply;k++){
   int m=def[i];Board b=after_white(J[k]);
   if(J[k].w==m)defbad[k]=2;
   else{put(&b,0,m);defbad[k]=!valid(q,&b,p->ply+2);}
   CHECK(selected[k]!=m||defbad[k]==missing[k]);
  }
  Board b=p->b;clearstone(&b,0,p->m);
  candidate[i]=NONE;int count=0;
  for(int m=0;m<N;m++)if(free_at(&b,m)&&m!=p->m){
   Board c=b;put(&c,0,m);count++;
   if(valid(q,&c,p->ply)){candidate[i]=m;InterlockedIncrement(&solved);break;}
  }
  InterlockedExchangeAdd(&tests,count);
  if(InterlockedIncrement(&finished)%1000==0)printf("parents %ld solved directly %ld\n",finished,solved);
 }
 free(q->tr.v);free(q);return 0;
}
static void analysis(void){
 pool(14,analyze);
 FILE *f=openfile(NEXT "_defaults.csv","wb");
 fputs("id,previous_parent,old_black,default_black,legal_white,chosen_failed,played_default_failed,played_exception_failed,default_occupied,default_legal_unproved,default_proved,previous_alternative\n",f);
 int t=0,lost=0,ten=0,zero=0,tiny=0,high=0,over=0,pass=0,passedbig=0;
 for(int n=0;n<np;n++){
  int i=ids[n],lo=start[i]-1,occ=0,bad=0,d=0,e=0;Row *p=row+i;
  for(int k=lo;k<lo+N-p->ply;k++){
   occ+=defbad[k]==2;bad+=defbad[k]==1;if(missing[k]){if(selected[k]==def[i])d++;else e++;}
  }
  CHECK(occ==1&&d+e==prevbad[i]);t+=bad;ten+=bad>=10;zero+=!bad;tiny+=bad<10;high+=bad>=150;
  if(candidate[i]!=NONE){lost+=prevbad[i];passedbig+=prevbad[i]>=150;pass+=prevbad[i]>0;}
  if(prevbad[i]>=150)over+=bad;
  fprintf(f,"%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%s\n",i,p->parent,coord[p->m],coord[def[i]],N-p->ply,d+e,d,e,occ,bad,N-p->ply-1-bad,candidate[i]==NONE?"":coord[candidate[i]]);
 }
 done(f);printf("default legal failed %d; zero %d; under10 %d; 10+ %d; 150+ %d; among 389 failed %d\n",t,zero,tiny,ten,high,over);
 printf("tested %ld previous alternatives, solved %ld parents incl %d with misses, %d large, bypassed %d misses\n",tests,solved,pass,passedbig,lost);
}
/* Order alternatives using local five-cell windows. Every retained
   reply must be verified with the original fast budget on the real board. */
typedef struct {int m,score;} Option;
static int choices(const Board *b,Option *list,int max){
 int points[N]={0},mandatory=-1;int cnt=0;
 for(int j=0;j<LINES;j++){
  int a=0,c=0,e=0;U hole[5];
  for(int k=0;k<5;k++){
   int m=line5[j].cell[k];
   if(has(b,0,m))a++;else if(has(b,1,m))c++;else hole[e++]=m;
  }
  if(!e|| (a&&c))continue;
  if(a==4){list[0]=(Option){hole[0],1000000};return 1;}
  if(c==4)mandatory=hole[0];
  if(a>=1||c>=2)for(int k=0;k<e;k++)
   points[hole[k]]+=a==3?1100:a==2?100:c==3?60:c==2?3:1;
 }
 if(mandatory>=0){list[0]=(Option){mandatory,900000};return 1;}
 for(int m=0;m<N;m++)if(points[m]>=10){
  int k=cnt;if(cnt==max&&points[m]<=list[k-1].score)continue;
  if(cnt<max)cnt++;else k--;
  while(k&&points[m]>list[k-1].score){list[k]=list[k-1];k--;}
  list[k]=(Option){m,points[m]};
 }
 return cnt;
}
static int try_m(Search *q,Board b,int m,int ply,int cap){
 if(m>=N||!free_at(&b,m))return 0;
 put(&b,0,m);
 Result r=evaluate_leaf(q,&b,ply,256,cap);
 if(!won(r)||ply+r.depth>33)return 0;
 return cap==32000||valid(q,&b,ply);
}
static int answer(Search *q,Board b,int ply,int hint,int max){
 if(try_m(q,b,hint,ply,32000))return hint;
 Option list[N];int n=choices(&b,list,max);
 for(int j=0;j<n;j++)if(list[j].m!=hint&&try_m(q,b,list[j].m,ply,600))return list[j].m;
 return NONE;
}
static U firstmove[MAXP],reply[MAXE];
static int badnew[MAXP];
static int attempt(Search *q,int i,int m,int best,int exhaustive){
 Row p=row[i];Board b=p.b;clearstone(&b,0,p.m);put(&b,0,m);
 int lo=start[i]-1,ply=p.ply+2;U tmp[N];int bad=0,hint=NONE;
 /* Test likely defenses before distant moves. */
 Option list[N];int options=choices(&b,list,32);U seen[N]={0};
 int ws[N],n=0;
 for(int j=0;j<options;j++){
  int w=list[j].m;ws[n++]=w;seen[w]=1;
 }
 for(int w=0;w<N;w++)if(!seen[w]&&free_at(&b,w))ws[n++]=w;
 CHECK(n==N-p.ply);
 for(int j=0;j<n;j++){
  int w=ws[j];Board c=b;put(&c,1,w);
  if(five(&c,1,w))return best;
  int r=answer(q,c,ply,hint,exhaustive?28:10);
  if(r==NONE){
   if(++bad>=best)return best;
  }else if(hint==NONE||j==options)hint=r;
  tmp[w]=r;
 }
 if(bad==0){
  firstmove[i]=m;
  int k=lo;for(int w=0;w<N;w++)if(free_at(&b,w))reply[k++]=tmp[w];
 }
 return bad;
}
static unsigned __stdcall improve(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=q->quick=1;
 for(;;){
  int n=InterlockedIncrement(&cur);if(n>=np)break;
  int i=ids[n];firstmove[i]=NONE;
  if(prevbad[i]<150)continue;
  Row p=row[i];Board b=p.b;clearstone(&b,0,p.m);
  Option list[N];int opt=choices(&b,list,14);
  int best=5,bm=NONE;
  for(int j=0;j<opt;j++){
   int m=list[j].m;
   if(try_m(q,b,m,p.ply,32000)){candidate[i]=m;best=0;break;}
   int u=attempt(q,i,m,best,0);
   if(u<best){best=u;bm=m;}
   if(!best)break;
  }
  if(best&&bm<N)best=attempt(q,i,bm,best,1);
  badnew[i]=best;
  if(!best)InterlockedIncrement(&solved);
  if(InterlockedIncrement(&finished)%50==0)printf("tested %ld, full %ld\n",finished,solved);
 }
 free(q->tr.v);free(q);return 0;
}
static void testplan(void){
 memset(candidate,NONE,sizeof candidate);pool(8,improve);
 int h[6]={0},d=0;FILE *f=openfile(NEXT "_pairs.tmp","wb");
 for(int n=0;n<np;n++){
  int i=ids[n];if(prevbad[i]<150)continue;
  h[badnew[i]]++;d+=candidate[i]<N;
  fprintf(f,"%d %d %d %d",i,badnew[i],candidate[i],firstmove[i]);
  if(firstmove[i]!=NONE)for(int j=0;j<N-row[i].ply;j++)fprintf(f," %d",reply[start[i]-1+j]);
  fputc('\n',f);
 }
 done(f);printf("Big parents: direct %d full %d miss1 %d miss2 %d miss3 %d miss4 %d miss5+ %d\n",d,h[0],h[1],h[2],h[3],h[4],h[5]);
}
int main(void){setbuf(stdout,NULL);read_old();testplan();return 0;}
