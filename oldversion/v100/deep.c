#define LIB96
#include "search.c"
static int tips[600000][2];static int has96[600000];
static void parse96(void){
 for(int h=0;h<20;h++){
  char path[128],line[512],*r[24];sprintf(path,DIR "search_%02d.csv",h);FILE *f=openfile(path,"r");
  while(fgets(line,sizeof line,f)){CHECK(fields76(line,r)==16);int t=atoi(r[0]);CHECK(tasks[t].i==atoi(r[1]));has96[t]=atoi(r[11]);}done(f);
  sprintf(path,DIR "rapfi_%02d.csv",h);f=openfile(path,"r");
  while(fgets(line,sizeof line,f)){CHECK(fields76(line,r)==11);int t=atoi(r[0]);tips[t][atoi(r[4])==5000]=atoi(r[7])+1;}done(f);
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
static unsigned __stdcall deep96(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char fn[128];sprintf(fn,DIR "deep_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 sprintf(fn,DIR "deep_%02d.proof",tid);FILE *pf=openfile(fn,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=ntask||tasks[t].weight<1)break;
  if(has96[t])continue;
  Work96 *a=tasks+t;int i=a->i,w=a->w,j=a->j,ply=g[j].ply,old=g[i].m[w];Board b=g[i].b;put(&b,1,w);
  Option o[N],base[N];int n0=choices(&b,base,N),n=0;U used[N]={0};
  for(int h=-3;h<n0;h++){int m=h==-1?old:h<0?tips[t][h+3]-1:base[h].m;
   if(m<0||m>=N||used[m])continue;CHECK(free_at(&b,m));o[n++]=(Option){m,0};used[m]=1;}
  Answer ans={0};int win=NONE;
  for(int r=0;r<(a->weight>=60?2:1)&&win==NONE;r++)for(int x=-1;x<n;x++){
   int m=x<0?old:o[x].m;if(x>=0&&m==old)continue;Board z=b;put(&z,0,m);
   int caps[]={29,33,31,27,29,23,33,27,29,31,33,25};
   if(!rigorous(q,z,ply,caps[r],(4*r+3)%8,&ans))continue;
   cert(pf,t,w,ans,&q->tr,z,ply);win=m;InterlockedIncrement(&solved);break;
  }
  int peak=0,pm=NONE;
  if(win==NONE&&ply>=5&&ply<=21){
   for(int x=0;x<n&&x<(a->weight>=60?24:a->weight>=8?12:5);x++){
    int m=o[x].m;Board z=b;put(&z,0,m);Board key;canonical84(z,&key);
    if((m!=old&&audit_lookup(key,0))||five(&z,0,m))continue;
    int list[N],score[N]={0},num=0;
    setup(q,&z);
    for(int k=0;k<q->len[12];k++){U *s=gap(q,12,k);for(int u=0;u<3;u++)score[s[u]]+=100;}
    for(int k=0;k<q->len[18];k++){U *s=gap(q,18,k);for(int u=0;u<2;u++)score[s[u]]+=600;}
    for(int code=2;code<=4;code++)for(int k=0;k<q->len[code];k++){U *s=gap(q,code,k);for(int u=0;u<5-code;u++)score[s[u]]+=code==4?2000:code==3?200:5;}
    for(int u=0;u<N;u++)if(free_at(&z,u))list[num++]=u;
    int good=0,hint=NONE,mx=0;long offset=ftell(pf);Answer plan[N];
    for(int l=0;l<num;l++){
     int top=l;for(int h=l+1;h<num;h++)if(score[list[h]]>score[list[top]])top=h;
     int u=list[top];list[top]=list[l];list[l]=u;Board y=z;put(&y,1,u);if(five(&y,1,u))break;
     Option choices2[N];int n2=choices(&y,choices2,50);int ok=0;
     for(int h=-1;h<n2;h++){
      int k=h<0?hint:choices2[h].m;if(k>=N||!free_at(&y,k)||(h>=0&&k==hint))continue;
      Board yy=y;put(&yy,0,k);Answer aa;
      if(!rigorous(q,yy,ply+2,33,0,&aa)&&!((good>=2||a->weight>=90)&&rigorous(q,yy,ply+2,29,5,&aa)))continue;
      aa.move=k;plan[u]=aa;cert(pf,t,u,aa,&q->tr,yy,ply+2);if(mx<aa.total)mx=aa.total;
      ok=1;good++;hint=k;break;
     }
     if(!ok&&good>=3){
       for(int h=0;h<n2;h++){
        int k=choices2[h].m;Board yy=y;put(&yy,0,k);Answer aa;
        if(!rigorous(q,yy,ply+2,31,4,&aa)&&!rigorous(q,yy,ply+2,33,2,&aa))continue;
        aa.move=k;plan[u]=aa;cert(pf,t,u,aa,&q->tr,yy,ply+2);if(mx<aa.total)mx=aa.total;
        ok=1;good++;hint=k;break;
       }
     }
     if(!ok)break;
    }
    if(good>peak){peak=good;pm=m;}
    if(good==num){
     win=m;ans=(Answer){m,mx,6,0,0,0,0};
     for(int u=0;u<N;u++)if(free_at(&z,u)){Answer aa=plan[u];fprintf(f,"C,%d,%d,%d,%d,%d,%d,%d\n",t,u,aa.move,aa.total,aa.kind,aa.us,aa.tree);}
     InterlockedIncrement(&expanded);break;
    }
    CHECK(fseek(pf,offset,SEEK_SET)==0);
   }
  }
  fprintf(f,"R,%d,%d,%d,%d,%d,%d,%d,%d\n",t,win,ans.total,ans.kind,ans.us,ans.tree,peak,pm);
  CHECK(!fflush(pf)&&!fflush(f));if(!(InterlockedIncrement(&completed)%250))printf("tested=%ld strict=%ld branches=%ld\n",completed,solved,expanded);
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(f);done(pf);release(q);return 0;
}
int main(void){load99();index96();parse96();workers96(deep96);printf("tested=%ld strict=%ld branches=%ld\n",completed,solved,expanded);return 0;}

