#include "book.h"
typedef struct{Board b;Q key;int next,row,total,value;} Hint;
static Hint *db;static int dn,dmax;
static int bucket(Q x){return (int)x&(BUCKETS-1);}
static int lookup(const Board *b,Hash a,int row,int total){
 int t=smallest(a);Q h=a.h[t];int j=bucket(h);
 for(int i=heads[j];i;i=db[i].next)if(db[i].key==h){
  Board c=turn(b,t);
  if(same(&c,&db[i].b)){
   if(row>=0&&total<db[i].total){db[i].total=total;db[i].row=row;}
   return i;
  }
 }
 if(row<0)return 0;
 if(++dn>=dmax){dmax+=32768;db=realloc(db,sizeof *db*dmax);CHECK(db);}
 db[dn]=(Hint){turn(b,t),h,heads[j],row,total,0};heads[j]=dn;return dn;
}
static int rows,usable,h8rows;
static void load_db(void){
 static char line[1<<20];FILE *f=openfile(RAW ".csv","rb");
 CHECK(fgets(line,sizeof line,f)&&!strncmp(line,"index,key,label,value,",22));
 while(fgets(line,sizeof line,f)){
  /* Free text can contain embedded NULs/newlines. Validate sequential record indices. */
  char *p;long idx=strtol(line,&p,10);
  if(p==line||*p!=','||strncmp(p+1,"f-15-15-",8))continue;
  CHECK(idx==rows);int row=rows++;
  if(strncmp(++p,"f-15-15-",8))continue;
  p+=8;char *end=strchr(p,',');CHECK(end&&end>p);
  char *v=strchr(end+1,',');CHECK(v);int value=atoi(v+1);
  Board b={0};Hash h={0};int count[2]={0};
  for(int k=0;k<2;k++){
   while(p<end&&*p!='-'){
    int x=*p++-'a',y=0;while(isdigit((unsigned char)*p))y=y*10+*p++-'0';
    CHECK(x>=0&&x<15&&y>=1&&y<=15);
    int m=x+15*(y-1);put(&b,k,m);h=add(h,k,m);count[k]++;
   }CHECK(*p=='-');p++;
  }
  int ply=count[0]+count[1],total=ply+30000-abs(value);
  if(!has(&b,0,112))continue;
  h8rows++;
  if(count[0]-count[1]!=(end[-1]=='w'))continue;
  if(!((end[-1]=='w'&&value<=-29968)||(end[-1]=='b'&&value>=29968))||total>33||total<ply)total=99;
  else usable++;
  int ix=lookup(&b,h,row,total);db[ix].value=value;
 }done(f);CHECK(rows==3265798);printf("rows=%d eligible=%d indexed_positions=%d\n",rows,usable,dn);
}
static int build(Board b,Hash h,int hint,int ply,int last){
 Edge e[N];int n=0,win=five(&b,0,last);
 State s={b,0,0,db[hint].row,ply,db[hint].total,win,NONE,{{{0}}}};
 int id=append(&base,s,e),orient=smallest(h);
 if(!win&&ply<33)for(int w=0;w<N;w++)if(free_at(&b,w)){
  Board c=b;put(&c,1,w);Hash a=add(h,1,w);int l=lookup(&c,a,-1,0);
  if(!l)continue;
  if(db[l].total>33){put(&base.s[id].tags,1,w);continue;}
  if(five(&c,1,w)){put(&base.s[id].tags,0,w);continue;}
  int best=0,m=-1;
  for(int j=0;j<N;j++)if(free_at(&c,j)){
   Board d=c;put(&d,0,j);int f=lookup(&d,add(a,0,j),-1,0);
   if(f&&db[f].total<=33&&(!best||db[f].total<db[best].total||
    (db[f].total==db[best].total&&rot[orient][j]<rot[orient][m]))){best=f;m=j;}
  }
  if(!best)put(&base.s[id].tags,0,w);
  if(best){put(&c,0,m);int child=build(c,add(a,0,m),best,ply+2,m);
   e[n++]=(Edge){child,w,m,0,db[l].total};}
 }
 base.s[id].n=n;base.s[id].first=base.ne;
 if(base.ne+n>=base.ce){base.ce+=8192;base.e=realloc(base.e,sizeof(Edge)*base.ce);CHECK(base.e);}
 memcpy(base.e+base.ne,e,n*sizeof(Edge));base.ne+=n;return id;
}


/* Evaluate all eligible raw continuations before choosing Black's one reply.
   Each bit is an independent hypothesis. White AND, Black OR. */
