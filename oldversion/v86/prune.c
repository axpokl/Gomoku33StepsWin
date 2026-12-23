#define __USE_MINGW_ANSI_STDIO 1
#include <io.h>
#include <fcntl.h>
#include "../v65/graph.h"
#undef FAST
#define FAST "map/v86/source/wl_v74_fix2_h8_33_mono_fast"
#include "../v65/plan.h"
#include "../v65/check.h"
#define AUD "map/v86/source/wl_v74_fix2"
static U *exact,*eligible,*finiteWL;
static int stats[6], count_raw;
static void from_raw(void){
 _setmode(_fileno(stdin),_O_BINARY);
 db=calloc(MAXDB,sizeof(Node));exact=calloc(MAXDB,1);eligible=calloc(MAXDB,1);
 finiteWL=calloc(MAXDB,1);CHECK(db&&exact&&eligible&&finiteWL);
 static char buf[1<<20];CHECK(fgets(buf,sizeof buf,stdin)&&!strncmp(buf,"index,key,label,value,depth,bound",33));
 int mismatch=0,nonexact=0;
 while(fgets(buf,sizeof buf,stdin)){
  char *p;long id=strtol(buf,&p,10);
  if(p==buf||strncmp(p,",f-15-15-",9))continue;
  CHECK(id==count_raw++);p+=9;
  char *label=strchr(p,',');CHECK(label);label++;
  char *v=strchr(label,',');CHECK(v);
  int value=atoi(v+1);if(abs(value)<10000)continue;
  Board b={0};Hash h={0};int ply=0,ct[2]={0};
  for(int k=0;k<2;k++){
   while(*p!='-'){
    int x=*p++-'a',y=0;while(isdigit((unsigned char)*p))y=y*10+*p++-'0';
    CHECK(x>=0&&x<15&&y&&y<=15);int m=x+15*(y-1);
    put(&b,k,m);h=add(h,k,m);ply++;ct[k]++;
   }p++;
  }
  if(!has(&b,0,112))continue;
  CHECK(ct[0]-ct[1]==(p[0]=='w')&&p[0]==((ply&1)?'w':'b'));
  char *bound=strchr(v+1,',');CHECK(bound);bound=strchr(bound+1,',');CHECK(bound);bound++;
  int i=add_node(b,h,ply,value,id);CHECK(i==++rows);
  if(ply==1)root=i;
  exact[i]=!strncmp(bound,"exact,",6);
  if(abs(value)==10000){stats[0]++;continue;}
  if(*label!=(value<0?'w':'l')||label[1]!=','){mismatch++;continue;}
  if((value<0)!=(ply&1)){stats[1]++;continue;}
  finiteWL[i]=1;
  if(total(i)>33){stats[2]++;continue;}
  if(total(i)<ply||!(total(i)&1)){stats[3]++;continue;}
  if(!exact[i]){
   nonexact++;
   if(strncmp(bound,(ply&1)?"upper,":"lower,",6)){stats[5]++;continue;}
  }
  eligible[i]=1;stats[4]++;
 }
 CHECK(feof(stdin)&&!ferror(stdin)&&root&&count_raw==3265798&&n==1219272&&total(root)==33);
 printf("unsupported bounds %d\n",stats[5]);
 printf("raw=%d H8 WL=%d stars=%d label_mismatch=%d reverse=%d late=%d invalid=%d good=%d nonexact=%d\n",count_raw,n,stats[0],mismatch,stats[1],stats[2],stats[3],stats[4],nonexact);
}

