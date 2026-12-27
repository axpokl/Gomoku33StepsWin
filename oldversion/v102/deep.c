#define LIB96
#include "search.c"
static int tips[600000][2];static int has96[600000];
static void parse96(void){
 for(int h=0;h<20;h++){
  char path[128],line[512],*r[24];sprintf(path,DIR "search_%02d.csv",h);FILE *f=openfile(path,"r");
  while(fgets(line,sizeof line,f)){CHECK(fields76(line,r)==16);int t=atoi(r[0]);CHECK(tasks[t].i==atoi(r[1]));has96[t]=atoi(r[11]);}done(f);
  sprintf(path,DIR "rapfi_%02d.csv",h);f=openfile(path,"r");
  while(fgets(line,sizeof line,f)){CHECK(fields76(line,r)==11);int t=atoi(r[0]);tips[t][atoi(r[4])==9000]=atoi(r[7])+1;}done(f);
 }
}
static int rigorous(Search *q,Board b,int ply,int cap,int frame,Answer *ans){
 Board c=turn(&b,frame);*ans=solve91(q,c,ply,cap,1);
 if(!ans->total)return 0;
 if(frame&&ans->kind>1)for(int h=1;h<=q->tr.n;h++){
  U *m=&q->tr.v[h].move;if(*m<N)*m=rot[inv[frame]][*m];
 }
 return 1;
}

