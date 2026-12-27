#define ALL5
#include "../v103/finish.c"
#define D4 "map/v104/"
#define LIM4 (NG+30000)
#define JOB4 400000
static U height4[LIM4];
static int nums4;
typedef struct {Board b;int i,w,j,old,ply,weight,depth,refs;} Trial;
static Trial *jobs4;
static void input4(void){
 setbuf(stdout,NULL);init();init_lines();g=calloc(LIM4,sizeof(Vertex));dest5=calloc(692669*N,4);CHECK(g&&dest5);
 FILE *f=openfile(D4 "scratch_graph.bin","rb");int i,n=0;
 while(fread(&i,4,1,f)==1){
  CHECK(i>=0&&i<NG&&!g[i].active&&n<692669);Vertex *p=g+i;CHECK(fread(p,sizeof *p,1,f)==1&&p->active);
  p->to=dest5+n++*N;CHECK(fread(p->to,4,N,f)==N);oldmx[i]=p->mx;
 }
 CHECK(n==692669&&feof(f));done(f);
 table=calloc(4194304,sizeof(Cell));CHECK(table);char line[512],*r[24];int n0=0;
 f=openfile(F5 "pending_unique.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,r)==3);Cell *z=audit_lookup(parse_board(r+1),1);z->listed=++n0;z->rap=atoi(r[0]);}done(f);CHECK(n0==149522);
 int seen=0;
 for(int d=33;d>0;d-=2)for(int i=0;i<NG;i++)if(g[i].active&&g[i].ply==d){
  Vertex *p=g+i;p->cost=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   int j=p->to[w];if(j){CHECK(j>0&&g[j].active);p->cost+=g[j].cost;if(g[j].cost&&height4[i]<height4[j]+1)height4[i]=height4[j]+1;}
   else if(p->kind[w]==4){
    Board b=after(i,w,p->m[w]),key;canonical84(b,&key);Cell *z=audit_lookup(key,0);
    if(z){if(z->local==99)seen++;z->local=1;CHECK(z->rap<=p->d[w]);p->cost++;p->to[w]=-z->listed;if(!height4[i])height4[i]=1;}
    else CHECK(i==681194&&w==185);
   }
  }
 }
 CHECK(seen==149522&&g[0].mx==33);free(table);table=NULL;printf("baseline parent=%d pending=%d\n",n,seen);
}
static void loadjobs4(void){
 FILE *f=openfile(D4 "scratch_work.bin","rb");CHECK(fread(&nums4,4,1,f)==1&&nums4>0&&nums4<JOB4);
 jobs4=malloc(nums4*sizeof(Trial));CHECK(jobs4&&fread(jobs4,sizeof(Trial),nums4,f)==nums4&&fgetc(f)==EOF);done(f);
}
static int cmp4(const void *a,const void *b){
 const Trial *x=a,*y=b;
 if(x->weight!=y->weight)return y->weight-x->weight;
 return x->i!=y->i?x->i-y->i:x->w-y->w;
}
static int try4(Search *q,Board b,int ply,int m,int frame,int cap,Answer *a){
 if(m>=N||!free_at(&b,m))return 0;
 put(&b,0,m);Board y=frame?turn(&b,frame):b;*a=solve91(q,y,ply,cap,1);a->move=m;
 if(!a->total)return 0;
 if(frame&&a->kind>1)for(int i=1;i<=q->tr.n;i++){U *x=&q->tr.v[i].move;if(*x<N)*x=rot[inv[frame]][*x];}
 return 1;
}
static void prime4(void){setbuf(stdout,NULL);timeBeginPeriod(1);init();init_lines();loadjobs4();}

