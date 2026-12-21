/* A bound is always an absolute ply. Unknown is zero. */
static int lift73(int id,int stage){
 Origin *p=orig+id;Place s=plan.p[id];
 if(p->visited[stage])return p->root[stage];
 p->visited[stage]=1;
 int worst=0,all=1;
 if(s.count){
  U seen[N]={0};
  for(int j=0;j<s.count;j++){
   Pair e=plan.e[s.first+j];Board b=p->b;
   CHECK(!seen[e.w]++&&free_at(&b,e.w));put(&b,1,e.w);CHECK(!five(&b,1,e.w)&&free_at(&b,e.b));put(&b,0,e.b);
   Board converted=turn(&b,e.t);CHECK(same(&converted,&orig[e.child].b)&&p->ply+2==orig[e.child].ply);
   int d=lift73(e.child,stage);if(!d)all=0;if(d>worst)worst=d;
  }
 }else if(p->before)worst=p->before;
 else if(stage&&p->num){
  for(int k=p->first;k<p->first+p->num;k++){
   int d=stage==1?a1[k].d:back1[k];
   if(!d)all=0;
   if(d>worst)worst=d;
  }
 }
 if(!all||worst>p->cap)worst=0;
 CHECK(!worst||(worst>=p->ply&&(worst&1)));
 return p->root[stage]=worst;
}
static void verify73(Board b,int parent,int ply,int c,Step73 *a,int begin,int end){
 CHECK(end-begin==N-ply);
 int j=begin;
 for(int w=0;w<N;w++)if(free_at(&b,w)){
  Step73 t=a[j++];CHECK(t.parent==parent&&t.w==w);
  Board child=b;put(&child,1,w);
  if(five(&child,1,w)){CHECK(t.kind==IMPOSSIBLE&&!t.d&&t.m==NONE);continue;}
  CHECK(t.m<N&&free_at(&child,t.m));put(&child,0,t.m);
  CHECK(!t.d||(t.d>=ply+2&&t.d<=c&&(t.d&1)));
  CHECK((t.d!=0)==(t.kind==WIN||t.kind==IMMEDIATE));
  CHECK(!five(&child,0,t.m)||t.d==ply+2);
 }
 CHECK(j==end);
}
static void summary73(FILE *f,const char *groupname,int count,int a,int b,int c){
 int v[3]={a,b,c};
 fprintf(f,"%s,%d",groupname,count);printf("%s %d",groupname,count);
 for(int i=0;i<3;i++){
  if(v[i]<0||!count){fputs(",,,",f);continue;}
  fprintf(f,",%d,%d,%.6f",v[i],count-v[i],100.*v[i]/count);printf(" %d (%.4f%%)",v[i],100.*v[i]/count);
 }
 fputs("\n",f);puts("");
}
static void delta73(int gen,int count,int start,int parentbase,Step73 *a,const char *csv,const char *tree){
 FILE *f=openfile(csv,"wb"),*g=openfile(tree,"wb");
 int header[]={0x7301,gen,count,start,parentbase};
 CHECK(sizeof(Step73)==8&&fwrite(header,sizeof header,1,g)==1);
 CHECK(fwrite(a,sizeof *a,count,g)==(size_t)count);done(g);
 g=openfile(tree,"rb");int check[5];
 CHECK(fread(check,sizeof check,1,g)==1&&!memcmp(check,header,sizeof check));
 fputs("id,generation,parent_id,white,black,ply,cap,method,direct_bound,final_bound",f);
 if(gen==1)fputs(",first_new_id,added_white_count",f);
 fputs("\n",f);
 for(int i=0;i<count;i++){
  Step73 t=a[i],x;CHECK(fread(&x,sizeof x,1,g)==1&&!memcmp(&x,&t,sizeof x));
  int id=gen==1?t.parent:a1[t.parent].parent;Origin *p=orig+id;
  fprintf(f,"%d,%d,%d,%s,%s,%d,%d,%d,%d,%d",start+i,gen,parentbase+t.parent,coord[t.w],t.m<N?coord[t.m]:"",p->ply+2*gen-(t.m==NONE),p->cap,t.kind,t.d,gen==1?back1[i]:t.d);
  if(gen==1){
   int nchild=offset[i+1]-offset[i];
   fprintf(f,",%d,%d",nchild?start+len+offset[i]:-1,nchild);
  }
  fputs("\n",f);
 }
 CHECK(fgetc(g)==EOF);done(g);done(f);
}
static void report73(void){
 int num[6]={0},pass[6][3]={{0}},solved1=0,solved2=0,final1=0,rap=0,late=0,absent=0,cut=0;
 for(int k=0;k<len;k++){
  Origin *p=orig+a1[k].parent;
  if(offset[k]!=offset[k+1]){
   CHECK(!a1[k].d);verify73(first_board(k),k,p->ply+2,p->cap,a2,offset[k],offset[k+1]);
  }
  CHECK(back1[k]==backup(k));
  solved1+=!!a1[k].d;final1+=!!back1[k];
 }
 for(int j=0;j<n2;j++)solved2+=!!a2[j].d;
 FILE *src=openfile(SAME ".csv","r"),*dst=openfile(BASE ".csv","wb"),*pend=openfile(BASE "_pending.csv","wb");
 char line[16384];CHECK(fgets(line,sizeof line,src));line[strcspn(line,"\r\n")]=0;
 fprintf(dst,"%s,generation,cap,method,bound0,bound1,bound2,first_new_id,added_white_count,missing1,missing2,rapfi_total,rapfi_within_cap\n",line);
 fputs("id,source_index,ply,black,white,value,total_hint,cap,missing_white_after1,missing_white_after2,rapfi_total,rapfi_within_cap,unresolved_white\n",pend);
 for(int i=0;i<plan.count;i++){
  Origin *p=orig+i;int leaf=!plan.p[i].count;
  if(p->num){CHECK(leaf&&!p->before);verify73(p->b,i,p->ply,p->cap,a1,p->first,p->first+p->num);}
  for(int s=0;s<3;s++)lift73(i,s);
  CHECK((!p->root[0]||p->root[0]==p->root[1])&&(!p->root[1]||p->root[1]==p->root[2]));
  int include[]={1,leaf,!leaf,leaf&&p->hint>0&&p->hint<=33,leaf&&!p->hint,leaf&&p->hint>33};
  for(int g=0;g<6;g++)if(include[g]){num[g]++;for(int s=0;s<3;s++)pass[g][s]+=!!p->root[s];}
  int miss1=0,miss2=0,eng=p->reported&&p->reported<=p->cap;
  if(leaf){rap+=eng;late+=p->reported>p->cap;absent+=!p->reported;cut+=p->prior>p->cap&&p->prior<=33;}
  for(int k=p->first;k<p->first+p->num;k++){miss1+=!a1[k].d;miss2+=!back1[k];}
  CHECK(fgets(line,sizeof line,src)&&atoi(line)==i);line[strcspn(line,"\r\n")]=0;
  fprintf(dst,"%s,0,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",line,p->cap,p->method,p->root[0],p->root[1],p->root[2],p->num?plan.count+p->first:-1,p->num,miss1,miss2,p->reported,eng);
  if(leaf&&!p->root[2]){
   char *t=line;for(int l=0;l<7;l++){t=strchr(t,',');CHECK(t);t++;}t[-1]=0;
   fprintf(pend,"%s,%d,%d,%d,%d,%d,",line,p->cap,miss1,miss2,p->reported,eng);
   int sep=0;for(int k=p->first;k<p->first+p->num;k++)if(!back1[k])fprintf(pend,"%s%s",sep++?" ":"",coord[a1[k].w]);
   fputs("\n",pend);
  }
 }
 done(src);done(dst);done(pend);
 FILE *f=openfile(BASE "_summary.csv","wb");
 fputs("group,count,direct_pass,direct_pending,direct_pct,after1_pass,after1_pending,after1_pct,after2_pass,after2_pending,after2_pct\n",f);
 const char *names[]={"original_nodes","original_leaves","original_internal","leaves_hint_1_33","leaves_hint_zero","leaves_hint_over33"};
 for(int g=0;g<6;g++)summary73(f,names[g],num[g],pass[g][0],pass[g][1],pass[g][2]);
 summary73(f,"generation1",len,-1,solved1,final1);
 summary73(f,"generation2",n2,-1,-1,solved2);
 done(f);printf("Rapfi original on time=%d late=%d absent=%d, old VCT too late=%d, root=%d\n",rap,late,absent,cut,orig[0].root[2]);
 delta73(1,len,plan.count,0,a1,BASE "_e1.csv",BASE "_e1.tree");
 delta73(2,n2,plan.count+len,plan.count,a2,BASE "_e1_e2.csv",BASE "_e1_e2.tree");
 puts("PASS: all branches, deadlines and delta trees verified");
}