/* A task stores a preorder proof. Failed trials rewind the writer. */
typedef struct { Search *q; FILE *pf; int t,weight,depth,nested,attempt,peak,pm; long long stop; } Job101;
static int cover101(Job101 *c,Board z,int ply,int remaining,int move){
 Search *q=c->q;
 int list[N],score[N]={0},num=0;
 setup(q,&z);
 for(int code=1;code<=4;code++)for(int side=0;side<2;side++){
  int key=side?code*6:code;
  int boost=side?(code==4?100000:code==3?1500:code==2?100:1):(code==4?50000:code==3?800:code==2?30:1);
  for(int k=0;k<q->len[key];k++){U *s=gap(q,key,k);for(int h=0;h<5-code;h++)score[s[h]]+=boost;}
 }
 for(int u=0;u<N;u++)if(free_at(&z,u))list[num++]=u;
 int good=0,hint=NONE,mx=0;
 Board canonical;int frame=canonical84(z,&canonical);Cell *match=audit_lookup(canonical,0);
 int prior=match?match->listed-1:-1,tr=-1;
 if(prior>=0){for(int h=0;h<8;h++){Board other=turn(&z,h);if(same(&other,&g[prior].b)){tr=h;break;}}CHECK(tr>=0);}
 for(int l=0;l<num;l++){
  if((!(l%8))&&ticks()>c->stop)return 0;
  int top=l;for(int h=l+1;h<num;h++)if(score[list[h]]>score[list[top]])top=h;
  int u=list[top];list[top]=list[l];list[l]=u;Board y=z;put(&y,1,u);if(five(&y,1,u))return 0;
  Option choices2[N];int n2=choices(&y,choices2,55);int d=0;
  if(prior>=0){
   int old=rot[inv[tr]][g[prior].m[rot[tr][u]]];CHECK(free_at(&y,old));
   int slot=0;while(slot<n2&&choices2[slot].m!=old)slot++;
   if(slot==n2)n2++;
   while(slot>0){choices2[slot]=choices2[slot-1];slot--;}
   choices2[0]=(Option){old,1};
  }
  int passes=(good>=2||remaining>1)?3:1;
  for(int r=0;r<passes&&!d;r++){
   for(int h=-1;h<n2;h++){
    int k=h<0?hint:choices2[h].m;if(k>=N||!free_at(&y,k)||(h>=0&&k==hint))continue;
    Board yy=y;put(&yy,0,k);Answer aa;
    int frames[]={5,1,4},caps[]={33,25,29};
    if(!rigorous(q,yy,ply+2,caps[r],frames[r],&aa))continue;
    put83(c->pf,u);put83(c->pf,k);put83(c->pf,aa.kind);put83(c->pf,aa.total);
    CHECK(fwrite(&aa.us,4,1,c->pf)==1&&fwrite(&aa.tree,4,1,c->pf)==1);
    cert(c->pf,c->t,u,aa,&q->tr,yy,ply+2);
    d=aa.total;hint=k;break;
   }
  }
  if(!d&&remaining>1&&c->nested<140){
   int maxchild=remaining==3?8:c->depth==3?(good>0?11:6):(c->weight>=250?26:16);
   for(int h=0;h<n2&&h<maxchild&&ticks()<c->stop;h++){
    int k=choices2[h].m;Board yy=y;put(&yy,0,k);if(five(&yy,0,k))continue;
    long at=ftell(c->pf);put83(c->pf,u);put83(c->pf,k);put83(c->pf,6);
    c->attempt++;
    int saved=c->nested;int v=cover101(c,yy,ply+2,remaining-1,k);
    if(v){c->nested++;d=v;break;}
    c->nested=saved;CHECK(!fseek(c->pf,at,SEEK_SET));
   }
  }
  if(!d)return 0;
  good++;if(mx<d)mx=d;
  if(remaining==c->depth&&good>c->peak){c->peak=good;c->pm=move;}
 }
 return mx;
}
static volatile LONG nested101;
static unsigned __stdcall deep96(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char fn[128];sprintf(fn,DIR "deep_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 sprintf(fn,DIR "deep_%02d.proof",tid);FILE *pf=openfile(fn,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=ntask)break;
  if(has96[t])continue;
  Work96 *a=tasks+t;int i=a->i,w=a->w,j=a->j,ply=g[j].ply,old=g[i].m[w];Board b=g[i].b;put(&b,1,w);
  Option o[N],base[N];int n0=choices(&b,base,N),n=0;U used[N]={0};
  for(int h=-3;h<n0;h++){int m=h==-1?old:h<0?tips[t][h+3]-1:base[h].m;
   if(m<0||m>=N||used[m])continue;CHECK(free_at(&b,m));o[n++]=(Option){m,0};used[m]=1;}
  int depth=depth102(j,a->weight);
  int seconds=depth==3?(a->weight>=1200?100:a->weight>=400?60:a->weight>=180?35:16):(a->weight>=600?30:a->weight>=120?14:5);
  Job101 c={q,pf,t,a->weight,depth,0,0,0,NONE,ticks()+hz*seconds};
  long start=ftell(pf);
  Answer ans={0};int win=NONE;
  for(int r=0;r<(a->weight>=100?3:1)&&win==NONE;r++)for(int x=0;x<n;x++){
   int m=o[x].m;Board z=b;put(&z,0,m);int caps[]={25,33,29},frames[]={4,1,0};
   if(!rigorous(q,z,ply,caps[r],frames[r],&ans))continue;
   cert(pf,t,w,ans,&q->tr,z,ply);win=m;InterlockedIncrement(&solved);break;
  }
  if(win==NONE){
   int width=a->weight>=100?34:a->weight>=10?19:8;
   for(int x=0;x<n&&x<width&&ticks()<c.stop;x++){
    int m=o[x].m;Board z=b;put(&z,0,m);Board key;canonical84(z,&key);
    if((m!=old&&audit_lookup(key,0))||five(&z,0,m))continue;
    c.nested=0;int d=cover101(&c,z,ply,depth,m);
    if(d){win=m;ans=(Answer){m,d,6,0,0,0,0};InterlockedIncrement(&expanded);if(c.nested)InterlockedIncrement(&nested101);break;}
    CHECK(!fseek(pf,start,SEEK_SET));
   }
  }
  if(win==NONE){ans=(Answer){0};c.nested=0;}
  long end=ftell(pf);CHECK(!fflush(pf));
  fprintf(f,"R,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%ld,%ld\n",t,win,ans.total,ans.kind,ans.us,ans.tree,c.peak,c.pm,c.nested,c.attempt,depth,start,end);
  CHECK(!fflush(f));LONG total=InterlockedIncrement(&completed);
  if(!(total%20))printf("tested=%ld strict=%ld branches=%ld nested=%ld\n",total,solved,expanded,nested101);
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(f);done(pf);release(q);return 0;
}
int main(void){load101();index96();parse96();workers96(deep96);printf("tested=%ld strict=%ld branches=%ld nested=%ld\n",completed,solved,expanded,nested101);return 0;}

