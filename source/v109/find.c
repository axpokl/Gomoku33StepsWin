#define main oldmain109
#include "vct.c"
#undef main
static U (*prior9)[N];
static volatile LONG resolved9;
static int trial9(Search*q,Board a,int ply,int limit,int s,int*cost,int*frames){
 int frame=(s&7);Board b=turn(&a,frame);long long t=ticks();int d=0;
 q->deadline=t+hz*93/1000;q->quick=(s/8)%2?2:0;
 int cap=s<16?limit:s<32?33:s<48?limit:s<64?limit:33;
 if(s>=32&&s<48)d=explicit_vct(q,&b,ply,cap);
 else if(s>=48){
 setup(q,&b);q->vct=1;q->cut=q->used=0;q->left=100000000;
 int depth=white(q,cap-ply,NULL,1);
 if(depth>0){CHECK(replay_win(&q->tr,&b,1,1,depth));d=ply+depth;}
 }else d=prove(q,&b,ply,cap,100000000,NULL);
 *cost=elapsed_us(t);*frames=frame;
 return d>ply&&d<=limit&&*cost<=100000?d:0;
}
static unsigned __stdcall find9(void*arg){
 Search*q=workspace();char name[128];sprintf(name,OUT9 "probe%02d.csv",(int)(intptr_t)arg);FILE*f=openfile(name,"wb");
 for(;;){
 int k=InterlockedIncrement(&cursor9);if(k>=nr9)break;Position9*p=rows9+k;
 for(int w=0;w<N;w++)if(p->d[w]&&!p->link[w]&&!prior9[k][w]){
 Board b=p->b;put(&b,1,w);put(&b,0,p->m[w]);int us,frame,d=0,s;long long st=ticks();
 for(s=0;s<80;s++){d=trial9(q,b,p->ply+2,p->d[w],s,&us,&frame);if(d)break;}
 if(d)InterlockedIncrement(&resolved9);
 fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d\n",p->id,w,p->ply+2,p->d[w],s,d,us,elapsed_us(st));fflush(f);
 if(!(InterlockedIncrement(&done9)%20))printf("checked=%ld passed=%ld\n",done9,resolved9);
 }
 }done(f);release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();version9=108;timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;load9();
 prior9=calloc(nr9,N);FILE*src=openfile(OUT9 "baseline108.bin","rb");CHECK(fread(prior9,N,nr9,src)==nr9);done(src);
 HANDLE th[WORKERS];for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,find9,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);printf("checked=%ld passed=%ld\n",done9,resolved9);
}
