#define CHECK95
#include "end.c"
typedef struct {int m,d,k,us,tree,tid,alt,pre,post,block,hit;Board after;} Victory;
static Victory wins[SIZE95];
typedef struct {int layer,id,w,m,d,n;} Entrance;
static Entrance from[COUNT];
static int oldmax[3][130000],nowmax[3][130000];
static unsigned __stdcall verify(void *arg){
 int t=(int)(intptr_t)arg;
 Trace tr={0};tr.active=1;
 for(int alt=0;alt<2;alt++){
  char path[160],line[512],*v[24];sprintf(path,FOLDER "%s_%02d.csv",alt?"end":"leaf",t);
  FILE *f=openfile(path,"r");sprintf(path,FOLDER "%s_%02d.proof",alt?"end":"leaf",t);FILE *pf=openfile(path,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==(alt?10:6));int i=atoi(v[0]);CHECK(i>=0&&i<SIZE95&&!wins[i].k);Edge95 *j=edge+i;
   int c=alt?6:2;Victory p={alt?point(v[4]):j->m,atoi(v[c]),atoi(v[c+1]),atoi(v[c+2]),atoi(v[c+3]),t,alt};
   Board b=boards[i];if(alt){
    CHECK(j->refs==1&&j->parent==atoi(v[1])&&point(v[2])==j->w&&point(v[3])==j->m&&atoi(v[5])==j->d);
    b=j->before;CHECK(free_at(&b,p.m));put(&b,0,p.m);
   }else CHECK(atoi(v[1])==caps[i]);
   CHECK(p.us>=0&&p.us<=100000&&p.d>=plys[i]&&p.d<=33&&p.d%2);
   canonical84(b,&p.after);
   if(p.k==1)CHECK(alt&&five(&b,0,p.m)&&p.d==plys[i]);
   else{
    int id,d=p.d-plys[i];CHECK((p.k==2||p.k==3)&&fread(&id,4,1,pf)==1&&id==i&&get83(pf)==(alt?j->w:NONE)&&get83(pf)==p.k&&get83(pf)==p.d);
    tr.n=0;tr.last=decode83(pf,&tr,d,1);CHECK(1+tree_size(&tr,tr.last)==p.tree&&replay_win(&tr,&b,1,p.k-2,d));
   }
   wins[i]=p;
  }
  CHECK(fgetc(pf)==EOF);done(f);done(pf);
 }free(tr.v);return 0;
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

 if(side==2){if(c->local<0)wins[-c->local-1].block=1;return;}
 if(side&&c->rap<0){
  Entrance *e=from+(-c->rap-1);*e=(Entrance){layer,id,w,m,d,e->n+1};
 }
 if(!c->listed)return;
 int i=c->listed-1;Victory *p=wins+i;Edge95 *j=edge+i;
 if(!side){p->pre++;if(layer==4&&id==j->parent&&w==j->w){
  CHECK(m==j->m&&d==j->d&&same(&b,&j->before));p->hit++;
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
   match93(b,2,ver-88,id,0,0,0);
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
 setbuf(stdout,NULL);init();init_lines();load_targets();start_cpu();read95();inputs();
 HANDLE th[20];CHECK(cpuN>=20);
 for(int i=0;i<20;i++){
  th[i]=(HANDLE)_beginthreadex(NULL,0,verify,(void*)(intptr_t)i,CREATE_SUSPENDED,NULL);CHECK(th[i]&&SetThreadAffinityMask(th[i],masks[i]));ResumeThread(th[i]);
 }
 CHECK(WaitForMultipleObjects(20,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 printf("all proof streams verified\n");table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int i=0;i<SIZE95;i++)if(wins[i].k&&edge[i].refs==1){
  Edge95 *j=edge+i;Board a;canonical84(j->before,&a);Board b=targets[j->parent].board,z=wins[i].after;
  Cell *nw=audit_lookup(z,1);if(nw->local<0)wins[i].block=wins[-nw->local-1].block=1;nw->local=-1-i;
  audit_lookup(a,1)->listed=audit_lookup(boards[i],1)->listed=i+1;
  audit_lookup(b,1)->rap=-1-j->parent;
  watch(a);watch(b);watch(boards[i]);watch(z);
 }
 scan90();scan34();
 FILE *f=openfile(FOLDER "fourth.csv","wb");
 fputs("leaf,v92_parent,white,old_black,new_black,old_total,new_total,kind,us,tree,proof_file,v91_parent,v91_white,v91_black,v91_total\n",f);
 int sameN=0,altN=0;
 for(int i=0;i<SIZE95;i++)if(wins[i].k&&edge[i].refs==1){
  Edge95 *j=edge+i;Victory *p=wins+i;Entrance *e=from+j->parent;
  if(p->pre!=1||p->post!=1||p->hit!=1||p->block||e->n!=1||e->layer!=3)continue;
  CHECK(!stop95[j->parent]&&e->d==targets[j->parent].cap);
  fprintf(f,"%d,%d,%s,%s,%s,%d,%d,%d,%d,%d,%s_%02d.proof,%d,%s,%s,%d\n",i,j->parent,coord[j->w],coord[j->m],coord[p->m],j->d,p->d,p->k,p->us,p->tree,p->alt?"end":"leaf",p->tid,e->id,coord[e->w],coord[e->m],e->d);
  if(p->alt)altN++;else sameN++;
 }
 done(f);printf("accepted fixed=%d reselected=%d\n",sameN,altN);return 0;
}
