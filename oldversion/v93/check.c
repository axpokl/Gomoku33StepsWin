#define AUDIT_LIBRARY
#include "../v92/audit.c"
#define PATH "map/v93/"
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

typedef struct {int m,d,k,us,tree,run,tid,pre,post,blocked,matched;Board after;} Pick;
static Pick selected[COUNT];
static int rising[COUNT],newmax[COUNT],affected[COUNT];
static int oldmax[3][130000],nowmax[3][130000];
static void readproofs(void){
 char file[128],line[1024],*v[24];Trace tr={0};tr.active=1;
 for(int run=0;run<2;run++)for(int t=0;t<20;t++){
  sprintf(file,PATH "%s_%02d.csv",run?"wide":"trial",t);FILE *f=openfile(file,"r");
  sprintf(file,PATH "%s_%02d.proof",run?"wide":"trial",t);FILE *pf=openfile(file,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==13);int i=atoi(v[0]);CHECK(i>=0&&i<COUNT);
   Job93 *j=jobs+i;int cap=run?limit93[j->parent]:j->cap;
   CHECK(j->refs==1&&j->parent==atoi(v[1])&&point(v[2])==j->w&&point(v[3])==j->m&&atoi(v[5])==j->d&&cap==atoi(v[6]));
   Pick p={point(v[4]),atoi(v[7]),atoi(v[8]),atoi(v[9]),atoi(v[10]),run,t};
   Board b=j->before;CHECK(free_at(&b,p.m)&&p.us>=0&&p.us<=100000);put(&b,0,p.m);canonical84(b,&p.after);
   CHECK(p.d<=cap&&p.d>=targets[i].ply&&p.d%2&&cap<=33);
   if(p.k==1)CHECK(p.d==targets[i].ply&&five(&b,0,p.m));
   else{
    int id;CHECK((p.k==2||p.k==3)&&fread(&id,4,1,pf)==1&&id==i&&get83(pf)==j->w&&get83(pf)==p.k&&get83(pf)==p.d);
    tr.n=0;int d=p.d-targets[i].ply;tr.last=decode83(pf,&tr,d,1);
    CHECK(1+tree_size(&tr,tr.last)==p.tree&&replay_win(&tr,&b,1,p.k-2,d));
   }
   if(!selected[i].k||p.d<selected[i].d)selected[i]=p;
  }CHECK(fgetc(pf)==EOF);done(pf);done(f);
 }
 free(tr.v);
}
/* Compare both colours, across all eight orientations. No hash-only decisions. */
static int prehits[4194304];
static unsigned fingerprint(Board *b){
 Q h=12345;for(int c=0;c<2;c++)for(int j=0;j<4;j++)h=(h^b->a[c][j])*1099511628211ULL;
 return (h^(h>>32))&4194303;
}
static void watch(Board b){for(int r=0;r<8;r++){Board z=turn(&b,r);prehits[fingerprint(&z)]=1;}}
static void match93(Board b,int side,int layer,int id,int w,int m,int d){
 if(!prehits[fingerprint(&b)])return;
 Board key;canonical84(b,&key);Cell *c=audit_lookup(key,0);if(!c)return;
 if(side==2){if(c->local>0)selected[c->local-1].blocked=1;return;}
 if(!c->listed)return;
 int i=c->listed-1;Pick *p=selected+i;Job93 *j=jobs+i;
 if(!side){p->pre++;if(layer==3&&id==j->parent&&w==j->w){
  CHECK(m==j->m&&d==j->d&&same(&b,&j->before));p->matched++;
 }}else p->post++;
}
static void inspect(Board b,int layer,int id,int w,int m,int d){
 put(&b,1,w);match93(b,0,layer,id,w,m,d);put(&b,0,m);match93(b,1,layer,id,w,m,d);
}
static void scan90(void){
 char buf[1024],*r[24];FILE *f0=openfile("map/v90/variant/positions.csv","r");CHECK(fgets(buf,sizeof buf,f0));
 while(fgets(buf,sizeof buf,f0)){CHECK(fields76(buf,r)==8);int a=atoi(r[0]),i=atoi(r[1]);Parent *p=&parents[a][i];p->valid=1;p->board=parse_board(r+5);
  oldmax[a][i]=nowmax[a][i]=atoi(r[4]);match93(p->board,2,0,0,0,0,0);
 }done(f0);



 for(int part=0;part<=13;part++){
  char name[180],line[65536],*v[24];
  int layer=part>1?2:part;
  if(part<2)sprintf(name,"map/v90/variant/" "wl_v88_reselected_v90_%s.csv",part?"first":"base");
  else sprintf(name,"map/v90/variant/" "wl_v88_reselected_v90_second_%02d.csv",part-1);
  FILE *f=openfile(name,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==(layer==0?13:layer==1?8:9));
   int id=atoi(v[0]),col=layer==0?9:layer==1?5:6,def=point(v[col]);CHECK(def<N);
   for(int ex=0;ex<2;ex++){
    const char *s=v[col+1+ex];int d=0;
    while(*s&&*s!='\r'&&*s!='\n'){
     if(*s==' '||*s=='|'){s++;continue;}
     if(!layer&&!ex&&isdigit(*s)){d=atoi(s);s=strchr(s,'=')+1;}
     int w=token76(&s),m=def;
     if(ex){CHECK(*s++==':');m=token76(&s);}
     if(layer||ex){CHECK(*s++==':');d=atoi(s);while(isdigit(*s))s++;}
     if(layer==2){CHECK(*s++==':');while(isdigit(*s))s++;}
     if(parents[layer][id].valid)inspect(parents[layer][id].board,layer,id,w,m,d);
    }
   }
  }done(f);
 }


}
static void scan34(void){
 char file[256],line[65536],*v[24];
 for(int ver=91;ver<=92;ver++)for(int part=0;part<(ver==92?18:17);part++){
  sprintf(file,ver==92?OUT "wl_v91_wb4_%06d.csv":IN "wl_v90_reselected_wb3_%06d.csv",part?20+20000*(part-1):0);
  FILE *f=openfile(file,"rb");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==14);int id=atoi(v[0]),def=point(v[11]);Board b=parse_board(v+9);
   match93(b,2,0,0,0,0,0);
   for(int ex=0;ex<2;ex++){
    const char *s=v[12+ex];
    while(*s&&*s!='\r'&&*s!='\n'){
     int w=token76(&s),m=def,d=0;CHECK(*s++==':');
     if(ex){m=token76(&s);CHECK(*s++==':');}
     while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
     inspect(b,ver-88,id,w,m,d);
    }
   }
  }CHECK(!ferror(f));done(f);
 }
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();load_targets();limits();
 FILE *f=openfile(PATH "tasks.bin","rb");CHECK(fread(jobs,sizeof(Job93),COUNT,f)==COUNT);done(f);
 readproofs();table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int i=0;i<COUNT;i++)if(selected[i].k){
  Board a;canonical84(jobs[i].before,&a);Board b=targets[i].board;
  Cell *pre=audit_lookup(a,1),*post=audit_lookup(b,1),*newb=audit_lookup(selected[i].after,1);
  pre->listed=post->listed=i+1;newb->rap=i+1;watch(a);watch(b);watch(selected[i].after);
 }
 for(int i=0;i<4194304;i++)if(table[i].rap)table[i].local=0;
 for(int i=0;i<COUNT;i++)if(selected[i].k){
  Cell *c=audit_lookup(selected[i].after,0);if(c->local){selected[i].blocked=selected[c->local-1].blocked=1;}c->local=i+1;
 }
 printf("certificates replayed\n");scan90();scan34();
 int all=0,n=0,changed=0,longer=0,parentsN=0,rap=0,paths=0;
 f=openfile(PATH "replace.csv","wb");fputs("stop_v92,v91_parent,white,old_black,new_black,old_total,new_total,kind,us,tree,proof_file,old_v91_cap,new_v91_cap,old_rapfi_paths\n",f);
 for(int i=0;i<COUNT;i++)if(selected[i].k){
  all++;Pick *p=selected+i;Job93 *j=jobs+i;int id=j->parent;
  if(p->pre!=1||p->post!=1||p->matched!=1||p->blocked||j->cap>limit93[id])continue;
  n++;changed+=p->m!=j->m;longer+=p->d>j->d;rap+=j->weight;paths+=N-targets[i].ply;
  if(!affected[id]++){parentsN++;rising[id]=j->cap;newmax[id]=j->prev;}
  if(rising[id]<p->d)rising[id]=p->d;if(newmax[id]<p->d)newmax[id]=p->d;
 }
 for(int i=0;i<COUNT;i++)if(selected[i].k){
  Pick *p=selected+i;Job93 *j=jobs+i;int id=j->parent;
  if(p->pre!=1||p->post!=1||p->matched!=1||p->blocked||j->cap>limit93[id])continue;
  fprintf(f,"%d,%d,%s,%s,%s,%d,%d,%d,%d,%d,%s_%02d.proof,%d,%d,%d\n",i,id,coord[j->w],coord[j->m],coord[p->m],j->d,p->d,p->k,p->us,p->tree,p->run?"wide":"trial",p->tid,j->cap,rising[id],j->weight);
 }done(f);
 printf("unique=%d accepted=%d changed=%d longer=%d parents=%d rap=%d paths=%d\n",all,n,changed,longer,parentsN,rap,paths);
 char line[1024],*v[24];f=openfile(IN "third_links.csv","r");CHECK(fgets(line,sizeof line,f));
 FILE *out=openfile(PATH "links.csv","wb");fputs("layer,parent,white,black,target,transform,old_limit,new_limit,v91_upper_bound,v91_max_bound\n",out);
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==7);int a=atoi(v[0]),i=atoi(v[1]),id=atoi(v[4]);if(!affected[id])continue;
  int d=atoi(v[6]),u=d<rising[id]?rising[id]:d;
  CHECK(rising[id]<=bound[a][i]&&newmax[id]<=rising[id]);
  if(u>nowmax[a][i])nowmax[a][i]=u;
  fprintf(out,"%d,%d,%s,%s,%d,%s,%d,%d,%d,%d\n",a,i,v[2],v[3],id,v[5],d,u,rising[id],newmax[id]);
 }done(f);done(out);
 out=openfile(PATH "parents.csv","wb");fputs("layer,parent,old_max,new_max,cap\n",out);
 for(int a=0;a<3;a++)for(int i=0;i<130000;i++)if(nowmax[a][i]>oldmax[a][i]){
  CHECK(nowmax[a][i]<=bound[a][i]);fprintf(out,"%d,%d,%d,%d,%d\n",a,i,oldmax[a][i],nowmax[a][i],bound[a][i]);
 }done(out);return 0;
}
