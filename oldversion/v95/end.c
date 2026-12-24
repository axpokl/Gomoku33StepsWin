#define READ95
#include "leaf.c"
typedef struct {int parent,w,m,def,refs,d;Board before;} Edge95;
static Edge95 edge[SIZE95];static U stop95[COUNT],skip95[SIZE95];
static void inputs(void){
 char name[256],line[65536],*v[24];
 table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int i=0;i<SIZE95;i++)audit_lookup(boards[i],1)->listed=i+1;
 for(int r=0;r<2;r++){
  FILE *f=openfile(r?FOLDER "extra.csv":"map/v94/replace.csv","r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f))CHECK(!stop95[atoi(line)]++);
  done(f);
 }
 for(int part=0;part<18;part++){
  sprintf(name,OUT "wl_v91_wb4_%06d.csv",part?20+20000*(part-1):0);
  FILE *f=openfile(name,"rb");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   if(!strstr(line,":4 ")&&!strstr(line,":4,")&&!strstr(line,":4\n")&&!strstr(line,":4\r"))continue;
   CHECK(fields76(line,v)==14);int id=atoi(v[0]),def=point(v[11]);if(stop95[id])continue;Board b=targets[id].board;
   for(int ex=0;ex<2;ex++){
    const char *s=v[12+ex];
    while(*s&&*s!='\r'&&*s!='\n'){
     int w=token76(&s),m=def,d=0;CHECK(*s++==':');
     if(ex){m=token76(&s);CHECK(*s++==':');}
     while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
     if(k!=4)continue;
     Board a=b,key;put(&a,1,w);Board z=a;put(&z,0,m);canonical84(z,&key);
     Cell *p=audit_lookup(key,0);CHECK(p);int i=p->listed-1;edge[i]=(Edge95){id,w,m,def,edge[i].refs+1,d,a};
    }
   }
  }CHECK(!ferror(f));done(f);
 }
 free(table);table=NULL;
}
#ifndef CHECK95
static unsigned __stdcall try95(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[160];
 sprintf(name,FOLDER "end_%02d.csv",tid);FILE *f=openfile(name,"wb");
 sprintf(name,FOLDER "end_%02d.proof",tid);FILE *pf=openfile(name,"wb");
 for(;;){
  int i=InterlockedIncrement(&cursor);if(i>=last)break;Edge95 *j=edge+i;
  if(j->refs!=1||skip95[i])continue;
  Option opts[N];int n=choices(&j->before,opts,12);
  for(int x=0;x<n;x++){
   int m=opts[x].m;if(m==j->m)continue;
   Board b=j->before;put(&b,0,m);int ply=plys[i];
   Answer a=solve91(q,b,ply,33,1);if(!a.total)continue;
   cert(pf,i,j->w,a,&q->tr,b,ply);
   fprintf(f,"%d,%d,%s,%s,%s,%d,%d,%d,%d,%d\n",i,j->parent,coord[j->w],coord[j->m],coord[m],j->d,a.total,a.kind,a.us,a.tree);
   InterlockedIncrement(&solved);break;
  }
  if(!(InterlockedIncrement(&completed)%10000))printf("tested=%ld strict=%ld\n",completed,solved);
 }
 done(f);done(pf);release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();load_targets();start_cpu();LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=14000;read95();inputs();
 for(int t=0;t<20;t++){char path[128],buf[512];sprintf(path,FOLDER "leaf_%02d.csv",t);FILE *in=openfile(path,"r");while(fgets(buf,sizeof buf,in))skip95[atoi(buf)]=1;done(in);}
 last=SIZE95;cursor=-1;HANDLE threads[20];CHECK(cpuN>=20);
 for(int k=0;k<20;k++){threads[k]=(HANDLE)_beginthreadex(NULL,0,try95,(void*)(intptr_t)k,CREATE_SUSPENDED,NULL);CHECK(threads[k]&&SetThreadAffinityMask(threads[k],masks[k]));ResumeThread(threads[k]);}
 CHECK(WaitForMultipleObjects(20,threads,TRUE,INFINITE)==WAIT_OBJECT_0);printf("tested=%ld strict=%ld\n",completed,solved);return 0;
}
#endif
