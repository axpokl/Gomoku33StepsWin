#define main search_main
#include "search.c"
#undef main
/* Report completed batch files. Parent replacements are counted only when
   every legal white reply has a within-bound proof or Rapfi confirmation. */
static long long totalParents,strictParents,fullParents,localLeaves,rapfiLeaves,missingLeaves,adoptedLocal,adoptedRapfi,defaults,attemptedUs,attemptedNodes;
static int maxUs;
static U seen[COUNT];
static FILE *missingFile;
typedef struct {int key;Answer answer;} Correction;
static Correction *patches;static int patchN,patchCap;
static int cmp_patch(const void *a,const void *b){return ((const Correction*)a)->key-((const Correction*)b)->key;}
static void read_retry_set(const char *prefix){
 char file[128],line[1024];
 for(int k=0;k<56;k++){
  snprintf(file,sizeof file,OUT "retry_%s%02d.csv",prefix,k);FILE *f=fopen(file,"r");if(!f)break;
  snprintf(file,sizeof file,OUT "retry_%s%02d.proof",prefix,k);FILE *pf=openfile(file,"rb");snprintf(file,sizeof file,OUT "retry_rapfi_%s%02d.csv",prefix,k);FILE *lf=openfile(file,"r");Trace tr={0};tr.active=1;
  while(fgets(line,sizeof line,f)){
   int id,w,m,d,kind,frame,us,work,tree;CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d",&id,&w,&m,&d,&kind,&frame,&us,&work,&tree)==9);
   if(!kind)continue;CHECK(id>=0&&id<COUNT&&w>=0&&w<N&&m>=0&&m<N&&frame>=0&&frame<8);Target *t=targets+id;
   Board b=t->board;put(&b,1,w);CHECK(!five(&b,1,w));put(&b,0,m);CHECK(d>=t->ply+2&&d<=t->cap&&(d&1)&&!!five(&b,0,m)==(d==t->ply+2));
   if(kind==4){int ok=0;char rec[1024],*r[24];while(fgets(rec,sizeof rec,lf)){
    CHECK(fields76(rec,r)==11);if(atoi(r[0])!=(id*N+w)*8+frame||atoi(r[1])!=rot[frame][m]||atoi(r[6])!=d)continue;
    CHECK(atoi(r[2])==t->ply+2&&atoi(r[3])==t->cap&&r[5][0]=='-'&&r[5][1]=='M'&&atoi(r[5]+2)==d-t->ply-2&&atoi(r[7])==atoi(r[8]));ok=1;break;
   }CHECK(ok);}else{CHECK(kind>=1&&kind<=3&&us<=100000);if(kind>=2){int j;CHECK(fread(&j,4,1,pf)==1&&j==id&&get83(pf)==w&&get83(pf)==kind&&get83(pf)==d);tr.n=0;tr.last=decode83(pf,&tr,d-t->ply-2,1);CHECK(tree==1+tree_size(&tr,tr.last)&&replay_win(&tr,&b,1,kind-2,d-t->ply-2));}}
   if(patchN==patchCap){patchCap=patchCap?patchCap*2:128;patches=realloc(patches,patchCap*sizeof *patches);CHECK(patches);}patches[patchN++]=(Correction){id*N+w,{m,d,kind,work,tree,us,0}};
  }CHECK(fgetc(pf)==EOF);done(f);done(pf);done(lf);free(tr.v);
 }
}
static void load_retries(void){
 read_retry_set("");FILE *f=fopen(OUT "retry_batches.txt","r");int id;
 if(f){while(fscanf(f,"%d",&id)==1){char prefix[32];snprintf(prefix,sizeof prefix,"%d_",id);read_retry_set(prefix);}done(f);}
 if(patchN){qsort(patches,patchN,sizeof *patches,cmp_patch);for(int j=1;j<patchN;j++)CHECK(patches[j-1].key!=patches[j].key);}printf("independently replayed retry corrections=%d\n",patchN);
}
static void print_board(FILE *f,Board b){for(int c=0;c<2;c++){for(int m=0;m<N;m++)if(has(&b,c,m))fputs(coord[m],f);if(!c)fputc(',',f);}}
typedef struct {int start,end;} Range;
static CRITICAL_SECTION sumLock;
static unsigned __stdcall scan(void *arg){
 Range range=*(Range*)arg;
 int start=range.start,end=range.end;
 long long batch_totalParents=0,batch_strictParents=0,batch_fullParents=0,batch_localLeaves=0,batch_rapfiLeaves=0,batch_missingLeaves=0,batch_adoptedLocal=0,batch_adoptedRapfi=0,batch_defaults=0,batch_attemptedUs=0,batch_attemptedNodes=0;
 int batch_maxUs=0;
 char file[128],line[65536],*r[24];long long batch=0;
 snprintf(file,sizeof file,OUT "wl_v91_wb4_%06d.csv",start);FILE *map=openfile(file,"wb");
 fputs("parent,source_layer,source_id,source_white,source_black,frame,ply,limit,max,black,white,default_black,default_white_total_kind,exception_white_black_total_kind\n",map);
 for(int w=0;w<56;w++){
  snprintf(file,sizeof file,OUT "expand_%d_%02d.csv",start,w);FILE *f=fopen(file,"r");if(!f){CHECK(w>=20);break;}
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,r)==14);int id=atoi(r[0]);CHECK(id>=start&&id<end&&!seen[id]++&&!rootVerified[id]);Target *t=targets+id;
   int local=atoi(r[9]),rapfi=atoi(r[10]),missing=atoi(r[11]);CHECK(local+rapfi+missing==N-t->ply);
   batch_totalParents++;batch++;int max=atoi(r[12]);
   Answer child[N]={{0}};char *s=r[13];while(*s&&*s!='\r'&&*s!='\n'){
    int w,m,d,k,u,work,tree,n=0;int values[7];
    for(int col=0;col<7;col++){
     CHECK(*s>='0'&&*s<='9');int value=0;
     while(*s>='0'&&*s<='9')value=value*10+*s++-'0';
     values[col]=value;if(col<6)CHECK(*s++==':');
    }
    w=values[0];m=values[1];d=values[2];k=values[3];u=values[4];work=values[5];tree=values[6];if(*s==' ')s++;
    CHECK(w>=0&&w<N&&free_at(&t->board,w));
    if(!k&&patchN){Correction key={id*N+w,{0}},*fix=bsearch(&key,patches,patchN,sizeof *patches,cmp_patch);if(fix){Answer a=fix->answer;m=a.move;d=a.total;k=a.kind;u=a.us;work=a.work;tree=a.tree;missing--;if(k==4)rapfi++;else local++;if(d>max)max=d;}}
    child[w]=(Answer){m,d,k,work,tree,u,0};
    batch_attemptedUs+=u;batch_attemptedNodes+=work;if(u>batch_maxUs)batch_maxUs=u;if(m==atoi(r[8])&&k)batch_defaults++;
    if(!k){EnterCriticalSection(&sumLock);Board b=t->board;put(&b,1,w);fprintf(missingFile,"%d,%d,%d,%s,%s,%d,%d,%s,%s,",id,t->layer,t->id,(t->w<N?coord[t->w]:""),(t->m<N?coord[t->m]:""),t->frame,t->cap,coord[w],m<N?coord[m]:"");print_board(missingFile,b);fputc('\n',missingFile);LeaveCriticalSection(&sumLock);}
   }
   batch_localLeaves+=local;batch_rapfiLeaves+=rapfi;batch_missingLeaves+=missing;
   if(!missing){batch_fullParents++;batch_adoptedLocal+=local;batch_adoptedRapfi+=rapfi;if(!rapfi)batch_strictParents++;}
   if(!missing){int defaultMove=atoi(r[8]);CHECK(defaultMove>=0&&defaultMove<N&&free_at(&t->board,defaultMove));
    fprintf(map,"%d,%d,%d,%s,%s,%d,%d,%d,%d,",id,t->layer,t->id,(t->w<N?coord[t->w]:""),(t->m<N?coord[t->m]:""),t->frame,t->ply,t->cap,max);print_board(map,t->board);fprintf(map,",%s,",coord[defaultMove]);
    for(int pass=0;pass<2;pass++){int n=0;for(int w=0;w<N;w++)if(free_at(&t->board,w)){
      Answer a=child[w];CHECK(a.total&&a.move<N);if((a.move!=defaultMove)!=pass)continue;
      if(n++)fputc(' ',map);
      fputs(coord[w],map);fputc(':',map);
      if(pass){fputs(coord[a.move],map);fputc(':',map);}
      if(a.total>=10)fputc('0'+a.total/10,map);
      fputc('0'+a.total%10,map);fputc(':',map);fputc('0'+a.kind,map);
     }fputc(pass?'\n':',',map);}
   }
  }done(f);
 }
 done(map);for(int id=start;id<end;id++)CHECK(seen[id]||rootVerified[id]);printf("batch %d..%d rows=%lld\n",start,end,batch);
