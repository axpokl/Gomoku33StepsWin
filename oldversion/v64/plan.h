/* An edge is one White move and Black's reply, both in the parent frame.
   t maps the resulting board to the stored frame of child. */
typedef struct{int child;U w,b,t,pad;} Pair;
typedef struct{int source,first,count,view,def;} Place;
typedef struct{Place *p;Pair *e;int count,used,stage;} Plan;
#define LIMIT 1500000
static const char *stems[]={BEST,SYM,SAME,DEF};
static Plan allocate_plan(int stage,int count,int pairs){
 CHECK(count>0&&count<LIMIT&&pairs>=0&&pairs<LIMIT);
 Plan a={calloc(count,sizeof(Place)),calloc(pairs+1,sizeof(Pair)),0,0,stage};
 CHECK(a.p&&a.e);return a;
}
static void discard(Plan a){free(a.p);free(a.e);}
static int trans(int a,int b){return compose[a][b];}
static int view_delta(int from,int to){return trans(inv[to],from);}
static int unfolded(Plan *a,int i,int t){
 Node *s=db+i;CHECK((s->ply&1)&&a->count<LIMIT-1&&a->used+s->n<LIMIT);
 int id=a->count++;a->p[id]=(Place){i,a->used,s->n,t,NONE};a->used+=s->n;
 for(int j=0;j<s->n;j++){
  Edge w=edges[s->first+j];int choice=memo[w.to].choice;
  CHECK(choice>=0);Edge b=edges[choice];
  int tw=trans(w.t,t),tb=trans(b.t,tw);
  int child_id=unfolded(a,b.to,tb);
  a->e[a->p[id].first+j]=(Pair){child_id,rot[inv[t]][w.m],rot[inv[tw]][b.m],0,0};
 }
 return id;
}
static int fixes_prefix(int t,const U *path,int ply){
 for(int j=0;j<ply;j++)if(rot[t][path[j]]!=path[j])return 0;
 return 1;
}
/* Stage 1 factors rotations/reflections of entire paths. Stage 2 combines
   transpositions, including paths that differ in their move order. */
static int convert(Plan *out,Plan in,int id,int *representative,U *path){
 Place s=in.p[id];int ply=db[s.source].ply;
 if(out->stage==2&&representative[s.source]>=0)return representative[s.source];
 int here=out->count++;representative[s.source]=here;
 out->p[here]=(Place){s.source,out->used,s.count,s.view,NONE};out->used+=s.count;
 Pair *dest=out->e+out->p[here].first;
 for(int j=0;j<s.count;j++){
  Pair x=in.e[s.first+j];Place child=in.p[x.child];
  int c=-1;
  if(out->stage==1)for(int k=0;k<j;k++){
   Pair y=dest[k];Place other=out->p[y.child];
   if(other.source!=child.source)continue;
   int t=view_delta(child.view,other.view);
   if(rot[t][x.w]==y.w&&rot[t][x.b]==y.b&&fixes_prefix(t,path,ply)){c=y.child;break;}
  }
  if(c<0){
   CHECK(ply+1<N);path[ply]=x.w;path[ply+1]=x.b;
   c=convert(out,in,x.child,representative,path);
  }
  dest[j]=(Pair){c,x.w,x.b,trans(view_delta(child.view,out->p[c].view),x.t),0};
 }
 return here;
}
static int default_move(const Pair *e,int len){
 int count[N]={0},best=NONE,high=1;
 for(int j=0;j<len;j++)count[e[j].b]++;
 for(int b=0;b<N;b++)if(count[b]>high){high=count[b];best=b;}
 return best;
}
static Plan reduce_plan(Plan in){
 int stage=in.stage+1;CHECK(stage>=1&&stage<=3);
 if(stage==3){
  in.stage=stage;
  for(int i=0;i<in.count;i++){
   Place *s=in.p+i;s->def=default_move(in.e+s->first,s->count);
  }return in;
 }
 Plan a=allocate_plan(stage,in.count,in.used);
 int *rep=malloc((n+1)*sizeof(int));CHECK(rep);
 for(int i=0;i<=n;i++)rep[i]=-1;
 U path[N]={112};CHECK(convert(&a,in,0,rep,path)==0);free(rep);discard(in);return a;
}
/* The final tree encodes the default reply once, followed by its listed
   defense points. Exceptions each keep their actual reply. */
static void write_plan(Plan a){
 FILE *f=file(stems[a.stage],".tree","wb");
 int hd[]={0x6401,a.stage,a.count,a.used};
 CHECK(fwrite(hd,sizeof hd,1,f)==1);
 for(int i=0;i<a.count;i++){
  Place s=a.p[i];Node u=db[s.source];Board b=turn(&u.b,inv[s.view]);
  int key[]={s.source,u.raw,u.v,u.ply};
  CHECK(fwrite(key,sizeof key,1,f)==1&&fwrite(&b,sizeof b,1,f)==1);
  fputc(s.view|(s.def==NONE?0:128),f);fputc(s.count,f);
  int groups=0;
  if(s.def!=NONE){
   for(int j=0;j<s.count;j++)groups+=a.e[s.first+j].b==s.def;
   fputc(s.def,f);fputc(groups,f);
  }
  for(int pass=0;pass<=1;pass++)for(int j=0;j<s.count;j++){
   Pair e=a.e[s.first+j];if((e.b!=s.def)!=pass)continue;
   fputc(e.w,f);if(pass)fputc(e.b,f);
   fputc(e.t,f);CHECK(fwrite(&e.child,sizeof(int),1,f)==1);
  }
 }done(f);
}
static int getbyte(FILE *f){int c=fgetc(f);CHECK(c!=EOF);return c;}
static Plan read_plan(int stage){
 FILE *f=file(stems[stage],".tree","rb");int hd[4];
 CHECK(fread(hd,sizeof hd,1,f)==1&&hd[0]==0x6401&&hd[1]==stage);
 Plan a=allocate_plan(stage,hd[2],hd[3]);a.count=hd[2];
 for(int i=0;i<a.count;i++){
  int key[4];Board b;
  CHECK(fread(key,sizeof key,1,f)==1&&fread(&b,sizeof b,1,f)==1);
  int id=key[0];CHECK(id>0&&id<=n&&db[id].visited&&db[id].raw==key[1]&&db[id].v==key[2]&&db[id].ply==key[3]);
  int flags=getbyte(f),t=flags&127,len=getbyte(f);CHECK(stage==3||!(flags&128));CHECK(t<8&&len<N&&a.used+len<=hd[3]);
  Board test=turn(&b,t);CHECK(same(&test,&db[id].b));
  int d=(flags&128)?getbyte(f):NONE,ng=d==NONE?0:getbyte(f);
  CHECK(d==NONE||(d<N&&ng>=2&&ng<=len));
  a.p[i]=(Place){id,a.used,len,t,d};
  for(int j=0;j<len;j++){
   int w=getbyte(f),m=j<ng?d:getbyte(f),r=getbyte(f),child_id;
   CHECK(w<N&&m<N&&r<8&&fread(&child_id,sizeof(int),1,f)==1&&child_id>=0&&child_id<a.count);
   a.e[a.used++]=(Pair){child_id,w,m,r,0};
  }
  if(stage==3)CHECK(default_move(a.e+a.p[i].first,len)==d);
 }CHECK(a.used==hd[3]&&fgetc(f)==EOF);done(f);return a;
}

