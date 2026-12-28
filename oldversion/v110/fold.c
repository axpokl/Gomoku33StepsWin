#include "plan.h"

static int protect10[500000];
static unsigned __stdcall fold(void*arg){
 Search*q=workspace();Pack9 z={0};char name[80];sprintf(name,DEST "fold%02d.tmp",(int)(intptr_t)arg);FILE*f=openfile(name,"wb");
 for(;;){int i=InterlockedIncrement(&cursor9);if(i>=oldn)break;P*p=R+i;if(!i||protect10[i])continue;
 q->quick=0;q->deadline=ticks()+hz/100;q->cut=q->used=0;long long s=ticks();
 int d=prove(q,&p->b,p->ply,p->lim,100000000,NULL);
 if(!d&&ticks()<q->deadline)d=explicit_vct(q,&p->b,p->ply,p->lim);
 int us=elapsed_us(s);if(!d||us>9500)continue;
 z.n=0;add9(&z,d+(q->vct?128:64));pack9(&z,&q->tr,q->tr.last,0);
 fwrite(&i,4,1,f);fwrite(&us,4,1,f);fwrite(&z.n,4,1,f);fwrite(z.a,1,z.n,f);InterlockedIncrement(&done9);
 }done(f);release(q);return 0;
}
int main(){plan10();for(int i=oldn;i<nr9;i++)protect10[i]=1;
 for(int d=31;d>0;d-=2)for(int i=0;i<oldn;i++)if(R[i].ply==d)for(int w=0;w<N;w++)if(R[i].link[w]){int id=R[i].link[w]/8;if(id>=1600000||protect10[at9[id]-1])protect10[i]=1;}
 int cnt=0;for(int i=0;i<oldn;i++)cnt+=protect10[i];printf("protected=%d\n",cnt);
 LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;
 HANDLE th[WORKERS];for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,fold,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);printf("foldable=%ld\n",done9);}

