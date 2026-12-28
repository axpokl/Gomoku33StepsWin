#define main skip109
#include "../v110/local.h"
#undef main
static unsigned (*dur9)[N];
static int tasks[100000],nt;
static int counts[100000],dd[100000],tries[100000],dur[100000];
static unsigned __stdcall test(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();Bench9*r=log9+h;
 for(;;){
 int a9=InterlockedIncrement(&cursor9);if(a9>=nt)break;int k=tasks[a9]/N,w=tasks[a9]%N;Position9*p=rows9+k;
  Board a=p->b;put(&a,1,w);CHECK(!five(&a,1,w)&&free_at(&a,p->m[w]));put(&a,0,p->m[w]);int ply=p->ply+2,cap=p->d[w];
 if(p->link[w]){CHECK(!five(&a,0,p->m[w]));continue;}
 long long st=ticks(),wo=r->work,rt=r->retries;int code=0,frame=0;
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

 int us=elapsed_us(st);counts[a9]=r->work-wo;tries[a9]=r->retries-rt;dd[a9]=code;dur[a9]=us;if(!code)InterlockedIncrement(&miss9);
 if(!(InterlockedIncrement(&done9)%1000000))printf("done=%ld missing=%ld wall=%.1f\n",done9,miss9,(ticks()-start9)/(double)hz);
 }release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;version9=108;load9();
 FILE*f0=openfile("map/v110/slow.csv","rb");char line[512],*v[20];CHECK(fgets(line,512,f0));int base=0;
 while(fgets(line,512,f0)){CHECK(fields76(line,v)==6);int i=at9[atoi(v[0])]-1;const char*s=v[1];int w=token76(&s);CHECK(i>=0&&!rows9[i].link[w]);tasks[base++]=i*N+w;}done(f0);CHECK(base==4164);
 nt=base*5;for(int i=base;i<nt;i++)tasks[i]=tasks[i%base];
 printf("recheck=%d\n",nt);
  HANDLE th[WORKERS];start9=ticks();for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,test,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE*out=openfile("map/v111/repeat.csv","wb");fprintf(out,"parent,white,run,us,work,code,retries\n");int samework=0,sameres=0,over=0,under=0,mixed=0,retry=0;
 for(int j=0;j<base;j++){int n=0,l=0,c=0,t=0;
 for(int z=j;z<nt;z+=base){int i=tasks[z]/N,w=tasks[z]%N;n+=dur[z]>10000;l+=counts[z]!=counts[j];c+=dd[z]!=dd[j];t+=tries[z]>0;
 fprintf(out,"%d,%s,%d,%d,%d,%d,%d\n",rows9[i].id,coord[w],z/base+1,dur[z],counts[z],dd[z],tries[z]);}
 samework+=!l;sameres+=!c;over+=n==5;under+=!n;mixed+=n>0&&n<5;retry+=!!t;}
 done(out);printf("same_work=%d same_code=%d always_over=%d always_under=%d mixed=%d retry=%d missed=%ld\n",samework,sameres,over,under,mixed,retry,miss9);
}
