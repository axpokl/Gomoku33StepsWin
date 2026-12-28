#define AUDIT_LIBRARY
#include "../v92/audit.c"
#define DIR "map/v96/"
#define BASE "map/v90/variant/"
#define DEL "map/v95/"
#define G 1050000
#define R (390000)
#define S (710000)
typedef struct {Board b;int cost,inc;U ply,mx,active,delta;U m[N],d[N],kind[N];int *to;} Vertex;
static Vertex *g;static int blank96[N];
static int ix(int a,int id){return (a==4?S:a==3?R:a*130000)+id;}
static int layer96(int i){return i>=S?4:i>=R?3:i/130000;}
static int sub(int i){return i-ix(layer96(i),0);}
static void board96(FILE *f,Board b){for(int c=0;c<2;c++){for(int m=0;m<N;m++)if(has(&b,c,m))fputs(coord[m],f);if(!c)fputc(',',f);}}
static Board after(int i,int w,int m){Board b=g[i].b;put(&b,1,w);put(&b,0,m);return b;}
static void fill96(int l,int id,int w,int m,int d){
 Vertex *p=g+ix(l,id);CHECK(!p->d[w]&&w!=m&&free_at(&p->b,w)&&free_at(&p->b,m));p->m[w]=m;p->d[w]=d;p->kind[w]=5;
}
static void base96(void){
 char buf[1024],*r[24];FILE *f0=openfile(BASE "positions.csv","r");CHECK(fgets(buf,sizeof buf,f0));
 while(fgets(buf,sizeof buf,f0)){CHECK(fields76(buf,r)==8);int a=atoi(r[0]),i=atoi(r[1]);Vertex *p=g+ix(a,i);p->active=parents[a][i].valid=1;p->b=parse_board(r+5);p->ply=atoi(r[2]);p->mx=atoi(r[4]);}done(f0);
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
     if(parents[layer][id].valid)fill96(layer,id,w,m,d);
    }
   }
  }done(f);
 }



}
static void read96(int l,int part){
 char file[200],line[65536],*v[24];
 if(part<0)sprintf(file,DEL "wl_v9%d_reselected_wb%d_delta.csv",l-2,l);
 else sprintf(file,l==3?IN "wl_v90_reselected_wb3_%06d.csv":OUT "wl_v91_wb4_%06d.csv",part?20+20000*(part-1):0);
 FILE *f=openfile(file,"rb");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==14);int id=atoi(v[0]);Vertex *p=g+ix(l,id);if(p->delta)continue;
  p->active=1;p->delta=part<0;p->b=parse_board(v+9);p->ply=atoi(v[6]);p->mx=atoi(v[8]);int def=point(v[11]);
  for(int ex=0;ex<2;ex++){
   const char *s=v[12+ex];while(*s&&*s!='\r'&&*s!='\n'){
    int w=token76(&s),m=def,d=0;CHECK(*s++==':');if(ex){m=token76(&s);CHECK(*s++==':');}
    while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
    fill96(l,id,w,m,d);p->kind[w]=k;
   }
  }
 }done(f);
}
static void links96(int a){
 FILE *f=openfile(a?IN "third_links.csv":BASE "links.csv","r");char line[1024],*v[24];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==(a?7:8));int i=ix(atoi(v[0]),atoi(v[1])),w=point(v[2]),m=point(v[3]),j=ix(a?3:atoi(v[4]),atoi(v[a?4:5]));
  if(!g[j].active){CHECK(a);continue;}
  CHECK(g[i].active&&!g[i].to[w]&&g[i].m[w]==m);Board b=after(i,w,m);b=turn(&b,atoi(v[a?5:6]));CHECK(same(&b,&g[j].b));if(g[i].to==blank96)g[i].to=calloc(N,sizeof(int));g[i].to[w]=j;
 }done(f);
}
static int cost96(void){
 int nodes=0;
 for(int d=33;d>0;d-=2)for(int i=0;i<G;i++)if(g[i].active&&g[i].ply==d){
  Vertex *p=g+i;nodes++;p->cost=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   int j=p->to[w];if(j>0){CHECK(g[j].active&&g[j].ply==d+2);g[j].inc++;p->cost+=g[j].cost;}
   else if(j<0)p->cost++;
  }
 }return nodes;
}
static void load96(void){
 setbuf(stdout,NULL);init();init_lines();g=calloc(G,sizeof(Vertex));CHECK(g);for(int i=0;i<G;i++)g[i].to=blank96;table=calloc(4194304,sizeof(Cell));CHECK(table);
 base96();printf("base loaded\n");
 char line[1024],*v[24];FILE *f=openfile(DEL "replace.csv","r");CHECK(fgets(line,sizeof line,f));while(fgets(line,sizeof line,f))g[S+atoi(line)].delta=1;done(f);
 for(int l=3;l<=4;l++){for(int a=-1;a<14+l;a++)read96(l,a);printf("read %d\n",l);}
 links96(0);links96(1);
 f=openfile(DEL "pending_unique.csv","r");CHECK(fgets(line,sizeof line,f));int n=0;
 while(fgets(line,sizeof line,f)){line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3);Cell *z=audit_lookup(parse_board(v+1),1);z->listed=-(++n);z->rap=atoi(v[0]);}done(f);
 for(int i=S;i<G;i++)if(g[i].active){Cell *p=audit_lookup(g[i].b,1);CHECK(p->local==99);p->local=i;}
 int linked=0,missing=0,refs=0;
 for(int i=R;i<G;i++)if(g[i].active){
  Vertex *p=g+i;int cnt=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   cnt++;if(p->kind[w]!=4)continue;if(p->to==blank96)p->to=calloc(N,sizeof(int));
   Board b=after(i,w,p->m[w]),key;canonical84(b,&key);Cell *z=audit_lookup(key,0);
   if(z&&z->local>=S&&i<S){p->to[w]=z->local;linked++;}
   else if(z&&z->listed<0){p->to[w]=z->listed;refs++;}
   else missing++;
  }CHECK(cnt==N-p->ply);
 }
 int nodes=cost96(),lost=0;for(int i=1;i<G;i++)if(g[i].active&&!g[i].inc)lost++;
 printf("nodes %d lost %d linked %d pendingrefs %d other %d root %d\n",nodes,lost,linked,refs,missing,g[0].cost);
 free(table);table=NULL;
}

int main(void){
 load96();FILE *f=openfile(DIR "ranking.csv","wb");
 fputs("layer,id,ply,refs,cost,black,white\n",f);
 for(int i=0;i<G;i++)if(g[i].active&&g[i].cost&&i<S){
  fprintf(f,"%d,%d,%d,%d,%d,",layer96(i),sub(i),g[i].ply,g[i].inc,g[i].cost);board96(f,g[i].b);fputc(10,f);
 }done(f);return 0;}

