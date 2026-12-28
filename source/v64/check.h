#include <stdarg.h>
static int verifying;
static FILE *report,*errors,*paths,*choices;
static FILE *table(const char *stem,const char *suffix){return file(stem,suffix,verifying?"rb":"wb");}
static void line(FILE *f,const char *fmt,...){
 char wanted[20000],actual[20000];va_list args;va_start(args,fmt);
 int len=vsnprintf(wanted,sizeof wanted,fmt,args);va_end(args);CHECK(len>0&&len<(int)sizeof wanted);
 if(verifying){
  CHECK(fgets(actual,sizeof actual,f));
  if(strcmp(wanted,actual)){fprintf(stderr,"CSV mismatch: %.150s\n",wanted);exit(2);}
 }else CHECK(fwrite(wanted,1,len,f)==(size_t)len);
}
static void close_table(FILE *f){if(verifying)CHECK(fgetc(f)==EOF);done(f);}
static void stones(Board b,char *black,char *white){
 black[0]=white[0]=0;
 for(int j=0;j<N;j++)for(int k=0;k<2;k++)if(has(&b,k,j))strcat(k?white:black,coord[j]);
}
static void match_index(const char *stem){
 FILE *f=file(stem,".tree","rb");int hd[5];
 CHECK(fread(hd,sizeof hd,1,f)==1&&hd[0]==0x6400&&hd[1]==n&&hd[2]==ne&&hd[3]==root&&hd[4]==rows);
 for(int i=1;i<=n;i++)if(db[i].visited){
  int id;CHECK(fread(&id,4,1,f)==1&&id==i);
  Node u;CHECK(fread(&u,sizeof u,1,f)==1&&same(&u.b,&db[i].b));
  CHECK(u.raw==db[i].raw&&u.ply==db[i].ply&&u.v==db[i].v&&u.first==db[i].first&&u.n==db[i].n&&u.visited==db[i].visited&&u.win==db[i].win);
 }
 int end;CHECK(fread(&end,4,1,f)==1&&end==0);
 for(int j=0;j<ne;j++){
  Edge x;CHECK(fread(&x,sizeof x,1,f)==1&&edges[j].to==x.to&&edges[j].m==x.m&&edges[j].t==x.t);
 }CHECK(fgetc(f)==EOF);done(f);
}
static int removed;
static void export_index(const char *stem,int clean){
 FILE *f=table(stem,".csv");FILE *d=clean?NULL:table(CLEAN,"_removed.csv");
 line(f,"id,source_index,ply,black,white,value,total_hint,children,arcs_move_id_transform\n");
 if(d)line(d,"parent,white,child,source_index,value\n");
 Eval a=evaluate();int size=0,lw=0,lb=0;
 for(int i=1;i<=n;i++)if(db[i].visited){
  Node s=db[i];CHECK(s.ply>=1&&s.ply<=N&&s.n>=0&&s.n<N&&s.first>=0&&s.first+s.n<=ne);
  size++;char b[800],w[800],arcs[7000]="";int pos=0;stones(s.b,b,w);
  if(!s.n){if(s.ply&1)lb++;else lw++;}
  U seen[N]={0};
  for(int j=0;j<s.n;j++){
   Edge x=edges[s.first+j];CHECK(x.to>0&&x.to<=n&&x.t<8&&x.m<N&&!seen[x.m]++);
   Node r=db[x.to];CHECK(r.visited&&r.ply==s.ply+1);
   Board tmp=s.b;put(&tmp,s.ply&1,x.m);Board target=turn(&tmp,x.t);CHECK(same(&target,&r.b));
   pos+=sprintf(arcs+pos,"%s%s:%d:%d",j?" ":"",coord[x.m],x.to,x.t);
   if(d&&!(r.ply&1)&&!r.n&&r.win!=2){
    line(d,"%d,%s,%d,%d,%d\n",i,coord[x.m],x.to,r.raw,r.v);removed++;
   }
  }
  line(f,"%d,%d,%d,%s,%s,%d,%d,%d,%s\n",i,s.raw,s.ply,b,w,s.v,total(i)==INF?0:total(i),s.n,arcs);
 }
 close_table(f);if(d)close_table(d);
 if(clean)CHECK(!lw);
 fprintf(report,"%s,%d,%d,%d,%d,%s,%s,NA,NA,NA,NA,NA,NA\n",stem+4,size,ne,lb,lw,a.proof?"PASS":"FAIL",a.under?"PASS":"UNPROVEN");
}
typedef struct{Q leaves,bad,star,late,paths;int maxPly,maxHint;} Stats;
static U *visited;
static Stats st;
static int bestChoice(int l){
 int k=-1;Node p=db[l];
 for(int j=p.first;j<p.first+p.n;j++){
  int v=edges[j].to;
  if(k<0||cost(v)<cost(edges[k].to)||(cost(v)==cost(edges[k].to)&&memo[v].leaves<memo[edges[k].to].leaves))k=j;
 }
 CHECK(k>=0&&k==memo[l].choice);return k;
}
static char path[1024];
static void replay(Plan a,int id,int src,int orientation,int frame,Board board){
 Place s=a.p[id];Node u=db[src];visited[id]=1;st.paths++;
 CHECK(s.source==src&&s.count==u.n&&trans(s.view,frame)==orientation);
 if(paths)line(paths,"%d,%d,%s,%d,%d,%d\n",id,u.raw,path,u.ply,u.v,!s.count);
 Board c=turn(&board,orientation);CHECK(same(&c,&u.b));
 if(!s.count){
  st.leaves++;CHECK(u.ply&1);
  int good=u.win==1||u.v<0,d=cost(src);
  if(!good)st.bad++;else if(d==INF)st.star++;else if(d>33)st.late++;
  if(u.ply>st.maxPly)st.maxPly=u.ply;
  if(d<INF&&d>st.maxHint)st.maxHint=d;
  if(errors&&(!good||d>=INF||d>33))
   line(errors,"%d,%d,%s,%d,%d,%d,%s\n",id,u.raw,path,u.ply,u.v,d>=INF?0:d,!good?"NOT_W":d==INF?"W_STAR":"OVER_33");
  return;
 }
 int index[N];for(int j=0;j<N;j++)index[j]=-1;
 for(int j=s.first;j<s.first+s.count;j++){Pair x=a.e[j];CHECK(index[x.w]<0);index[x.w]=j;}
 for(int j=0;j<u.n;j++){
  Edge x=edges[u.first+j];int w=rot[inv[orientation]][x.m];
  int at=index[rot[frame][w]];CHECK(at>=0);Pair y=a.e[at];
  int t=trans(x.t,orientation);Edge z=edges[bestChoice(x.to)];
  if(choices&&db[x.to].n>1){
   for(int j2=db[x.to].first;j2<db[x.to].first+db[x.to].n;j2++){
    Edge e=edges[j2];
    line(choices,"%d,%s,%s,%d,%d,%llu,%d\n",id,coord[w],coord[rot[inv[t]][e.m]],db[e.to].raw,cost(e.to)>=INF?0:cost(e.to),(unsigned long long)memo[e.to].leaves,j2==memo[x.to].choice);
   }
  }
  int b=rot[inv[t]][z.m];CHECK(rot[frame][b]==y.b);
  Board next=board;put(&next,1,w);CHECK(!five(&next,1,w));put(&next,0,b);
  size_t len=strlen(path);CHECK(len+10<sizeof path);sprintf(path+len," %s %s",coord[w],coord[b]);
  replay(a,y.child,z.to,trans(z.t,t),trans(y.t,frame),next);path[len]=0;
 }
}
static void export_plan(Plan a){
 int stage=a.stage;const char *stem=stems[stage];
 FILE *f=table(stem,".csv");
 line(f,"id,source_index,ply,black,white,value,total_hint,defenses,default_black,reply_groups_black_white_child_transform\n");
 int groups=0,defaults=0,covered=0,leaves=0;
 for(int i=0;i<a.count;i++){
  Place s=a.p[i];Node u=db[s.source];char b[800],w[800],text[9000]="";int pos=0;
  Board board=turn(&u.b,inv[s.view]);stones(board,b,w);
  if(!s.count)leaves++;
  if(s.def!=NONE)defaults++;
  for(int j=0;j<s.count;j++){
   Pair x=a.e[s.first+j];if(!free_at(&board,x.w)||!free_at(&board,x.b)||x.w==x.b)CHECK(0);
   if(x.b==s.def){
    covered++;if(j==0){pos+=sprintf(text,"*=");groups++;}
   }else{pos+=sprintf(text+pos,"%s%s=",pos?" | ":"",coord[x.b]);groups++;}
   pos+=sprintf(text+pos,"%s%s:%d:%d",(j&&x.b==s.def)?" ":"",coord[x.w],x.child,x.t);
  }
  line(f,"%d,%d,%d,%s,%s,%d,%d,%d,%s,%s\n",i,u.raw,u.ply,b,w,u.v,total(s.source)==INF?0:total(s.source),s.count,s.def==NONE?"":coord[s.def],text);
 }close_table(f);
 visited=calloc(a.count,1);CHECK(visited);
 if(!stage){
  paths=table(BEST,"_paths.csv");line(paths,"id,source_index,path,ply,value,is_leaf\n");
  choices=table(BEST,"_ties.csv");line(choices,"id,white,black,source_index,total_hint,continued_leaves,chosen\n");
  errors=table(BEST,"_limits.csv");line(errors,"id,source_index,path,ply,value,total_hint,reason\n");
 }
 strcpy(path,"h8");Board b={0};put(&b,0,112);memset(&st,0,sizeof st);
 replay(a,0,root,0,0,b);
 if(errors){close_table(paths);close_table(choices);close_table(errors);paths=choices=errors=NULL;}
 for(int i=0;i<a.count;i++)CHECK(visited[i]);
 free(visited);
 CHECK(st.leaves==memo[root].leaves&&st.star==memo[root].unbounded&&st.late==memo[root].late&&st.bad==memo[root].bad);
 printf("%s stored=%d edges=%d rules=%d defaults=%d covered=%d paths=%llu leaves=%llu bad=%llu W*=%llu late=%llu deepest=%d maxTotal=%d\n",stem,a.count,a.used,groups,defaults,covered,(unsigned long long)st.paths,(unsigned long long)st.leaves,(unsigned long long)st.bad,(unsigned long long)st.star,(unsigned long long)st.late,st.maxPly,st.maxHint);
 fprintf(report,"%s,%d,%d,%d,0,%s,%s,%llu,%llu,%llu,%d,%d,%d\n",stem+4,a.count,a.used,leaves,st.bad?"FAIL":"PASS",st.bad||st.late||st.star?"UNPROVEN":"PASS",(unsigned long long)st.leaves,(unsigned long long)st.star,(unsigned long long)st.late,groups,defaults,covered);
}

