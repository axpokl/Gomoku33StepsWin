#include "read.h"
#undef D
#define D "map/v88/variant/"
static U changed[COUNT83][N];
static void variant(void){
 FILE *f=openfile("map/v88/trial.csv","r");char buf[256];CHECK(fgets(buf,sizeof buf,f));
 int *chosen=calloc(nn+1,4),*dist=calloc(nn+1,4),*orig=calloc(nn+1,4),*trial=calloc(nn+1,4),ix=0,n=0,b=0;
 while(fgets(buf,sizeof buf,f)){
  int k,m,p,c,g,d,play,first;char ev[32];ix++;
  CHECK(sscanf(buf,"%d,%d,%d,%d,%d,%31[^,],%d,%d,%d",&k,&m,&p,&c,&g,ev,&d,&play,&first)==9&&k>0&&k<=nn);
  Task *r=tasks88+k;CHECK(r->lock&&r->cap==c);
  if(!d||m==NONE||r->d)continue;
  CHECK(d<=c&&d%2&&d>p&&p==r->ply+1&&play==first&&play!=m&&free_at(&r->b,play)&&free_at(&r->b,m)&&!strncmp(ev,"-M",2)&&p+number76(ev+2,33)==d);
  if((bad88[k].bits[m/64]>>(m%64))&1)continue;
  chosen[k]=m;dist[k]=d;trial[k]=ix+1;
 }
 done(f);
 for(int pass=0;pass<=1;pass++){
 FILE *out=pass?openfile(D "replace.csv","wb"):NULL;
 if(pass)fputs("v87,white,old_black,new_black,old_limit,total,task,trial_line,old_leaf,was_pending\n",out);
 for(int i=0;i<COUNT83;i++)for(int w=0;w<N;w++)if(bound88[i][w]){
  Board a=rows83[i].b,z;put(&a,1,w);int t=canonical84(a,&z),k=heads[hash84(z)];
  while(k&&!same(&tasks88[k].b,&z))k=tasks88[k].next;
  if(!k||!dist[k])continue;
  Task *r=tasks88+k;int l=leafid[i][w];
  if(!pass){
   if(ref88[i][w]||l<=COUNT83||dist[k]>bound88[i][w]){dist[k]=0;b++;continue;}
   orig[k]=r->m;
  }else{
   if(rot[t][mv88[i][w]]!=orig[k]){
    for(t=0;t<8;t++){Board q=turn(&a,t);if(same(&z,&q)&&rot[t][mv88[i][w]]==orig[k])break;}CHECK(t<8);
   }
   int m=rot[inv[t]][chosen[k]];CHECK(free_at(&a,m)&&dist[k]<=bound88[i][w]&&!ref88[i][w]);
   fprintf(out,"%d,%s,%s,%s,%d,%d,%d,%d,%d,%d\n",i,coord[w],coord[mv88[i][w]],coord[m],bound88[i][w],dist[k],k,trial[k],l,!leaf[l].won);
   mv88[i][w]=m;bound88[i][w]=dist[k];changed[i][w]=1;n++;
   r->d=dist[k];r->m=chosen[k];r->how=6;
  }
 }
 if(pass)done(out);
 }
 printf("variant changed=%d excluded=%d\n",n,b);
 free(dist);free(orig);free(chosen);free(trial);
}