enum { ONLY_W=1, BOTH=2, RAW_ALL=4, LEGAL=8, MONOTONE=16, ORIGINAL=32, FULL=63 };
typedef struct {int any,fast,done;} Proof;
static Proof *memo;
static int before_w,before_l,alternatives;
static int eligible(int i){return i&&db[i].total<=33;}
static Proof before(Board b,Hash h,int id,int ply,int last){
 if(memo[id].done)return memo[id];
 Proof out={FULL,FULL,1};int count=0,raw=0,missing=0,expired=0;
 before_w++;
 if(five(&b,0,last))return memo[id]=out;
 for(int w=0;w<N;w++)if(free_at(&b,w)){
  Board c=b;put(&c,1,w);Hash a=add(h,1,w);int l=lookup(&c,a,-1,0);
  if(l)raw++;
  if(five(&c,1,w)){out.any&=~LEGAL;out.fast&=~LEGAL;}
  if(!eligible(l)){missing++;continue;}
  count++;before_l++;
  int all=0,fast=0,low=100,raw_next=0;
  if(!five(&c,1,w)){
   for(int j=0;j<N;j++)if(free_at(&c,j)){
    Board d=c;put(&d,0,j);Hash u=add(a,0,j);int f=lookup(&d,u,-1,0);if(f)raw_next++;if(!eligible(f))continue;
    alternatives++;Proof q=before(d,u,f,ply+2,j);
    if(db[f].total>db[l].total){q.any&=~MONOTONE;q.fast&=~MONOTONE;}
    all|=q.any;
    if(db[f].total<low){fast=0;low=db[f].total;}
    if(db[f].total==low)fast|=q.fast;
   }
   if(low==100)all=fast=BOTH|RAW_ALL|MONOTONE|(raw_next?0:ORIGINAL);
  }
  if(db[l].total>db[id].total)expired++;
  out.any&=all;out.fast&=fast;
 }
 int mask=FULL;
 if(raw>count)mask&=~(RAW_ALL|ORIGINAL);
 if((count&&missing)||ply>=33)mask&=~LEGAL;
 if(expired)mask&=~MONOTONE;
 out.any&=mask;out.fast&=mask;return memo[id]=out;
}
static int raw_terminal_l,raw_terminal_w,star,over,other,wleaf,lleaf,absent,filtered,internal_gaps,rawpairs,slower,up_wl,up_lw,rootraw;
static FILE *paths,*defenses,*points,*ends;
/* A white position may be missing even though a W reply was recorded via
   another move order. Reverse-index all W boards, then check full equality. */
