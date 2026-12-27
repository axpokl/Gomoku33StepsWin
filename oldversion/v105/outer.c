#define LIBCOVER
#include "../v104/cover.c"
#undef OUT
#define OUT "map/v105/"
static int width,off,stop;
static volatile LONG attempts;
static unsigned __stdcall hunt(void *arg){
 int k=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 sprintf(fn,OUT "plans%d_%02d.csv",off,k);FILE *f=openfile(fn,"wb");
 sprintf(fn,OUT "cert%d_%02d.proof",off,k);FILE *pf=openfile(fn,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=stop||t>=nums4)break;Trial a=jobs4[t];
  Option opts[N];int n=choices(&a.b,opts,N),hit=0;
  if(!(n==1&&opts[0].score>=900000)){
   U seen[N]={0};for(int x=0;x<n;x++)seen[opts[x].m]=1;
   int skip=n;for(int x=0;x<N;x++)if(!seen[x]&&free_at(&a.b,x))opts[n++]=(Option){x,0};
   for(int x=0;x<skip;x++)opts[x].m=a.old;
  }else n=0;
  for(int h=0;h<n&&h<width&&!hit;h++){
   int m=opts[h].m;if(m==a.old)continue;
   Board z=a.b;put(&z,0,m);if(five(&z,0,m))continue;
   int list[N],num=order4(q,z,list),pref=NONE,j;long start=ftell(pf);InterlockedIncrement(&attempts);
   for(j=0;j<num;j++){
    int w=list[j];Board b=z;put(&b,1,w);if(five(&b,1,w))break;
    Answer u={0};if(!j&&!reply4(q,b,a.ply+2,NONE,6,140,&u))break; if(!j){pref=u.move;write4(pf,q,t,w,b,a.ply+2,u);continue;}
    if(!reply4(q,b,a.ply+2,pref,15,600,&u)&&!better4(q,b,a.ply+2,j<2?14:45,&u)){
     if(j<3)break;
     Option oo[N];int l=choices(&b,oo,N),ok=0;
     for(int x=0;x<l&&x<50;x++)if(try4(q,b,a.ply+2,oo[x].m,(x+t)&7,33,&u)){ok=1;break;}
     if(!ok)break;
    }
    pref=u.move;write4(pf,q,t,w,b,a.ply+2,u);
   }
   if(j<num){CHECK(!fseek(pf,start,SEEK_SET));continue;}
   hit=1;fprintf(f,"%d,%d,%d,%ld,%ld\n",t,m,h,start,ftell(pf));InterlockedIncrement(&solved);
  }
  if(!(InterlockedIncrement(&completed)%500))printf("tested=%ld hits=%ld candidates=%ld\n",completed,solved,attempts);
 }done(f);done(pf);release(q);return 0;
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);timeBeginPeriod(1);init();init_lines();jobs4=calloc(JOB4,sizeof(Trial));char line[1024],*v[10];
 FILE *f=openfile(OUT "tasks.csv","rb");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==5);Trial *a=jobs4+nums4++;a->b=parse_board(v+3);a->old=point(v[2]);a->ply=atoi(v[1]);}done(f);
 off=atoi(argv[1]);width=atoi(argv[2]);stop=nums4;vcf_limit=500;
 long long st=ticks();workers96(hunt);printf("tested=%ld hits=%ld candidates=%ld wall=%.3f\n",completed,solved,attempts,(ticks()-st)/(double)hz);return 0;
}