static Node *orig;static Edge *all;
static int *minmove,*rep;
static int early,late,nequal,nless,pruned[8],blocked,occ[8],covered;
static const char *reason[]={"KEPT","NO_TOTAL","WRONG_SIGN_OR_LABEL","WHITE_OVER_33","WHITE_INCREASE","NO_NUMERIC_BLACK","BLACK_TOO_LATE","INVALID_BOUND"};
static int status74(int i,int u){
 if(total(u)==INF)return 1;
 if(!finiteWL[u])return 2;
 if(total(u)>33)return 3;
 if(!eligible[u])return 7;
 if(total(u)>total(i))return 4;
 if(minmove[u]==INF)return 5;
 if(minmove[u]>total(u))return 6;
 return 0;
}
static void strict_graph(void){
 orig=malloc((n+1)*sizeof(Node));CHECK(orig);memcpy(orig,db,(n+1)*sizeof(Node));
 all=edges;edges=calloc(ne+1,sizeof(Edge));CHECK(edges);
 minmove=calloc(n+1,sizeof(int));rep=calloc(n+1,sizeof(int));CHECK(minmove&&rep);
 for(int i=1;i<=n;i++){
  Node s=orig[i];rep[i]=-1;minmove[i]=INF;
  if(!s.visited||(s.ply&1))continue;
  for(int j=s.first;j<s.first+s.n;j++){
   int u=all[j].to;
   if(finiteWL[u]&&total(u)<minmove[i]&&(eligible[u]||total(u)>33))minmove[i]=total(u);
  }
 }
 int out=0;
 for(int i=1;i<=n;i++){
  Node s=orig[i];db[i].visited=0;db[i].first=out;db[i].n=0;
  if(!s.visited||!eligible[i])continue;
  for(int j=s.first;j<s.first+s.n;j++){
   Edge e=all[j];int u=e.to;
   if(s.ply&1){
    if(status74(i,u))continue;
   }else if(!eligible[u]||total(u)>total(i)||total(u)!=minmove[i])continue;
   CHECK(eligible[u]&&total(u)<=total(i)&&orig[u].win!=2);
   edges[out++]=e;db[i].n++;
  }
 }
 ne=out;filter_speed();
 for(int i=1;i<=n;i++)if(db[i].visited){
  Node s=db[i];CHECK(eligible[i]&&total(i)>=s.ply&&total(i)<=33&&((s.ply&1)||s.n));
  for(int j=s.first;j<s.first+s.n;j++){
   int u=edges[j].to;CHECK(total(u)<=total(i)&&db[u].visited);
   if(!(s.ply&1))CHECK(total(u)==minmove[i]);
  }
 }
}
static void original_increases(void){
 FILE *f=table(AUD,"_white_increases_all.csv");
 line(f,"parent_source,ply,black,white,parent_total,white_move,white_source,white_total,best_black_total,within33,optimized_parent_id,child_transform\n");
 for(int i=1;i<=n;i++){
  Node s=orig[i];if(!s.visited||!eligible[i]||!(s.ply&1))continue;
  for(int j=s.first;j<s.first+s.n;j++){
   Edge e=all[j];int u=e.to;
   if(!finiteWL[u]||total(u)<=total(i))continue;
   char b[800],w[800];stones(s.b,b,w);
   if(total(u)<=33)early++;else late++;
   line(f,"%d,%d,%s,%s,%d,%s,%d,%d,%d,%d,%d,%d\n",s.raw,s.ply,b,w,total(i),coord[e.m],orig[u].raw,total(u),minmove[u]==INF?-1:minmove[u],total(u)<=33,rep[i],e.t);
  }
 }
 close_table(f);
}
static FILE *gaps,*inc,*kept,*ugap,*uinc;
static void trace74(Plan a,int id,int orient,Board b,int stage){
 Place p=a.p[id];int i=p.source;Node s=orig[i];int frame=trans(inv[p.view],orient);
 Board tmp=turn(&b,orient);CHECK(same(&tmp,&s.b)&&eligible[i]);
 int first_visit=rep[i]<0;
 if(stage==2){
  if(!first_visit){CHECK(rep[i]==id);return;}
  rep[i]=id;
 }else CHECK(rep[i]>=0);
 int found=0;char black[800],white[800];stones(b,black,white);
 for(int k=s.first;k<s.first+s.n;k++){
  Edge ew=all[k];int l=ew.to,wm=rot[inv[orient]][ew.m],t=trans(ew.t,orient);
  Board c=b;put(&c,1,wm);tmp=turn(&c,t);CHECK(same(&tmp,&orig[l].b));
  int why=status74(i,l);
  Pair *pair=NULL;
  for(int j=p.first;j<p.first+p.count;j++)if(a.e[j].w==rot[frame][wm]){CHECK(!pair);pair=a.e+j;}
  CHECK((pair==NULL)==(why!=0));
  if(why){
   if(stage==2){
    pruned[why]++;
    CHECK(orient==p.view);
    for(int q=0;q<2;q++){
     if(q&&why!=3&&why!=4)continue;
     line(q?uinc:ugap,"%d,%d,%s,%s,%s,%d,%s,%d,%d,%d,%s,%d\n",id,s.raw,path,black,white,total(i),coord[wm],orig[l].raw,total(l)==INF?-1:total(l),minmove[l]==INF?-1:minmove[l],reason[why],orig[l].n);
    }
    continue;
   }
   occ[why]++;
   int wt=total(l)==INF?-1:total(l),best=minmove[l]==INF?-1:minmove[l];
   for(int pass=0;pass<2;pass++){
    if(pass&&why!=3&&why!=4)continue;
    line(pass?inc:gaps,"%d,%d,%d,%s,%s,%s,%d,%s,%d,%d,%d,%s,%d\n",rep[i],id,s.raw,path,black,white,total(i),coord[wm],orig[l].raw,wt,best,reason[why],orig[l].n);
   }
   continue;
  }
  found++;
  Edge eb=edges[memo[l].choice];int u=eb.to,bm=rot[inv[t]][eb.m];
  CHECK(eligible[l]&&eligible[u]&&total(l)<=total(i)&&total(u)<=total(l)&&total(u)==minmove[l]);
  CHECK(pair->b==rot[frame][bm]&&a.p[pair->child].source==u);
  put(&c,0,bm);int ot=trans(eb.t,t);tmp=turn(&c,ot);CHECK(same(&tmp,&orig[u].b));
  if(stage==2){
   if(total(i)==total(l))nequal++;else nless++;
   covered++;
   line(kept,"%d,%d,%s,%d,%s,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d\n",id,s.raw,path,total(i),coord[wm],orig[l].raw,total(l),coord[bm],orig[u].raw,total(u),pair->child,db[l].n,exact[i],exact[l],exact[u]);
  }
  size_t end=strlen(path);CHECK(end+10<sizeof path);sprintf(path+end," %s %s",coord[wm],coord[bm]);
  trace74(a,pair->child,ot,c,stage);path[end]=0;
 }
 CHECK(found==p.count);
}
static void audit74(void){
 const char *header="optimized_id,unfolded_id,parent_source,parent_path,black,white,parent_total,white_move,white_source,white_total,best_black_total,reason,raw_black_children\n";
 ugap=table(AUD,"_excluded.csv");uinc=table(AUD,"_white_increases.csv");
 const char *unique_header="optimized_id,parent_source,parent_path,black,white,parent_total,white_move,white_source,white_total,best_black_total,reason,raw_black_children\n";
 line(ugap,"%s",unique_header);line(uinc,"%s",unique_header);
 gaps=table(AUD,"_excluded_paths.csv");inc=table(AUD,"_white_increases_paths.csv");kept=table(AUD,"_moves.csv");
 line(gaps,"%s",header);line(inc,"%s",header);
 line(kept,"parent_id,parent_source,example_path,parent_total,white,white_source,white_total,black,black_source,black_total,child_id,tied_fastest,parent_exact,white_exact,black_exact\n");
 Board b={0};put(&b,0,112);
 for(int s=2;s>=0;s-=2){
  Plan a=read_plan(s);strcpy(path,"h8");trace74(a,0,0,b,s);
  if(s==2)CHECK(covered==a.used);
  discard(a);
 }
 close_table(ugap);close_table(uinc);close_table(gaps);close_table(inc);close_table(kept);original_increases();
 FILE *f=table(AUD,"_audit.csv");
 line(f,"metric,representative_moves,path_occurrences\n");
 for(int i=1;i<8;i++){
  printf("%s %d paths %d\n",reason[i],pruned[i],occ[i]);
  line(f,"%s,%d,%d\n",reason[i],pruned[i],occ[i]);blocked+=pruned[i];
 }
 line(f,"retained_white_equal,%d,\n",nequal);
 line(f,"retained_white_less,%d,\n",nless);
 line(f,"retained_white_greater,0,\n");
 line(f,"retained_black_greater,0,\n");
 line(f,"raw_increase_le33,%d,\n",early);
 line(f,"raw_increase_over33,%d,\n",late);
 close_table(f);
 printf("All H8 white increases <=33 %d over33 %d, retained equal %d shorter %d, gaps %d\n",early,late,nequal,nless,blocked);
}

