#include "read.h"
static int *leafIndex;
static int rootval[COUNT83],proofval[COUNT83],*complete88,*pure88;
static char *path[COUNT83];static char paths[COUNT83][192];
static void paths88(void){
 FILE *f=openfile("map/v86/paths.csv","r");char line[600],*v[24];CHECK(fgets(line,sizeof line,f));
 for(int i=0;i<COUNT83;i++){CHECK(fgets(line,sizeof line,f)&&fields76(line,v)>=4&&atoi(v[0])==i);v[3][strcspn(v[3],"\r\n")]=0;CHECK(strlen(v[3])<190);strcpy(paths[i],v[3]);path[i]=paths[i];}
 done(f);
}
static void reread88(void){
 char line[32768],*v[24];int total=0,records=0;
 FILE *f=openfile(D "wl_v87_fill_vct1s_wb1.csv","r");CHECK(fgets(line,sizeof line,f));
 for(int i=1;i<=np;i++)if(complete88[i]){
  records++;Parent *p=pars+i;Leaf *a=leaf+p->id;
  CHECK(fgets(line,sizeof line,f)&&fields76(line,v)==8&&atoi(v[0])==i&&atoi(v[1])==p->id&&atoi(v[2])==a->cap&&atoi(v[3])==complete88[i]&&atoi(v[4])==N-a->ply);
  const char *s=v[5];int def=token76(&s);CHECK(!*s&&def<N&&free_at(&a->b,def));int seen[N]={0},mcount[N]={0},mx=0;
  for(int j=6;j<=7;j++){
   v[j][strcspn(v[j],"\n\r")]=0;s=v[j];
   while(*s){
    int w=token76(&s);CHECK(*s++==':'&&!seen[w]++);int b=def;
    if(j==7){b=token76(&s);CHECK(*s++==':'&&b!=def);}
    CHECK(w!=b&&free_at(&a->b,w)&&free_at(&a->b,b));mcount[b]++;
    char *end;int d=strtol(s,&end,10);CHECK(d>0&&d<=a->cap&&d%2);s=end+(*end==' ');
    Link88 l=p->links[w];Task *r=tasks88+l.k;CHECK(l.k&&rot[l.t][b]==r->m&&d==r->d);
    if(d>mx)mx=d;total++;
   }
  }
  CHECK(mx==complete88[i]);for(int w=0;w<N;w++)CHECK(seen[w]==!!free_at(&a->b,w)&&mcount[def]>=mcount[w]);
 }
 CHECK(!fgets(line,sizeof line,f));done(f);
 printf("readback rows=%d white=%d\n",records,total);
}
static void report88(void){
 paths88();leafIndex=calloc(count+1,sizeof(int));complete88=calloc(np+1,4);pure88=calloc(np+1,4);
 FILE *mf=openfile(D "pending.csv","wb"),*out=openfile(D "wl_v87_fill_vct1s_wb1.csv","wb"),*ps=openfile(D "parents.csv","wb"),*route=openfile(D "routes.csv","wb");
 fputs("parent,leaf,key,path_to_white,limit,locked_black,last_tested_black,max_budget\n",mf);
 fputs("parent,leaf,limit,total,legal,default_black,default_white_total,exceptions_white_black_total\n",out);
 fputs("parent,leaf,representative_path,limit,legal,verified,pending,max_confirmed,default_point,default_count,existing,local,rapfi,admitted\n",ps);
 fputs("v87_id,white,black,to_leaf,leaf,extension,path,via_default,admitted\n",route);
 int full=0,ready=0,open=0,good=0,defaults=0,nested=0,allr=0,special=0,only=0,un=0,bad=0,ai=0,global[8]={0},valid[8]={0};
 for(int k=1;k<=nn;k++){
  Task *r=tasks88+k;global[r->how]++;
  if(!r->d){un++;continue;}
  CHECK(r->d<=r->cap&&r->d<=33&&r->d>r->ply&&r->d%2&&free_at(&r->b,r->m));
  Board z=r->b;put(&z,0,r->m);CHECK(!!five(&z,0,r->m)==(r->d==r->ply+1));
  if(r->how==6){ai++;CHECK(!((bad88[k].bits[r->m/64]>>(r->m%64))&1));}
  if(r->d>r->ply+1)for(int w=0;w<N;w++)if(free_at(&z,w)){
   Board b=z;put(&b,1,w);CHECK(!five(&b,1,w));
  }
 }
 for(int i=1;i<=np;i++){
  Parent *p=pars+i;int id=p->id;Leaf *a=leaf+id;leafIndex[id]=i;
  int freq[N]={0},cnt=0,top=0,def=NONE,mx=0,old=0,rap=0;
  int moves[N],end[N];const char *s=path[a->parent];int legal=N-a->ply;
  for(int w=0;w<N;w++){
   int k=p->links[w].k,t=p->links[w].t;CHECK(!!k==!!free_at(&a->b,w));if(!k)continue;
   Task *r=tasks88+k;Board z=a->b;put(&z,1,w);z=turn(&z,t);CHECK(same(&z,&r->b));
   int br=inv[a->t],ori=inv[t];int d=r->d;valid[r->how]++;
   if(!d){
    open++;fprintf(mf,"%d,%d,%d,%s %s %s %s,%d,%s,%s,%d\n",i,id,k,s,coord[a->w],coord[a->m],coord[rot[br][w]],a->cap,r->lock?coord[rot[br][rot[ori][r->m]]]:"",r->prior<N?coord[rot[br][rot[ori][r->prior]]]:"",r->spent);
    continue;
   }
   int b=rot[ori][r->m];CHECK(free_at(&a->b,b)&&w!=b&&d<=a->cap);moves[w]=b;end[w]=d;
   if(++freq[b]>top){top=freq[b];def=b;}if(d>mx)mx=d;cnt++;old+=r->how==1;rap+=r->how==6;
  }
  good+=cnt;CHECK(cnt<=legal);
  fprintf(ps,"%d,%d,%s %s %s,%d,%d,%d,%d,%d,%s,%d,%d,%d,%d,%d\n",i,id,s,coord[a->w],coord[a->m],a->cap,legal,cnt,legal-cnt,mx,def==NONE?"":coord[def],top,old,cnt-rap-old,rap,cnt==legal);
  if(cnt!=legal)continue;CHECK(top>0&&mx<=a->cap);complete88[i]=mx;pure88[i]=!(old+rap);only+=pure88[i];
  full++;ready+=cnt;defaults+=top;special+=cnt-top;
  fprintf(out,"%d,%d,%d,%d,%d,%s,",i,id,a->cap,mx,cnt,coord[def]);int x=0,y=0;
  for(int w=0;w<N;w++)if(p->links[w].k&&moves[w]==def)fprintf(out,"%s%s:%d",x++?" ":"",coord[w],end[w]);fputc(',',out);
  for(int w=0;w<N;w++)if(p->links[w].k&&moves[w]!=def)fprintf(out,"%s%s:%s:%d",y++?" ":"",coord[w],coord[moves[w]],end[w]);
  CHECK(x==top&&x+y==cnt);fputc(10,out);
 }
 done(mf);done(ps);done(out);
 for(int i=0;i<COUNT83;i++)for(int w=0;w<N;w++){
  int k=leafid[i][w];if(!k||!leafIndex[k])continue;
  int j=leafIndex[k],b=mv88[i][w],x=def88[i]==b;nested+=x&&complete88[j];allr++;
  fprintf(route,"%d,%s,%s,%d,%d,%d,%s %s %s,%d,%d\n",i,coord[w],coord[b],to88[i][w],k,j,path[i],coord[w],coord[b],x,!!complete88[j]);
 }
 done(route);CHECK(open+good==na);
 printf("full=%d pure=%d included=%d verified=%d open=%d unique_open=%d rapfi=%d default=%d except=%d nested=%d routes=%d\n",full,only,ready,good,open,un,ai,defaults,special,nested,allr);

 FILE *roll=openfile(D "rollup.csv","wb");
 fputs("v87,ply,cap,extension_missing,remaining_v87,hybrid_total,fully_expanded_total,local_only_total\n",roll);int hybrid[COUNT83]={0},cpu=0,passed=0,retained=0;
 for(int p=33;p>0;p-=2)for(int i=0;i<COUNT83;i++)if(rows83[i].ply==p){
  int mx=0,q=0,missing=0,fail=0,pure=1;
  for(int w=0;w<N;w++){
   int k=leafid[i][w];if(!k)continue;int d=bound88[i][w],v=0,local=0;
   if(k<=COUNT83){
    v=rootval[k-1];d=hybrid[k-1];local=proofval[k-1];
   }else if(leaf[k].won){v=d=leaf[k].won;local=1;}
   else{int j=leafIndex[k];CHECK(j);v=complete88[j];if(v)d=v;else{missing++;retained++;}local=pure88[j];}
   CHECK(d&&d<=bound88[i][w]&&d<=rows83[i].cap);
   if(!v)fail++;if(!local)pure=0;
   if(v>mx)mx=v;if(d>q)q=d;
  }
  hybrid[i]=q;if(!fail){rootval[i]=mx;passed++;if(pure){proofval[i]=mx;cpu++;}}
  fprintf(roll,"%d,%d,%d,%d,%d,%d,%d,%d\n",i,p,rows83[i].cap,fail,missing,q,rootval[i],proofval[i]);
 }
 done(roll);printf("hybrid=%d expanded=%d strict=%d allExpanded=%d localParents=%d retained=%d\n",hybrid[0],rootval[0],proofval[0],passed,cpu,retained);
 FILE *a=openfile(D "summary.csv","wb");fputs("expanded_parents,admitted_parents,legal,verified,pending,unique,unique_pending,admitted_edges,defaults,exceptions,nested_routes,hybrid_root,all_expanded_root,strict_root\n",a);
 fprintf(a,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",np,full,na,good,open,nn,un,ready,defaults,special,nested,hybrid[0],rootval[0],proofval[0]);done(a);
 for(int j=0;j<=6;j++)printf("method=%d unique=%d actual=%d\n",j,global[j],valid[j]);
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);snapshot=argc>1;build88(0);readlocal(0);loadlog();report88();reread88();return 0;
}