EnterCriticalSection(&sumLock);
 totalParents+=batch_totalParents;
 strictParents+=batch_strictParents;
 fullParents+=batch_fullParents;
 localLeaves+=batch_localLeaves;
 rapfiLeaves+=batch_rapfiLeaves;
 missingLeaves+=batch_missingLeaves;
 adoptedLocal+=batch_adoptedLocal;
 adoptedRapfi+=batch_adoptedRapfi;
 defaults+=batch_defaults;
 attemptedUs+=batch_attemptedUs;
 attemptedNodes+=batch_attemptedNodes;
 if(batch_maxUs>maxUs)maxUs=batch_maxUs;
 LeaveCriticalSection(&sumLock);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();load_targets();load_root_results();
 load_retries();
 int *heads=calloc(HSIZE,4),*next=calloc(COUNT,4);CHECK(heads&&next);for(int i=0;i<COUNT;i++){int h=hash84(targets[i].board);for(int j=heads[h];j;j=next[j-1])CHECK(!same(&targets[i].board,&targets[j-1].board));next[i]=heads[h];heads[h]=i+1;}free(heads);free(next);
 missingFile=openfile(OUT "fourth_missing.csv","wb");fputs("target,source_layer,source_id,source_white,source_black,frame,limit,third_white,attempted_black,black_stones,white_stones\n",missingFile);
 Range ranges[18];int count=0;
 FILE *f=openfile(OUT "completed_batches.txt","r");int a,b;
 while(fscanf(f,"%d,%d",&a,&b)==2){CHECK(count<18&&(!count?a==0:ranges[count-1].end==a));ranges[count++]=(Range){a,b};}done(f);
 start_cpu();InitializeCriticalSection(&sumLock);HANDLE jobs[18];
 for(int i=0;i<count;i++){
  jobs[i]=(HANDLE)_beginthreadex(NULL,0,scan,ranges+i,CREATE_SUSPENDED,NULL);CHECK(jobs[i]);
  CHECK(SetThreadAffinityMask(jobs[i],masks[(i+cpuN-1)%cpuN]));ResumeThread(jobs[i]);
 }
 CHECK(WaitForMultipleObjects(count,jobs,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int i=0;i<count;i++)CloseHandle(jobs[i]);
 DeleteCriticalSection(&sumLock);done(missingFile);
 int root=0;for(int id=0;id<COUNT;id++)root+=rootVerified[id];
 FILE *out=openfile(OUT "fourth_summary.csv","wb");fputs("root_fast,expanded_parents,strict_parents,hybrid_or_strict_parents,incomplete_parents,local_leaf_paths,rapfi_leaf_paths,missing_leaf_paths,adopted_local_leaf_paths,adopted_rapfi_leaf_paths,default_paths,search_us,search_nodes,max_search_us,not_processed\n",out);
 fprintf(out,"%d,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%d,%lld\n",root,totalParents,strictParents,fullParents,totalParents-fullParents,localLeaves,rapfiLeaves,missingLeaves,adoptedLocal,adoptedRapfi,defaults,attemptedUs,attemptedNodes,maxUs,(long long)COUNT-root-totalParents);done(out);
 printf("expanded=%lld strict=%lld fully hybrid/strict=%lld missing=%lld local leaf paths=%lld rapfi leaf paths=%lld\n",totalParents,strictParents,fullParents,missingLeaves,localLeaves,rapfiLeaves);return 0;
}







