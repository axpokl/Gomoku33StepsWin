#define V7 "map/v106/optimized/"
typedef struct{int i,w,j,m;Board b;} Source6;
static Source6 tasks6[16000];
static int head6[1<<20],*list6,refs6[LIM4];
static unsigned bucket6(Board b){Q h=0;for(int x=0;x<4;x++)h=h*73+b.a[0][x];return (h*11400714819323198485ull)>>44;}
static void add6(int i){
 for(int t=0;t<8;t++){Board b=turn(&g[i].b,t);int h=bucket6(b),k=8*i+t;list6[k]=head6[h];head6[h]=k;}
}
static int conflict6(Board b,int src,int skip,Vertex *p){
 for(int k=head6[bucket6(b)];k;k=list6[k]){
  int i=k/8,t=k%8;if(i>=LIM4)i-=LIM4;if(p&&i==skip)continue;Board z=turn(&g[i].b,t);
  if(memcmp(z.a[0],b.a[0],32))continue;
  int x=-1,y=-1,dx=0,dy=0;
  for(int r=0;r<4;r++){
   Q a=b.a[1][r]&~z.a[1][r],u=z.a[1][r]&~b.a[1][r];
   if(a){x=64*r+__builtin_ctzll(a);dx+=__builtin_popcountll(a);}
   if(u){y=64*r+__builtin_ctzll(u);dy+=__builtin_popcountll(u);}
  }
  if(!p){
   if(dx==1&&!dy&&(src!=i||rot[inv[t]][x]!=skip))return 1;
  }else{
   if(!dx&&!dy)return 1;
   if(dx==1&&dy==1&&p->m[y]!=rot[t][g[i].m[rot[inv[t]][x]]])return 1;
  }
 }return 0;
}
static void reduce6(void){
 char line[4096],*v[24];list6=calloc(LIM4*16,4);CHECK(list6);
 for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==11){
  add6(i);for(int w=0;w<N;w++)if(g[i].to[w])refs6[g[i].to[w]]++;
 }
 FILE *f=openfile(V6 "tasks.csv","rb");int n=0;CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==8&&n<16000);Source6 *a=tasks6+n++;
  a->i=atoi(v[5]);a->w=point(v[6]);a->j=atoi(v[7]);a->m=point(v[2]);a->b=parse_board(v+3);
  Vertex *q=g+a->i;Board z=q->b;put(&z,1,a->w);CHECK(same(&a->b,&z)&&q->m[a->w]==a->m&&q->to[a->w]==a->j&&fresh6[a->j]);
  if(refs6[a->j]!=1||conflict6(a->b,a->i,a->w,NULL))a->m=NONE;
 }done(f);
 memset(head6,0,sizeof head6);
 for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==13)add6(i);
 FILE *out=openfile(V7 "changes.csv","wb");fputs("task,parent,white,old,reply,slot,old_limit,new_limit,part,start,end,default,normal,exceptions\n",out);
 Trace tr={0};tr.active=1;int kept=0,all=0,high=0,oldai=0,covered=0;
 for(int h=0;h<20;h++){
  char fn[128];sprintf(fn,V6 "plans0_%02d.csv",h);f=openfile(fn,"rb");sprintf(fn,V6 "cert0_%02d.proof",h);FILE *pf=openfile(fn,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==5);int id=atoi(v[0]),m=atoi(v[1]);long start=atol(v[3]),end=atol(v[4]);CHECK(id>=0&&id<n&&start==ftell(pf));Source6 a=tasks6[id];
   Vertex p={0};p.b=a.b;CHECK(m<N&&free_at(&p.b,m));put(&p.b,0,m);CHECK(!five(&p.b,0,m));p.ply=13;p.active=1;
   int freq[N]={0},dm=0;
   for(int h0=0;h0<212;h0++){
    int w=get83(pf),x=get83(pf),k=get83(pf),d=get83(pf),us,tree;
    CHECK(fread(&us,4,1,pf)==1&&fread(&tree,4,1,pf)==1&&w<N&&free_at(&p.b,w)&&!p.d[w]);
    Board b=p.b;put(&b,1,w);CHECK(!five(&b,1,w)&&x<N&&free_at(&b,x));replay4(pf,&tr,id,w,b,15,x,d,k,us,tree);
    p.m[w]=x;p.d[w]=d;p.kind[w]=k;if(d>p.mx)p.mx=d;if(++freq[x]>freq[dm])dm=x;
   }
   CHECK(ftell(pf)==end);all++;
   if(a.m==NONE||conflict6(p.b,-1,a.j,&p))continue;
   Vertex *q=g+a.i,*r=g+a.j;int prev=r->mx;
   int nested=0;for(int w=0;w<N;w++)nested+=!!r->to[w];if(nested)continue;
   for(int t=0;t<8;t++){Board b=turn(&p.b,t);int hh=bucket6(b),kk=8*(a.j+LIM4)+t;list6[kk]=head6[hh];head6[hh]=kk;}
   if(p.mx>prev)high++;for(int w=0;w<N;w++)if(r->kind[w]==4&&!r->to[w])oldai++;
   p.to=r->to;memset(p.to,0,4*N);*r=p;q->m[a.w]=m;q->d[a.w]=p.mx;kept++;covered+=freq[dm];
   fprintf(out,"%d,%d,%s,%s,%s,%d,%d,%d,%d,%ld,%ld,%s",id,a.i,coord[a.w],coord[a.m],coord[m],a.j,prev,p.mx,h,start,end,coord[dm]);
   for(int e=0;e<2;e++){fputc(',',out);int c=0;for(int w=0;w<N;w++)if(p.d[w]&&((p.m[w]!=dm)==e)){
    if(c++)fputc(' ',out);fprintf(out,"%s:",coord[w]);if(e)fprintf(out,"%s:",coord[p.m[w]]);fprintf(out,"%d:%d",p.d[w],p.kind[w]);}}
   fputc(10,out);
  }done(f);done(pf);
 }
 done(out);free(tr.v);free(list6);
 U *live=calloc(LIM4,1);CHECK(live);live[0]=1;white6=leaf6=ai6=0;
 for(int d=1;d<=31;d+=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d&&live[i]){
  Vertex *p=g+i;for(int w=0;w<N;w++){
   CHECK(!!p->d[w]==free_at(&p->b,w));if(!p->d[w])continue;int m=p->m[w],j=p->to[w];white6++;
   if(j){CHECK(reach4[j]&&g[j].ply==d+2);live[j]=1;
    if(d==11){Board b=after(i,w,m),x,y;canonical84(b,&x);canonical84(g[j].b,&y);CHECK(same(&x,&y));}
   }else{leaf6++;ai6+=p->kind[w]==4;}
  }
 }
 int dropped=0;for(int i=0;i<LIM4;i++)if(reach4[i]&&!live[i]){reach4[i]=0;dropped++;}
 free(live);
 f=openfile(V7 "bounds.csv","wb");fputs("parent,white,child,before,after\n",f);
 for(int d=31;d>=1;d-=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d){
  Vertex *p=g+i;int mx=0;for(int w=0;w<N;w++)if(p->d[w]){
   int j=p->to[w];if(j&&p->d[w]!=g[j].mx){fprintf(f,"%d,%s,%d,%d,%d\n",i,coord[w],j,p->d[w],g[j].mx);p->d[w]=g[j].mx;}
   if(mx<p->d[w])mx=p->d[w];
  }CHECK(mx>d&&mx<=33);p->mx=mx;
 }done(f);
 printf("trials=%d accepted=%d raised=%d defaults=%d eliminated=%d dropped=%d remaining=%lld H8=%d\n",all,kept,high,covered,oldai,dropped,ai6,g[0].mx);
}