static int cross[2][225],mapt[2][225],oldm[2]={68,99},mapped[2],leafrot[2];
static Board updated[2];static int baseCount;
static void branch(void){
 baseCount=nn;bad88=realloc(bad88,(baseCount+500)*sizeof(Set));CHECK(bad88);memset(bad88+baseCount+1,0,499*sizeof(Set));CHECK(pars[13483].id==802014&&leaf[802014].occ==1);
 for(int j=0;j<2;j++){
  int m=oldm[j];Board u=rows83[4172].b,b;put(&u,1,point("k6"));canonical84(u,&b);
  for(int k=heads[hash84(b)];k;k=tasks88[k].next)if(same(&b,&tasks88[k].b))CHECK(tasks88[k].m==NONE||tasks88[k].i==13483);
  put(&u,0,m);leafrot[j]=canonical84(u,updated+j);
  for(int k=1;k<=count;k++)CHECK(!same(&leaf[k].b,updated+j));
  for(int w=0;w<N;w++)if(free_at(&u,w)){
   Board a=u,z;put(&a,1,w);CHECK(!five(&a,1,w));int t=canonical84(a,&z),h=hash84(z),k=heads[h];while(k&&!same(&tasks88[k].b,&z))k=tasks88[k].next;
   if(!k){k=++nn;CHECK(nn<na);tasks88[k]=(Task){z,heads[h],13483,w,t,10,23,NONE,0,0,0,0,NONE,NONE};heads[h]=k;}
   else mapped[j]++;
   cross[j][w]=k;mapt[j][w]=t;
  }
 }
 for(int i=0;i<COUNT83;i++)if(rows83[i].ply==9){
  Board x=rows83[i].b;memset(x.a[1],0,sizeof x.a[1]);Board y;canonical84(x,&y);
  int match=0;for(int j=0;j<2;j++){Board z=updated[j],b;memset(z.a[1],0,sizeof z.a[1]);canonical84(z,&b);match+=same(&b,&y);}
  if(!match)continue;
  for(int w=0;w<N;w++)if(bound88[i][w]){
   Board b=rows83[i].b,z;put(&b,1,w);int t=canonical84(b,&z),k=heads[hash84(z)];while(k&&!same(&tasks88[k].b,&z))k=tasks88[k].next;
   if(k>baseCount){Task *a=tasks88+k;int m=rot[t][mv88[i][w]];CHECK(a->m==NONE||a->m==m);a->m=m;a->lock=1;}
  }
 }
 printf("new tasks %d matches %d/%d\n",nn-baseCount,mapped[0],mapped[1]);
}
static int live[1800000],activeN,activeParents;
static U *taken;
static void switch88(void){
 branch();
 char s[512];FILE *f=openfile(D "branch.csv","rb");CHECK(fgets(s,sizeof s,f));
 Trace trace={0};trace.active=1;
 FILE *proof=openfile(D "branch.proof","rb");int k;
 for(;;){
  CHECK(fread(&k,4,1,proof)==1);if(!k)break;CHECK(k>baseCount&&k<=nn&&!tasks88[k].d);Task *r=tasks88+k;
  trace.n=0;trace.last=decode83(proof,&trace,12,1);
  int j=0,w=r->w;if(cross[0][w]!=k)j=1;CHECK(cross[j][w]==k);
  char c[12],wh[12],m[12];int d,id,how;long pos=ftell(f);CHECK(!fseek(f,0,SEEK_SET));CHECK(fgets(s,sizeof s,f));
  while(fgets(s,sizeof s,f)){
   CHECK(sscanf(s,"%11[^,],%11[^,],%11[^,],%d,%d,%d",c,wh,m,&d,&id,&how)==6);if(id==k)break;
  }
  CHECK(id==k&&point(wh)==w&&point(c)==oldm[j]&&(how==4||how==5)&&d<=23&&d>10&&d%2);
  int x=rot[mapt[j][w]][point(m)];CHECK(!r->lock||r->m==x);CHECK(after88(r,x,d,how-4,&trace,0));r->m=x;r->d=d;r->how=how;CHECK(!fseek(f,pos,SEEK_SET));
 }
 done(proof);free(trace.v);
 FILE *ai=openfile(D "branch_ai.csv","r");CHECK(fgets(s,sizeof s,ai));
 while(fgets(s,sizeof s,ai)){
  int m,p,c,b,d,x,y;char ev[24];CHECK(sscanf(s,"%d,%d,%d,%d,%d,%23[^,],%d,%d,%d",&k,&m,&p,&c,&b,ev,&d,&x,&y)==9);
  if(m==NONE||!d)continue;CHECK(k>baseCount&&k<=nn&&x==y&&c==23&&p==11&&d<=c&&d%2&&!strncmp(ev,"-M",2)&&p+atoi(ev+2)==d);
  Task *r=tasks88+k;CHECK(free_at(&r->b,m)&&x!=m&&free_at(&r->b,x)&&(!r->lock||r->m==m));r->m=m;r->d=d;r->how=6;
 }
 done(ai);int calls=0;rewind(f);CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
  char c[12],wh[12],m[12];int d,how;CHECK(sscanf(s,"%11[^,],%11[^,],%11[^,],%d,%d,%d",c,wh,m,&d,&k,&how)==6);
  int j=point(c)==68?0:1,w=point(wh);if(!(cross[j][w]==k&&k&&tasks88[k].d==d&&d<=23&&tasks88[k].m==rot[mapt[j][w]][point(m)])){printf("at %s key=%d expected=%d time=%d orig=%d m=%d expected=%d\n",s,k,cross[j][w],d,tasks88[k].d,tasks88[k].m,rot[mapt[j][w]][point(m)]);exit(3);}calls++;
 }
 done(f);CHECK(calls==432);
 int i=4172,u=point("k6"),id=802014;Leaf *a=leaf+id;CHECK(!ref88[i][u]&&leafid[i][u]==id&&a->occ==1&&a->parent==i&&a->w==u);
 f=openfile("map/v88/k6.csv","r");CHECK(fgets(s,sizeof s,f));int nr=1,found=0;
 while(fgets(s,sizeof s,f)){nr++;int m,x,y;char ev[24];if(sscanf(s,"1,%d,9,25,55000,%23[^,],23,%d,%d",&m,ev,&x,&y)==4&&m==68&&x==y&&!strcmp(ev,"-M14"))found=nr;}
 done(f);CHECK(found);
 f=openfile(D "replace.csv","ab");fprintf(f,"4172,k6,i7,i5,25,23,k6,%d,802014,1\n",found);done(f);
 a->b=updated[0];a->cap=23;a->m=68;a->t=leafrot[0];to88[i][u]=a->t;bound88[i][u]=23;mv88[i][u]=68;
 Parent *p=pars+13483;memset(p->links,0,sizeof p->links);
 for(int w=0;w<N;w++)if(cross[0][w]){
  int t=mapt[0][w],v=rot[a->t][w];k=cross[0][w];
  int tr=0;for(;tr<8;tr++)if(rot[tr][rot[a->t][0]]==rot[t][0]&&rot[tr][rot[a->t][1]]==rot[t][1])break;CHECK(tr<8);p->links[v]=(Link88){k,tr};
 }
 for(i=0;i<COUNT83;i++)for(int w=0;w<N;w++)if(leafid[i][w]&&!changed[i][w])live[leafid[i][w]]++;
 taken=calloc(nn+1,1);na=0;
 for(i=1;i<=np;i++)if(live[pars[i].id]){
  activeParents++;for(int w=0;w<N;w++)if((k=pars[i].links[w].k)){na++;if(!taken[k])activeN++;taken[k]=1;}
 }
 printf("active=%d tasks=%d edges=%d\n",activeParents,activeN,na);
}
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
  if(!taken[k])continue;Task *r=tasks88+k;global[r->how]++;
  if(!r->d){un++;continue;}
  CHECK(r->d<=r->cap&&r->d<=33&&r->d>r->ply&&r->d%2&&free_at(&r->b,r->m));
  Board z=r->b;put(&z,0,r->m);CHECK(!!five(&z,0,r->m)==(r->d==r->ply+1));
  if(r->how==6){ai++;CHECK(!((bad88[k].bits[r->m/64]>>(r->m%64))&1));}
  if(r->d>r->ply+1)for(int w=0;w<N;w++)if(free_at(&z,w)){
   Board b=z;put(&b,1,w);CHECK(!five(&b,1,w));
  }
 }
 for(int i=1;i<=np;i++){
  Parent *p=pars+i;int id=p->id;Leaf *a=leaf+id;if(!live[id])continue;leafIndex[id]=i;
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
  int k=leafid[i][w];if(changed[i][w]||!k||!leafIndex[k])continue;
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
   if(changed[i][w]){v=d;}else if(k<=COUNT83){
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
 fprintf(a,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",activeParents,full,na,good,open,activeN,un,ready,defaults,special,nested,hybrid[0],rootval[0],proofval[0]);done(a);
 for(int j=0;j<=6;j++)printf("method=%d unique=%d actual=%d\n",j,global[j],valid[j]);
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);snapshot=argc>1;build88(0);readlocal(0);loadlog();variant();switch88();report88();reread88();return 0;
}