#define INDEX_BITS 25
static U candidate[1<<INDEX_BITS];
static void index_replies(void){
 for(int i=1;i<=dn;i++)if(eligible(i)&&db[i].value<0){
  Board b=db[i].b;Hash h={0};
  for(int k=0;k<2;k++)for(int j=0;j<N;j++)if(has(&b,k,j))h=add(h,k,j);
  for(int m=0;m<N;m++)if(m!=112&&has(&b,0,m)){
   Hash a=add(h,0,m);
   candidate[a.h[smallest(a)]&((1<<INDEX_BITS)-1)]=1;
  }
 }
}
static FILE *bridges;
static int possible,possible_internal;
static char pathstr[180]="h8";
static int after(int id,Hash h){
 State *s=base.s+id;Board b=s->board;
 int node=lookup(&b,h,-1,0);CHECK(eligible(node)&&db[node].row==s->row&&s->total==db[node].total);
 fprintf(paths,"%d,%s\n",id,pathstr);
 if(s->win)return FULL;
 int result=FULL,count=0,missing=0,excluded=0;
 for(int w=0;w<N;w++)if(free_at(&b,w)){
  Board c=b;put(&c,1,w);Hash a=add(h,1,w);int l=lookup(&c,a,-1,0);
  Edge *x=at(&base,s,w);
  if(id==0&&l)rootraw++;
  if(five(&c,1,w))result&=~LEGAL;
  if(!eligible(l)){
   CHECK(!x);missing++;
   if(candidate[a.h[smallest(a)]&((1<<INDEX_BITS)-1)]&&!five(&c,1,w)){
    int best=0,m=-1;
    for(int j=0;j<N;j++)if(free_at(&c,j)){
     Board d=c;put(&d,0,j);int f=lookup(&d,add(a,0,j),-1,0);
     if(eligible(f)&&(!best||db[f].total<db[best].total)){best=f;m=j;}
    }
    if(best){
     possible++;possible_internal+=!wleaf_node(s);
     fprintf(bridges,"%d,%s,%d,%s,%d,%d\n",id,coord[w],l?db[l].row:-1,coord[m],db[best].row,db[best].total);
    }
   }
   if(l){
    CHECK(has(&s->tags,1,w));filtered++;excluded++;int v=db[l].value;
    if(v==10000)star++;else if(v>10000)over++;else other++;
    fprintf(points,"%d,%s,%d,%d,%s\n",id,coord[w],db[l].row,v,v==10000?"L_STAR":v>10000?"OVER_33":"OTHER");
   }
   else {CHECK(free_at(&s->tags,w));absent++;}
   continue;
  }
  count++;int low=100,candidates=0,next=0;
  for(int j=0;j<N;j++)if(free_at(&c,j)){
   Board d=c;put(&d,0,j);int k=lookup(&d,add(a,0,j),-1,0);
   if(k)next++;
   if(eligible(k)){candidates++;if(db[k].total<low)low=db[k].total;}
  }
  if(db[l].total>s->total){up_wl++;result&=~MONOTONE;}
  if(!x){
   CHECK(low==100||five(&c,1,w));lleaf++;CHECK(has(&s->tags,0,w));
   fprintf(points,"%d,%s,%d,%d,%s\n",id,coord[w],db[l].row,db[l].value,next?"L_CUT":"L_RAW");
   if(!next)raw_terminal_l++;
   result&=five(&c,1,w)?0:BOTH|RAW_ALL|MONOTONE|(next?0:ORIGINAL);
  }else{
   rawpairs++;CHECK(x->estimate==db[l].total);
   if(base.s[x->child].total!=low)slower++;
   if(low>db[l].total){up_lw++;result&=~MONOTONE;}
   size_t n=strlen(pathstr);CHECK(n+10<sizeof pathstr);
   sprintf(pathstr+n," %s %s",coord[w],coord[x->b]);
   result&=after(x->child,add(a,0,x->b));pathstr[n]=0;
  }
  fprintf(defenses,"%d,%s,%d,%d,%d,%s,%d,%d\n",id,coord[w],db[l].row,db[l].total,candidates,x?coord[x->b]:"",x?x->child:-1,x?low:0);
 }
 if(!count){wleaf++;if(!excluded)raw_terminal_w++;fprintf(ends,"%d,%d,%s\n",id,s->row,excluded?"W_CUT":"W_RAW");}
 else{internal_gaps+=missing;if(missing)result&=~LEGAL;}
 if(s->ply>=33)result&=~LEGAL;
 if(excluded)result&=~(RAW_ALL|ORIGINAL);
 return result;
}
static const char *yn(int k){return k?"PASS":"UNPROVEN";}
int main(void){
 init();setbuf(stdout,NULL);load_db();Board b={0};put(&b,0,112);Hash h={0};h=add(h,0,112);
 int r=lookup(&b,h,-1,0);CHECK(eligible(r));
 memo=calloc(dn+1,sizeof *memo);CHECK(memo);Proof orig=before(b,h,r,1,112);
 printf("before: any=%d fastest=%d\n",orig.any,orig.fast);
 build(b,h,r,1,112);write_graph(&base,BASE,0);
 free(base.s);free(base.e);CHECK(read_graph(&base,BASE)==0);export_graph(&base,BASE,0);
 ends=openfile(BASE "_leaves.csv","wb");fprintf(ends,"id,W_raw_index,kind\n");
 paths=openfile(BASE "_paths.csv","wb");fprintf(paths,"id,path\n");
 defenses=openfile(BASE "_defenses.csv","wb");fprintf(defenses,"parent,white,L_raw_index,L_total,black_options,selected,child,W_total\n");
 points=openfile(BASE "_gaps.csv","wb");fprintf(points,"parent,white,raw_index,value,reason\n");
 index_replies();bridges=openfile(BASE "_bridges.csv","wb");
 fprintf(bridges,"parent,white,L_index,possible_reply,W_index,W_total\n");
 int result=after(0,h);done(ends);done(bridges);done(paths);done(points);done(defenses);
 CHECK(rawpairs==base.ne&&base.ne+1==base.ns&&!slower);
 FILE *f=openfile(BASE "_audit.txt","wb");
 fprintf(f,"raw_rows=%d\nh8_rows=%d\neligible=%d\nroot_raw_white=%d\nroot_legal_white=224\nbefore_W_classes=%d\nbefore_L_edges=%d\nbefore_black_candidates=%d\nstates=%d\nselected_pairs=%d\nW_leaves=%d\nL_leaves=%d\nall_retained_L=%d\nraw_white_outside_filter=%d\nabsent_white=%d\ninternal_white_outside_filter_or_absent=%d\nslower_selected=%d\nW_to_L_total_increase=%d\nL_to_W_total_increase=%d\n",rows,h8rows,usable,rootraw,before_w,before_l,alternatives,base.ns,rawpairs,wleaf,lleaf,rawpairs+lleaf,filtered,absent,internal_gaps,slower,up_wl,up_lw);
 fprintf(f,"indirect_W_candidates=%d\nindirect_W_internal=%d\n",possible,possible_internal);
 fprintf(f,"L_star=%d\nover_33=%d\nother=%d\n",star,over,other);
 fprintf(f,"W_no_raw_child=%d\nL_no_raw_child=%d\n",raw_terminal_w,raw_terminal_l);
 const char *names[]={"eligible_W_leaves_only","eligible_W_and_L_leaves","all_recorded_white","all_legal_white_assume_W_leaves","eligible_WL_nonincreasing_total","raw_true_leaves_only"};
 for(int i=0;i<6;i++){
  int k=1<<i;
  fprintf(f,"%s any=%s fastest=%s selected=%s\n",names[i],yn(orig.any&k),yn(orig.fast&k),yn(result&k));
 }
 fprintf(f,"selected_minimality_and_L_accounting=PASS\n");done(f);
 printf("after=%d states=%d W_leaves=%d L_leaves=%d internal_gaps=%d\n",result,base.ns,wleaf,lleaf,internal_gaps);
 CHECK(!(orig.fast&BOTH)||(result&BOTH));return 0;
}

