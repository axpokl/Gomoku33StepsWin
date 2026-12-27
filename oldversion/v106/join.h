#define V6 "map/v106/"
#define SIZE6 14178
#define ROW6 (SIZE6*N)
static int ix6[SIZE6],hash6[262144],next6[SIZE6],fresh6[LIM4];
static long long white6,leaf6,ai6;
static int find6(Board key){
 for(int k=hash6[hash84(key)&262143];k;k=next6[k-1])if(same(&key,&g[ix6[k-1]].b))return ix6[k-1];
 return 0;
}
static void attach6(void){
 char line[16384],*v[24];int n=0,slot=LIM4,links=0;
 FILE *f=openfile(V5 "pending_unique.csv","rb");CHECK(fgets(line,sizeof line,f));
 int *to=calloc(ROW6,4);CHECK(to);
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3&&n<SIZE6);
  do{--slot;}while(slot>0&&reach4[slot]);CHECK(slot>0);
  Vertex *p=g+slot;*p=(Vertex){0};p->to=to+n*N;p->b=parse_board(v+1);p->mx=atoi(v[0]);p->ply=stones(p->b);p->active=1;fresh6[slot]=n+1;
  int h=hash84(p->b)&262143;CHECK(!find6(p->b));ix6[n]=slot;next6[n]=hash6[h];hash6[h]=++n;
 }done(f);CHECK(n==SIZE6);
 Route *rt=calloc(ROW6,sizeof(Route));Hit *hh=calloc(ROW6,sizeof(Hit));CHECK(rt&&hh);
 f=openfile(V6 "scratch_index.bin","rb");CHECK(fread(rt,sizeof(Route),ROW6,f)==ROW6);done(f);
 f=openfile(V6 "scratch_mode.bin","rb");CHECK(fread(hh,sizeof(Hit),ROW6,f)==ROW6);done(f);
 int defuses=0,rows=0,d13=0,r13=0,prior=0;
 FILE *out=openfile(V6 "round6.csv","wb");fputs("id,slot,ply,limit,black,white,default,normal,exceptions\n",out);
 for(int id=0;id<SIZE6;id++){
  Vertex *p=g+ix6[id];int freq[N]={0},dm=0;
  for(int w=0;w<N;w++)if(free_at(&p->b,w)){
   int j=id*N+w;Route z=rt[j];CHECK(z.rep>=0&&z.rep<ROW6);Hit a=hh[z.rep];
   int m=rot[inv[z.frame]][rot[rt[z.rep].frame][a.m]];
   CHECK(a.d&&a.id==z.rep&&a.d<=p->mx&&a.k>=1&&a.k<=4&&m<N&&m!=w&&free_at(&p->b,m));
   if(rt[z.rep].old<N){CHECK(a.m==rt[z.rep].old);prior++;}
   p->m[w]=m;p->kind[w]=a.k;p->d[w]=a.d;rows++;freq[m]++;if(freq[m]>freq[dm])dm=m;
  }
  defuses+=freq[dm];if(p->ply==13){d13+=freq[dm];r13+=N-13;}
  fprintf(out,"%d,%d,%d,%d,",id,ix6[id],p->ply,p->mx);board96(out,p->b);fprintf(out,",%s",coord[dm]);
  for(int e=0;e<2;e++){fputc(',',out);int num=0;
   for(int w=0;w<N;w++)if(p->d[w]&&((p->m[w]!=dm)==e)){
    if(num++)fputc(' ',out);fprintf(out,"%s:",coord[w]);if(e)fprintf(out,"%s:",coord[p->m[w]]);
    fprintf(out,"%d:%d",p->d[w],p->kind[w]);
   }
  }fputc(10,out);
 }done(out);free(rt);free(hh);
 f=openfile(V6 "round6.csv","rb");CHECK(fgets(line,sizeof line,f));
 for(int id=0;id<SIZE6;id++){
  CHECK(fgets(line,sizeof line,f));line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==9&&atoi(v[0])==id&&atoi(v[1])==ix6[id]);
  Vertex *p=g+ix6[id];Board b=parse_board(v+4);CHECK(same(&p->b,&b)&&p->ply==atoi(v[2])&&p->mx==atoi(v[3]));
  int dm=point(v[6]);U seen[N]={0};int cnt=0;
  for(int e=0;e<2;e++){const char *s=v[7+e];while(*s){
   int w=token76(&s);CHECK(w<N&&!seen[w]++&&*s++==':');int m=dm;
   if(e){m=token76(&s);CHECK(m!=dm&&*s++==':');}
   int d=0;while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s)CHECK(*s++==' ');
   CHECK(p->d[w]==d&&p->kind[w]==k&&p->m[w]==m);cnt++;
  }}CHECK(cnt==N-p->ply);
 }CHECK(fgetc(f)==EOF);done(f);
 printf("rows=%d default=%d exceptions=%d at13=%d default13=%d overlap=%d\n",rows,defuses,rows-defuses,r13,d13,prior);
 f=openfile(V6 "links.csv","wb");fputs("source,white,reply,child,transform,before\n",f);
 for(int i=0;i<LIM4;i++)if(reach4[i]||fresh6[i]){
  Vertex *p=g+i;
  for(int w=0;w<N;w++)if(p->d[w]&&!p->to[w]&&p->kind[w]==4){
   Board b=after(i,w,p->m[w]),key;int t=canonical84(b,&key),j=find6(key);
   if(!fresh6[i])CHECK(j&&g[j].mx<=p->d[w]);
   if(j&&g[j].mx<=p->d[w]){CHECK(g[j].ply==p->ply+2);p->to[w]=j;links++;fprintf(f,"%d,%s,%s,%d,%d,%d\n",i,coord[w],coord[p->m[w]],j,t,p->d[w]);}
  }
 }done(f);
 for(int id=0;id<SIZE6;id++)reach4[ix6[id]]=1;
 f=openfile(V6 "bounds.csv","wb");fputs("parent,white,child,before,after\n",f);
 int shorter=0;U *live=calloc(LIM4,1);CHECK(live);live[0]=1;
 for(int d=1;d<=31;d+=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d){
  CHECK(live[i]);Vertex *p=g+i;
  for(int w=0;w<N;w++){CHECK(!!p->d[w]==free_at(&p->b,w));if(!p->d[w])continue;
   int m=p->m[w],j=p->to[w];CHECK(m<N&&m!=w&&free_at(&p->b,m)&&p->d[w]<=p->mx&&p->mx<=33&&p->d[w]>=d+2);
   Board b=after(i,w,m);CHECK(!five(&b,1,w)&&!!five(&b,0,m)==(p->d[w]==d+2));white6++;
   if(j){CHECK(j>0&&reach4[j]&&g[j].ply==d+2);live[j]=1;}
   else{leaf6++;ai6+=p->kind[w]==4;}
  }
 }
 free(live);
 for(int d=31;d>=1;d-=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d){
  Vertex *p=g+i;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   int j=p->to[w];if(j){CHECK(g[j].mx<=p->d[w]);if(g[j].mx<p->d[w])fprintf(f,"%d,%s,%d,%d,%d\n",i,coord[w],j,p->d[w],g[j].mx);p->d[w]=g[j].mx;}
   if(mx<p->d[w])mx=p->d[w];
  }
  CHECK(mx<=p->mx&&mx>d);shorter+=mx<p->mx;p->mx=mx;
 }done(f);printf("links=%d tightened=%d H8=%d checked6=1\n",links,shorter,g[0].mx);
}
