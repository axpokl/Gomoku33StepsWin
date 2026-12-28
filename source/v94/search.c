#define AUDIT_LIBRARY
#include "../v92/audit.c"
#define PATH "map/v94/"
typedef struct {int parent,w,m,d,refs,weight,cap,prev,def;Board before;} Job93;
static Job93 jobs[COUNT];
static int queue93[COUNT],length93;
static int cmp93(const void *x,const void *y){return jobs[*(int*)y].weight-jobs[*(int*)x].weight;}
static int bound[3][130000],limit93[COUNT];
static void limits(void){
 char line[2048],*v[24]; FILE *f=openfile("map/v90/variant/positions.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==8);bound[atoi(v[0])][atoi(v[1])]=atoi(v[3]);}done(f);
 f=openfile("map/v90/variant/links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==8);int *u=&bound[atoi(v[4])][atoi(v[5])];if(*u>atoi(v[7]))*u=atoi(v[7]);}done(f);
 f=openfile(IN "third_links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==7);int *u=&limit93[atoi(v[4])],d=bound[atoi(v[0])][atoi(v[1])];CHECK(d>0&&d<=33);if(!*u||*u>d)*u=d;}done(f);
}
static void prepare(void){
 char name[256],line[65536],*v[24];
 table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int i=0;i<COUNT;i++)audit_lookup(targets[i].board,1)->listed=i+1;
 for(int ver=92;ver>=91;ver--)for(int part=0;part<(ver==92?18:17);part++){
  sprintf(name,ver==92?OUT "wl_v91_wb4_%06d.csv":IN "wl_v90_reselected_wb3_%06d.csv",part?20+20000*(part-1):0);
  FILE *f=openfile(name,"rb");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   if(!strstr(line,":4 ")&&!strstr(line,":4,")&&!strstr(line,":4\n")&&!strstr(line,":4\r"))continue;
   CHECK(fields76(line,v)==14);int id=atoi(v[0]),def=point(v[11]);Board b=parse_board(v+9);
   for(int ex=0;ex<2;ex++){
    const char *s=v[12+ex];
    while(*s&&*s!='\r'&&*s!='\n'){
     int w=token76(&s),m=def,d=0;CHECK(*s++==':');
     if(ex){m=token76(&s);CHECK(*s++==':');}
     while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
     if(k!=4)continue;
     if(ver==92){jobs[id].weight++;continue;}
     Board a=b,key;put(&a,1,w);Board z=a;put(&z,0,m);canonical84(z,&key);
     Cell *p=audit_lookup(key,0);if(!p)continue;
     int i=p->listed-1;Job93 *j=jobs+i;
     j->refs++;j->parent=id;j->w=w;j->m=m;j->d=d;j->cap=atoi(v[7]);j->prev=atoi(v[8]);j->before=a;j->def=def;
    }
   }
  }CHECK(!ferror(f));done(f);
 }
 for(int i=0;i<COUNT;i++)if(jobs[i].weight&&jobs[i].refs==1){CHECK(jobs[i].d==targets[i].cap);queue93[length93++]=i;}
 qsort(queue93,length93,sizeof(int),cmp93);printf("eligible %d\n",length93);
 FILE *out=openfile(PATH "tasks.bin","wb");CHECK(fwrite(jobs,sizeof(Job93),COUNT,out)==COUNT);done(out);
}
static unsigned __stdcall test93(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[160];
 sprintf(name,PATH "wide_%02d.csv",tid);FILE *f=openfile(name,"wb");
 sprintf(name,PATH "wide_%02d.proof",tid);FILE *pf=openfile(name,"wb");
 for(;;){
  int pos=InterlockedIncrement(&cursor);if(pos>=last)break;int i=queue93[pos];Job93 *j=jobs+i;
  Option opts[N];int n=choices(&j->before,opts,j->weight>=100?65:20);U tried[N]={0};
  for(int x=-2;x<n;x++){
   int m=x==-2?j->m:x==-1?j->def:opts[x].m;
   if(!free_at(&j->before,m)||tried[m]++)continue;
   Board b=j->before;put(&b,0,m);int ply=targets[i].ply;
   Answer a=solve91(q,b,ply,j->cap,1);if(!a.total)continue;
   cert(pf,i,j->w,a,&q->tr,b,ply);
   fprintf(f,"%d,%d,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d\n",i,j->parent,coord[j->w],coord[j->m],coord[m],j->d,j->cap,a.total,a.kind,a.us,a.tree,j->weight,j->prev);
   InterlockedIncrement(&solved);break;
  }
  if(!(InterlockedIncrement(&completed)%2000))printf("tested=%ld strict=%ld\n",completed,solved);
 }
 done(f);done(pf);release(q);return 0;
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();init_lines();load_targets();start_cpu();LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=14000;
 prepare();if(argc==2&&!strcmp(argv[1],"prepare"))return 0;CHECK(argc==1);length93=0; FILE *f0=openfile("map/v93/replace.csv","r");char line[1024];CHECK(fgets(line,sizeof line,f0));while(fgets(line,sizeof line,f0))jobs[atoi(line)].weight=0;done(f0);
 for(int i=0;i<COUNT;i++)if(jobs[i].refs==1&&jobs[i].weight){
 jobs[i].cap=33;queue93[length93++]=i;}
 qsort(queue93,length93,sizeof(int),cmp93);printf("wider=%d\n",length93);last=length93;cursor=-1;HANDLE threads[20];CHECK(cpuN>=20);
 for(int k=0;k<20;k++){threads[k]=(HANDLE)_beginthreadex(NULL,0,test93,(void*)(intptr_t)k,CREATE_SUSPENDED,NULL);CHECK(threads[k]&&SetThreadAffinityMask(threads[k],masks[k]));ResumeThread(threads[k]);}
 CHECK(WaitForMultipleObjects(20,threads,TRUE,INFINITE)==WAIT_OBJECT_0);printf("tested=%ld strict=%ld\n",completed,solved);return 0;
}

