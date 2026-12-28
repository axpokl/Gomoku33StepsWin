#define main skip109
#include "final.h"
#undef main

typedef struct {long long n,work,black,nodes,inner,us,steps;int peak,maxw,maxn,maxi;} Cell;
static Cell cells[20][6][3][40];
static int bucket(int x){int top[]={0,1,5,10,20,50,100,200,500,1000,2000,5000,10000,20000,50000,INT_MAX};int j=0;while(x>top[j])j++;return j;}
static int timeslot(int us){int top[]={10,50,100,500,1000,5000,10000,25000,50000,100000,INT_MAX};int j=0;while(us>top[j])j++;return j;}
static int count_inner(Trace*t,int k){int n=0;while(k){int c=t->v[k].child;if(c)n+=1+count_inner(t,c);k=t->v[k].next;}return n;}
static unsigned (*work14)[N],(*dur9)[N];
static int tasks[160000000],nt;
static unsigned __stdcall test(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();Bench9*r=log9+h;
 for(;;){
 int a9=InterlockedIncrement(&cursor9);if(a9>=nt)break;int k=tasks[a9]/N,w=tasks[a9]%N;Position9*p=rows9+k;
  Board a=p->b;put(&a,1,w);CHECK(!five(&a,1,w)&&free_at(&a,p->m[w]));put(&a,0,p->m[w]);int ply=p->ply+2,cap=p->d[w];
 if(p->link[w]){CHECK(!five(&a,0,p->m[w]));continue;}
 q->white_desc=q->visits[0]=q->visits[1]=0;long long st=ticks();int code=0,frame=0;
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

 int us=elapsed_us(st);dur9[k][w]=us;
 if(code){int l=(code&63)-ply,mode=code>>6,nodes=1+(mode?tree_size(&q->tr,q->tr.last):0),work=q->visits[0]+q->visits[1];int black=work;work+=q->white_desc;work14[k][w]=work;
 int inner=mode&&q->tr.last?1+count_inner(&q->tr,q->tr.last):0;CHECK(l>=0&&l<=12&&!(l&1)&&inner<nodes);
 int bins[6]={timeslot(us),l,bucket(work),bucket(black),bucket(nodes-1),bucket(inner)};
 for(int b=0;b<6;b++){Cell*g=&cells[h][b][mode][bins[b]];g->n++;g->work+=work;g->black+=black;g->nodes+=nodes-1;g->inner+=inner;g->us+=us;g->steps+=l;
 if(us>g->peak)g->peak=us;if(work>g->maxw)g->maxw=work;if(nodes-1>g->maxn)g->maxn=nodes-1;if(inner>g->maxi)g->maxi=inner;}}
 p->code[w]=code;if(!code)InterlockedIncrement(&miss9);
 if(!(InterlockedIncrement(&done9)%5000000))printf("done=%ld missing=%ld wall=%.1f\n",done9,miss9,(ticks()-start9)/(double)hz);
 }release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;version9=108;load9();
 work14=calloc(nr9,sizeof(*work14));CHECK(work14);dur9=calloc(nr9,sizeof(*dur9));CHECK(dur9);
 for(int i=0;i<nr9;i++)for(int w=0;w<N;w++)if(rows9[i].d[w]&&!rows9[i].link[w]){CHECK(nt<160000000);tasks[nt++]=i*N+w;};
 printf("recheck=%d\n",nt);
  HANDLE th[WORKERS];start9=ticks();for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,test,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE*out=openfile("map/v115/over.csv","wb");fprintf(out,"parent,white,black,us,total,cap,work\n");int cnt[6]={0},peak=0;
 for(int j=0;j<nt;j++){int i=tasks[j]/N,w=tasks[j]%N,u=dur9[i][w],d=rows9[i].code[w]&63;cnt[!d?5:u<=1000?0:u<=10000?1:u<=25000?2:u<=100000?3:4]++;if(u>peak)peak=u;
 if(!d||u>10000||work14[i][w]>5000)fprintf(out,"%d,%s,%s,%d,%d,%d,%u\n",rows9[i].id,coord[w],coord[rows9[i].m[w]],u,d,rows9[i].d[w],work14[i][w]);}
 done(out);out=openfile("map/v115/final_bins.csv","wb");
 fprintf(out,"axis,mode,bin,n,work,black,descendants,internal,us,steps,max_us,max_work,max_desc,max_inner\n");
 for(int h=0;h<20;h++)for(int b=0;b<6;b++)for(int m=0;m<3;m++)for(int l=0;l<40;l++){Cell*g=&cells[h][b][m][l];if(g->n)fprintf(out,"%d,%d,%d,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%d,%d,%d,%d\n",b,m,l,g->n,g->work,g->black,g->nodes,g->inner,g->us,g->steps,g->peak,g->maxw,g->maxn,g->maxi);}
 done(out);printf("checked=%d <=1=%d <=10=%d <=25=%d <=100=%d >100=%d failed=%d peak=%d wall=%.2f\n",nt,cnt[0],cnt[1],cnt[2],cnt[3],cnt[4],cnt[5],peak,(ticks()-start9)/(double)hz);
 int full=0;for(int d=31;d>=1;d-=2)for(int i=0;i<nr9;i++)if(rows9[i].ply==d){Position9*p=rows9+i;int max=0;
 for(int w=0;w<N;w++)if(p->d[w]){int z=p->link[w]?rows9[at9[p->link[w]/8]-1].bound:p->code[w]&63;CHECK(z&&z<=p->d[w]);if(z>max)max=z;}CHECK(max&&max<=p->lim);p->bound=max;full++;}
 printf("full=%d H8=%d\n",full,rows9[at9[0]-1].bound);CHECK(full==nr9&&nt==113889603&&!miss9);
}