int main(int argc,char **argv){
 setbuf(stdout,NULL);
 CHECK(argc==1||(argc==2&&!strcmp(argv[1],"--check")));verifying=argc==2;
 init();from_raw();expand(root);
 int patched=0;
 for(int i=1;i<=n;i++){
  int raw=db[i].raw;
  if(raw==10647){
   CHECK(db[i].ply==4&&total(i)==21&&db[i].v>0);
   int g9=0;
   for(int j=db[i].first;j<db[i].first+db[i].n;j++)
    if(db[edges[j].to].raw==31432)g9=edges[j].to;
   CHECK(g9&&eligible[g9]&&total(g9)==31);
   db[i].v=30000+db[i].ply-total(g9);exact[i]=0;patched++;
  }
  /* Keep the original white targets in corrections.csv. For reconstructing
     only the two subtrees, derive the working limit from the replacement. */
  if(raw==10813||raw==10401){
   int src=raw==10813?30621:31391,child=0;
   for(int j=db[i].first;j<db[i].first+db[i].n;j++)if(db[edges[j].to].raw==src)child=edges[j].to;
   CHECK(child&&eligible[child]&&db[i].ply==4&&total(i)==(raw==10813?17:19)&&total(child)==total(i)+2);
   db[i].v=30000+db[i].ply-total(child);exact[i]=0;patched++;
  }
  if(raw==29784||raw==28881||raw==30490||raw==2211||raw==30603||raw==30607){eligible[i]=finiteWL[i]=0;patched++;}
 }
 CHECK(patched==9);strict_graph();
 if(verifying)match_index(FAST);else save_index(FAST);
 restore(FAST);
 /* The on-disk strict index is sparse. Diagnostics also need the raw
    scores of the omitted positions, never their arcs in the strict graph. */
 for(int i=1;i<=n;i++)if(!db[i].visited){
  db[i].v=orig[i].v;db[i].ply=orig[i].ply;db[i].raw=orig[i].raw;
 }else CHECK(orig[i].v==db[i].v&&orig[i].ply==db[i].ply&&eligible[i]);
 report=verifying?openfile("NUL","wb"):table(AUD,"_stages.csv");
 fprintf(report,"stage,stored_nodes,stored_arcs,black_leaves,white_leaves,conditional_on_retained_only,under_33,expanded_leaves,W_star,over_33,reply_groups,defaults,covered\n");
 export_index(FAST,1);
 Plan a={0};
 for(int i=0;i<3;i++){
  if(!verifying){
   if(i==0){a=allocate_plan(0,LIMIT-1,LIMIT-1);CHECK(unfolded(&a,root,0)==0);}
   else a=reduce_plan(a);
   write_plan(a);discard(a);
  }
  a=read_plan(i);export_plan(a);
  if(verifying||i==2)discard(a);
 }
 done(report);audit74();
 CHECK(!st.bad&&!st.late&&!st.star);
 puts("PASS: finite totals, monotonicity, fastest tie-break, all stored paths replayed. Excluded moves are NOT proved.");
 return 0;
}
