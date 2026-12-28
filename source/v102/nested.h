
static int substart[600000],nsub[600000];
static void offsets101(void){
 int n=EXTRA+ntask;U found[600000]={0};
 for(int h=0;h<20;h++){
  char path[128],line[512],*v[24];sprintf(path,DIR "deep_%02d.csv",h);FILE *f=openfile(path,"r");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==14&&v[0][0]=='R');int t=atoi(v[1]);CHECK(t>=0&&t<ntask&&!found[t]++);
   nsub[t]=atoi(v[9]);CHECK(nsub[t]>=0&&nsub[t]<=145);
  }done(f);
 }
 for(int t=0;t<ntask;t++){substart[t]=n;n+=nsub[t];}
 printf("nested certificate rows %d\n",n-ntask-EXTRA);CHECK(n<G);
}
static int readtree101(FILE *pf,Trace *tr,int t,int j,Board b,int *used,int depth){
 Vertex *p=g+j;CHECK(!p->active&&depth>0);p->active=1;p->b=b;p->ply=stones(b);chosen[j]=t;
 int mx=0;
 for(int h=0;h<N-p->ply;h++){
  int u=get83(pf),m=get83(pf),k=get83(pf);
  CHECK(u<N&&m<N&&m!=u&&!p->d[u]&&free_at(&b,u)&&free_at(&b,m));
  Board y=after(j,u,m);CHECK(!five(&y,1,u)&&!!five(&y,0,m)==(k==1));
  int d;
  if(k==6){
   CHECK(depth>=2&&*used<nsub[t]);int dst=substart[t]+(*used)++;
   if(p->to==blank96)p->to=calloc(N,sizeof(int));CHECK(p->to);p->to[u]=dst;
   d=readtree101(pf,tr,t,dst,y,used,depth-1);
  }else{
   int us,size;d=get83(pf);CHECK(fread(&us,4,1,pf)==1&&fread(&size,4,1,pf)==1);
   proof96(pf,tr,y,t,u,d,k,us,size);
  }
  p->m[u]=m;p->d[u]=d;p->kind[u]=k;if(d>mx)mx=d;
 }
 p->mx=mx;return mx;
}

