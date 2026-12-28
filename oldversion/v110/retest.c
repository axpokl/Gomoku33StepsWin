#define main skip109
#include "../v109/vct.c"
#undef main
static unsigned (*dur9)[N];
static int tasks[400000],nt;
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
 if(!(InterlockedIncrement(&done9)%25000))printf("done=%ld missing=%ld wall=%.1f\n",done9,miss9,(ticks()-start9)/(double)hz);
 }release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;version9=108;load9();
 dur9=calloc(nr9,sizeof(*dur9));CHECK(dur9);
 FILE*src=openfile(OUT9 "time108.bin","rb");CHECK(fread(dur9,sizeof(*dur9),nr9,src)==nr9);done(src);
 for(int i=0;i<nr9;i++)for(int w=0;w<N;w++)if(dur9[i][w]>=1000&&dur9[i][w]<=10000){CHECK(nt<400000&&!rows9[i].link[w]&&rows9[i].d[w]);tasks[nt++]=i*N+w;}
 printf("recheck=%d\n",nt);
  HANDLE th[WORKERS];start9=ticks();for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,test,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 src=openfile(OUT9 "time108.bin","rb");FILE*out=openfile("map/v110/retest.csv","wb");fprintf(out,"row,parent,w,old_us,new_us,total\n");int over=0,at=0;
 for(int i=0;i<nr9;i++){unsigned t[N];CHECK(fread(t,4,N,src)==N);for(int w=0;w<N;w++)if(t[w]>=1000&&t[w]<=10000){over+=dur9[i][w]>10000;at+=t[w]==1000;fprintf(out,"%d,%d,%d,%u,%u,%d\n",i,rows9[i].id,w,t[w],dur9[i][w],rows9[i].code[w]&63);}}
 done(src);done(out);printf("checked=%d at1ms=%d over10=%d missing=%ld wall=%.2f\n",nt,at,over,miss9,(ticks()-start9)/(double)hz);
}
