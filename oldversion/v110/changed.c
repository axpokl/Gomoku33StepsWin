#define main skip109
#include "local.h"
#undef main
static unsigned (*dur9)[N];
static int tasks[15000000],nt;
static unsigned __stdcall test(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();Bench9*r=log9+h;
 for(;;){
 int a9=InterlockedIncrement(&cursor9);if(a9>=nt)break;int k=tasks[a9]/N,w=tasks[a9]%N;Position9*p=rows9+k;
  Board a=p->b;put(&a,1,w);CHECK(!five(&a,1,w)&&free_at(&a,p->m[w]));put(&a,0,p->m[w]);int ply=p->ply+2,cap=p->d[w];
 if(p->link[w]){CHECK(!five(&a,0,p->m[w]));continue;}
 long long st=ticks();int code=0,frame=0;
 if(five(&a,0,p->m[w])){CHECK(cap==ply);code=ply;}
 else{
 CHECK(cap>ply);int cut=0;
 for(int j=0;j<14;j++){
 if(j==4&&!cut&&version9==107)break;
 q->quick=(j==0||j==2||j==4||j==6||j==8||j==10||j==12)?0:2;
 frame=j<2||j==4||j==5?0:j<4?3:(j-5)&7;
 Board b=frame?turn(&a,frame):a;
 int ms=j<4?96:j<8?1300:3500;
 q->deadline=ticks()+hz*ms/1000;q->cut=0;q->used=0;
 int d=prove(q,&b,ply,cap,100000000,NULL);r->work+=q->used;cut|=q->cut;
 if(!d&&ticks()<q->deadline){d=explicit_vct(q,&b,ply,cap);r->work+=q->used;cut|=q->cut;}
 if(d){CHECK(d>ply&&d<=cap&&(d&1));code=d+(q->vct?128:64);break;}
 r->retries++;if(j>=4&&!cut)break;
 }
 }

 int us=elapsed_us(st);dur9[k][w]=us;p->code[w]=code;if(!code)InterlockedIncrement(&miss9);
 if(!(InterlockedIncrement(&done9)%1000000))printf("done=%ld missing=%ld wall=%.1f\n",done9,miss9,(ticks()-start9)/(double)hz);
 }release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;version9=108;load9();
 dur9=calloc(nr9,sizeof(*dur9));CHECK(dur9);
 FILE*input=openfile("map/v110/changes.csv","rb");char line[512],*v[20];CHECK(fgets(line,sizeof line,input));
 while(fgets(line,sizeof line,input)){CHECK(fields76(line,v)==8);if(atoi(v[7]))continue;int i=atoi(v[0]);const char*s=v[2];int w=token76(&s);CHECK(!rows9[i].link[w]);tasks[nt++]=i*N+w;}done(input);
 printf("recheck=%d\n",nt);
  HANDLE th[WORKERS];start9=ticks();for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,test,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE*out=openfile("map/v110/slow_changed.csv","wb");fprintf(out,"parent,white,black,us,total,cap\n");int cnt[6]={0},peak=0;
 for(int j=0;j<nt;j++){int i=tasks[j]/N,w=tasks[j]%N,u=dur9[i][w],d=rows9[i].code[w]&63;cnt[!d?5:u<=1000?0:u<=10000?1:u<=25000?2:u<=100000?3:4]++;if(u>peak)peak=u;
 if(!d||u>10000)fprintf(out,"%d,%s,%s,%d,%d,%d\n",rows9[i].id,coord[w],coord[rows9[i].m[w]],u,d,rows9[i].d[w]);}
 done(out);printf("checked=%d <=1=%d <=10=%d <=25=%d <=100=%d >100=%d failed=%d peak=%d wall=%.2f\n",nt,cnt[0],cnt[1],cnt[2],cnt[3],cnt[4],cnt[5],peak,(ticks()-start9)/(double)hz);
}
