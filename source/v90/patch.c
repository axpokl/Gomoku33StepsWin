#include "repair_graph.h"
typedef struct {int k,old,m,d,budget,kind,how,us,work,tree,protect,selected,seen,bad;} Alt90;
static Alt90 *alt90;static int nalt90,*idxAlt;
static char fileList[600][160];static int files;
static void list90(const char *pattern){
 WIN32_FIND_DATAA f;HANDLE h=FindFirstFileA(pattern,&f);if(h==INVALID_HANDLE_VALUE)return;
 do{if(!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)){CHECK(files<600);snprintf(fileList[files++],160,D90 "%s",f.cFileName);}}while(FindNextFileA(h,&f));FindClose(h);
}
static void readAlt90(void){
 idxAlt=calloc(nt90+1,4);alt90=calloc(100000,sizeof(Alt90));CHECK(idxAlt&&alt90);
 char line[256];FILE *f=openfile(D90 "trial_results.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  Alt90 *a=alt90+(++nalt90);CHECK(nalt90<100000);
  CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&a->k,&a->old,&a->m,&a->d,&a->budget,&a->kind,&a->how,&a->us,&a->work,&a->tree,&a->protect,&a->selected)==12);
  CHECK(a->k>0&&a->k<=nt90&&!idxAlt[a->k]);idxAlt[a->k]=nalt90;Task90 *r=tt90+a->k;
  CHECK(a->old==r->lock&&a->m<N&&a->d>pp90[r->parent].ply+1&&a->d<=r->cap&&a->d%2&&a->protect==r->protectedMove&&a->selected==r->oldSelected);
  Board b=taskBoard(a->k);CHECK(free_at(&b,a->m));put(&b,0,a->m);
  CHECK(!!five(&b,0,a->m)==(a->d==pp90[r->parent].ply+2));
  if(a->kind==1){CHECK(a->how==5&&a->us<=100000&&a->tree==1);a->seen=1;}
 }
 done(f);
 files=0;list90(D90 "trial_*.proof");
 for(int i=0;i<files;i++){
  f=openfile(fileList[i],"rb");Trace tr={0};tr.active=1;int k;for(;;){
   CHECK(fread(&k,4,1,f)==1);if(!k)break;CHECK(k>0&&k<=nt90&&idxAlt[k]);Alt90 *a=alt90+idxAlt[k];CHECK(a->kind>=2&&a->kind<=3&&a->how==6&&a->us<=100000&&!a->seen);
   Board b=taskBoard(k);put(&b,0,a->m);tr.n=0;tr.last=decode83(f,&tr,a->d-pp90[tt90[k].parent].ply-2,1);
   CHECK(a->tree==1+tree90(&tr,tr.last)&&replay_win(&tr,&b,1,a->kind-2,a->d-pp90[tt90[k].parent].ply-2));a->seen=1;
  }
  CHECK(fgetc(f)==EOF&&!ferror(f));done(f);free(tr.v);
 }
 files=0;list90(D90 "rapfi_*.csv");list90(D90 "trial_*_*.csv");
 for(int i=0;i<files;i++){
  f=openfile(fileList[i],"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   int k,m,p,c,b,d,x,y,ms,dep;char ev[32];CHECK(sscanf(line,"%d,%d,%d,%d,%d,%31[^,],%d,%d,%d,%d,%d",&k,&m,&p,&c,&b,ev,&d,&x,&y,&ms,&dep)==11&&k>0&&k<=nt90);
   if(!idxAlt[k])continue;Alt90 *a=alt90+idxAlt[k];if(m!=a->m||a->kind!=4)continue;
   if(x==y&&!strncmp(ev,"+M",2))a->bad=1;
   if(d&&d==a->d&&b==a->budget){
    CHECK(x==y&&!strncmp(ev,"-M",2)&&p+number76(ev+2,33)==d&&d<=c&&c==tt90[k].cap&&p==pp90[tt90[k].parent].ply+2);
    Board q=taskBoard(k);put(&q,0,m);CHECK(x<N&&free_at(&q,x));a->seen=1;
   }
  }done(f);
 }
 for(int i=1;i<=nalt90;i++)CHECK(alt90[i].seen);
}
static int accepted90(Alt90 *a){return !a->bad&&(a->protect<2||a->m==a->old);}
int main(void){
 setbuf(stdout,NULL);graph89();getPrevious();select90();enumerate90();lockOld();readAlt90();
 /* First-expansion links may be replaced when all affected earlier paths
    use the new bound. Existing base children remain fixed. */
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->board,t);
  for(int w=0;w<N;w++)if(p->limit[w]){
   int t;Board b=appendWhite(views,w,&t);int k=find90(&b,0,0,0,0);
   if(k&&idxAlt[k]&&nodes89[p->edges[w]].parent>0&&nodes89[p->edges[w]].parent<=BASE_COUNT)alt90[idxAlt[k]].protect=2;
  }
 }
 FILE *f=openfile(D90 "variant/accepted_trials.csv","wb"),*bad=openfile(D90 "variant/blocked_trials.csv","wb"),*patch=openfile(D90 "variant/replacements.csv","wb");
 const char *head="task,old_move,move,total,budget,kind,how,us,work,tree,protected,old_selected\n";fputs(head,f);fputs(head,bad);
 fputs("layer,parent,white,old_black,new_black,old_limit,total,task,kind\n",patch);
 int n=0,blocked=0,patches=0,patchParents=0;
 for(int i=1;i<=nalt90;i++){
  Alt90 *a=alt90+i;int good=accepted90(a);FILE *out=good?f:bad;
  fprintf(out,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",a->k,a->old,a->m,a->d,a->budget,a->kind,a->how,a->us,a->work,a->tree,a->protect,a->selected);n+=good;blocked+=!good;
 }
 done(f);done(bad);
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->board,t);int n=0;
  for(int w=0;w<N;w++)if(p->limit[w]){
   int t;Board b=appendWhite(views,w,&t);int k=find90(&b,0,0,0,0);if(!k||!idxAlt[k])continue;
   Alt90 *a=alt90+idxAlt[k];if(!accepted90(a)||a->m==a->old)continue;
   CHECK((!nodes89[p->edges[w]].parent||nodes89[p->edges[w]].parent>BASE_COUNT)&&a->d<=p->limit[w]);
   if(rot[t][p->move[w]]!=a->old){Board q=p->board;put(&q,1,w);t=equalMove(q,b,p->move[w],a->old);CHECK(t>=0);}
   int m=rot[inv[t]][a->m];CHECK(m!=w&&free_at(&p->board,m));
   fprintf(patch,"%d,%d,%s,%s,%s,%d,%d,%d,%d\n",i>=BASE_COUNT,p->number,coord[w],coord[p->move[w]],coord[m],p->limit[w],a->d,k,a->kind);
   patches++;n++;
  }if(n)patchParents++;
 }
 done(patch);printf("trial accepted=%d blocked=%d old edges changed=%d old rows=%d\n",n,blocked,patches,patchParents);return 0;
}
