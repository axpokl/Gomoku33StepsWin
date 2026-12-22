/* Forensics only. Recreate the fallback selection for unproved v75 records.
   Never invoke any historical search, engine or book writer. */
#define FORENSIC82 1
#include "../v75/expand.c"
#define REJECT "history/rejected_v82/wl_"
#define V73PATH REJECT "h8_blackleaf_fast_few_sym_same_v73"
#define V75PATH REJECT "v74_h8_33_mono_fast_few_sym_same_v75"
static Record75 records[206785];
static int parentId[MAXO][N];
static unsigned char prior[25697][N];
static int readhead(FILE *f,int *hd,int count){return fread(hd,sizeof(int),count,f)==(size_t)count;}
int main(void){
 init();init_lines();restore(SRC);Plan old=read_plan(2);
 stems[2]=BOOK74;plan=read_plan(2);
 CHECK(plan.count==2747&&old.count==4790);
 int *by=calloc(n+1,sizeof(int));CHECK(by);
 for(int i=0;i<plan.count;i++){
  Place s=plan.p[i];orig[i].b=turn(&db[s.source].b,inv[s.view]);by[s.source]=i+1;
 }
 for(int i=1;i<=n;i++)if(db[i].visited){
  Node *u=db+i;int h=u->hash&(HSIZE-1);u->next=heads[h];heads[h]=i;
 }
 int hd[6];FILE *f=openfile(V75PATH "_fill_e1.tree.rejected","rb");
 CHECK(readhead(f,hd,6)&&hd[0]==0x7501&&hd[1]+hd[2]==25697&&hd[3]==181088);
 CHECK(fread(records,sizeof(Record75),206785,f)==206785);done(f);
 for(int i=2747;i<25697;i++){
  Record75 r=records[i];CHECK(r.parent>=0&&r.parent<2747&&r.w<N);
  parentId[r.parent][r.w]=i;
 }
 f=openfile(V73PATH "_e1.tree.rejected","rb");
 CHECK(readhead(f,hd,5)&&hd[0]==0x7301&&hd[2]==315774);
 int *match=calloc(hd[2],sizeof(int));CHECK(match);
 for(int i=0;i<hd[2];i++){
  Step73 e;CHECK(fread(&e,sizeof e,1,f)&&e.parent>=0&&e.parent<old.count);
  Place s=old.p[e.parent];int j=by[s.source]-1;if(j<0||e.m>=N)continue;
  int t=view_delta(s.view,plan.p[j].view),id=parentId[j][rot[t][e.w]];
  if(id&&records[id].b==rot[t][e.m])match[i]=8*id+t;
 }
 done(f);memset(prior,NONE,sizeof prior);
 f=openfile(V73PATH "_e1_e2.tree.rejected","rb");
 CHECK(readhead(f,hd,5)&&hd[0]==0x7301&&hd[2]==1691708);
 for(int i=0;i<hd[2];i++){
  Step73 e;CHECK(fread(&e,sizeof e,1,f)&&e.parent>=0&&e.parent<315774);
  int b=match[e.parent];if(!b||e.m>=N)continue;
  prior[b/8][rot[b%8][e.w]]=rot[b%8][e.m];
 }
 done(f);free(match);free(by);
 char line[512];int count[2][4]={{0}},rows=0;
 const char *kind[]={"V73","RAW","CHOICES","FIRST_FREE"};
 f=openfile("map/h8_v82_origins.csv","r");CHECK(fgets(line,sizeof line,f));
 FILE *out=openfile("map/h8_v82_fallback.csv","wb");
 fputs("v75_id,visible_v81,source,selected,default_black\n",out);
 while(fgets(line,sizeof line,f)){
  int id,parent,base,visible;
  CHECK(sscanf(line,"%d,%d,%d,",&id,&parent,&base)==3&&id>=25697&&id<206785);
  char *p=strstr(line,",NONE,");CHECK(p&&sscanf(p+6,"%d",&visible)==1&&(visible==0||visible==1));
  Record75 r=records[id];CHECK(r.parent==parent&&parent>=2747&&parent<25697&&r.status==99&&!r.proof&&r.w<N);
  Record75 a=records[parent];CHECK(a.parent==base&&base>=0&&base<2747);
  Board z=orig[base].b;put(&z,1,a.w);put(&z,0,a.b);put(&z,1,r.w);
  int m=prior[parent][r.w],k=0;
  if(m>=N){m=rawhint(z);k=1;}
  if(m>=N){
   Option opts[N];int nc=choices(&z,opts,a.pass?7:5);k=2;
   for(int j=0;j<nc;j++)if(opts[j].m!=a.def){m=opts[j].m;break;}
  }
  if(m>=N){k=3;for(int j=0;j<N;j++)if(free_at(&z,j)){m=j;break;}}
  CHECK(m==r.b&&m<N);count[visible][k]++;rows++;
  fprintf(out,"%d,%d,%s,%s,%s\n",id,visible,kind[k],coord[m],xy(a.def));
 }
 done(f);done(out);CHECK(rows==285);
 for(int i=0;i<4;i++)printf("%s all=%d v81=%d\n",kind[i],count[0][i]+count[1][i],count[1][i]);
 return 0;
}
