#define RESULT9 "final"
#define HIST9 0
#define main first109
#include "vct.c"
#undef main
static unsigned (*dur9)[N];
static volatile LONG tries109,over109;
typedef struct{U *a;int n,cap;} Pack9;
static void add9(Pack9*b,int v){
 if(b->n>=b->cap){b->cap=b->cap?b->cap*2:65536;b->a=realloc(b->a,b->cap);CHECK(b->a);}
 b->a[b->n++]=v;
}
static void pack9(Pack9*b,Trace*t,int k,int frame){
 int ix=b->n;add9(b,0);int n=0;
 for(;k;k=t->v[k].next){
 Step w=t->v[k];CHECK(w.child);Step m=t->v[w.child];CHECK(!m.next&&m.move<N);
 add9(b,w.move==NONE?NONE:rot[inv[frame]][w.move]);add9(b,rot[inv[frame]][m.move]);pack9(b,t,m.child,frame);n++;
 }CHECK(n<=226);b->a[ix]=n;
}
static unsigned __stdcall cert9(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();Bench9*r=log9+h;char name[200];
 sprintf(name,OUT9 "proof%d_%02d.dat",version9,h);FILE*f=openfile(name,"wb");setvbuf(f,NULL,_IOFBF,1<<20);Pack9 z={0};
 for(;;){
 int k=InterlockedIncrement(&cursor9);if(k>=nr9)break;Position9*p=rows9+k;z.n=0;
 for(int w=0;w<N;w++)if(p->d[w]){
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
 int us=elapsed_us(st);dur9[k][w]=us;r->us+=us;if(us>r->peak)r->peak=us;
 if(us>100000)r->slow++;if(us>100000)InterlockedIncrement(&over109);
 if(!code){InterlockedIncrement(&miss9);}
 p->code[w]=code;add9(&z,code);
 if(code>63)pack9(&z,&q->tr,q->tr.last,frame);
 }
 CHECK(fwrite(&k,4,1,f)==1&&fwrite(&z.n,4,1,f)==1&&fwrite(z.a,1,z.n,f)==z.n);
 if(!(InterlockedIncrement(&done9)%5000))printf("rows=%ld missed=%ld over100ms=%ld wall=%.2f\n",done9,miss9,over109,(ticks()-start9)/(double)hz);
 }
 free(z.a);done(f);release(q);return 0;
}
static void store9(void){
 char nm[200];sprintf(nm,OUT9 "time%d.bin",version9);FILE*f=openfile(nm,"wb");
 CHECK(fwrite(dur9,sizeof(*dur9),nr9,f)==nr9);done(f);
}
int main(int argc,char**argv){
 setbuf(stdout,NULL);CHECK(argc==2);version9=atoi(argv[1]);CHECK(version9==108||version9==107);
 init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;load9();
 dur9=calloc(nr9,sizeof(*dur9));CHECK(dur9);
 HANDLE th[WORKERS];start9=ticks();for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,cert9,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);store9();summarize9();return 0;
}
