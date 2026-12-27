#define V5 "map/v105/"
static int start5,chosen5;
static void add5(void){
 FILE *f=openfile(V5 "tasks.csv","rb");char line[1024],*v[12];start5=nums4;
 CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==5&&nums4<JOB4);
  Trial *a=jobs4+nums4++;*a=(Trial){0};a->b=parse_board(v+3);a->old=point(v[2]);a->ply=atoi(v[1]);a->weight=atoi(v[0]);
 }
 done(f);Trace tr={0};tr.active=1;
 for(int batch=0;batch<2;batch++)for(int h=0;h<20;h++){
  char fn[128];int off=batch?42:0;
  sprintf(fn,V5 "plans%d_%02d.csv",off,h);f=openfile(fn,"rb");
  sprintf(fn,V5 "cert%d_%02d.proof",off,h);FILE *pf=openfile(fn,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==5);int id=atoi(v[0]),t=id+start5,m=atoi(v[1]);long begin=atol(v[3]),end=atol(v[4]);
   CHECK(id>=0&&t<nums4&&m>=0&&m<N&&begin==ftell(pf));Trial a=jobs4[t];Board b=a.b;
   CHECK(free_at(&b,m)&&m!=a.old);put(&b,0,m);CHECK(!five(&b,0,m));
   int j=++top4;CHECK(j<MAXB4&&NG+j<LIM4);Vertex *p=raw4+j;*p=(Vertex){0};p->to=calloc(N,4);CHECK(p->to);p->active=1;p->b=b;p->ply=a.ply;
   for(int r=0;r<N-a.ply;r++){
    int w=get83(pf),x=get83(pf),kind=get83(pf),d=get83(pf),us,tree;
    CHECK(fread(&us,4,1,pf)==1&&fread(&tree,4,1,pf)==1&&w<N&&free_at(&b,w)&&!p->d[w]);
    Board z=b;put(&z,1,w);CHECK(!five(&z,1,w)&&x<N&&free_at(&z,x));
    replay4(pf,&tr,id,w,z,a.ply+2,x,d,kind,us,tree);
    p->m[w]=x;p->kind[w]=kind;p->d[w]=d;if(p->mx<d)p->mx=d;
   }
   CHECK(ftell(pf)==end);
   src4[j]=(Source4){id,t,4,m,20*batch+h,1,a.weight,begin,end};
   if(!one4[t]||raw4[one4[t]].mx>p->mx)one4[t]=j;
  }
  done(f);done(pf);
 }
 free(tr.v);
 for(int t=start5;t<nums4;t++)if(one4[t]){mark4(one4[t]);chosen5++;}
 printf("unique plans=%d replayed=%ld peak_us=%ld top=%d\n",chosen5,proof4,peak4,top4);
}
