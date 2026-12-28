/* All coordinates in the extension use the displayed parent frame.
   Keep incoming transforms and original IDs. New leaves have synthetic
   negative source indices and cannot acquire children in this run. */
static char paths[MAXP][200];
static int to_game[MAXP],ranked[MAXP],good[MAXP],strictok[MAXP],openct[MAXP],latect[MAXP],worst[MAXP];
static void trace_paths(int i){
 Parent p=P[i];Place s=plan.p[i];int t=to_game[i];U seen[N]={0};
 for(int j=0;j<s.count;j++){
  Pair a=plan.e[s.first+j];Board b=p.b;
  CHECK(!seen[a.w]++);put(&b,1,a.w);CHECK(!five(&b,1,a.w));put(&b,0,a.b);
  Board v=turn(&b,a.t);CHECK(same(&v,&P[a.child].b)&&p.ply+2==P[a.child].ply);
  if(!paths[a.child][0]){
   char path[200];int z=snprintf(path,sizeof path,"%s %s %s",paths[i],coord[rot[t][a.w]],coord[rot[t][a.b]]);
   CHECK(z>0&&z<200);strcpy(paths[a.child],path);
   to_game[a.child]=compose[t][inv[a.t]];trace_paths(a.child);
  }
 }
}
static void stones(const Board *b,int side,char *s){
 *s=0;for(int i=0;i<N;i++)if(has(b,side,i))strcat(s,coord[i]);
}
static int order_time(const void *a,const void *b){
 int x=*(const int*)a,y=*(const int*)b;
 if(Original[x].ms!=Original[y].ms)return Original[y].ms-Original[x].ms;
 return x-y;
}
static const char *name_of[]={"UNRESOLVED","CHILD_VCT","REPLY_VCT","RAPFI_REPLY","RAPFI_CHILD"};
static void improve(Extra *x,int cls,int value){
 if(value>0&&(!x->total||value<x->total)){x->total=value;x->cls=cls;}
}
static void classify(void){
 strcpy(paths[0],"h8");trace_paths(0);int nr=0;
 for(int i=0;i<plan.count;i++){CHECK(paths[i][0]);if(P[i].num)ranked[nr++]=i;}
 CHECK(nr==np);qsort(ranked,np,sizeof(int),order_time);
 int known=0,nv=0,over=0,unk=0,solved=0,strict=0;
 for(int k=0;k<nj;k++){
  Job j=J[k];Parent p=P[j.id];Extra *x=E+k;int b=choose(k);
  CHECK(x->type&&b<N&&b==x->choice&&free_at(&p.b,b)&&b!=j.w);
  CHECK(fastok(k)||x->a[0].limit);
  if(won((Result){x->type,0,0}))x->child=p.ply+2+x->depth;
  improve(x,1,x->child);
  if(j.b==b&&j.d)improve(x,2,p.ply+1+j.d);
  if(x->a[0].move==b)improve(x,3,bound_of(x->a[0]));
  improve(x,4,bound_of(x->a[1]));
  CHECK(!x->total||(x->total%2&&x->total>=p.ply+2));
  CHECK(x->a[0].mate>=0&&x->a[1].mate>=0);
  int id=j.id;
  if(childok(k)||fastok(k)){strictok[id]++;nv++;}
  if(x->total>worst[id])worst[id]=x->total;
  if(!x->total){openct[id]++;unk++;}
  else if(x->total>33){latect[id]++;over++;}
  else {good[id]++;known++;}
 }
 for(int j=0;j<np;j++){
  int i=ranked[j];solved+=good[i]==P[i].num;strict+=strictok[i]==P[i].num;
 }
 printf("New leaves: within33=%d (strict=%d), over=%d, unresolved=%d. Parents all33=%d strict=%d / %d\n",known,nv,over,unk,solved,strict,np);
}
static void blockio(FILE *f,const void *v,size_t len,int audit){
 if(!audit)CHECK(fwrite(v,len,1,f)==1);
 else{U buf[128];CHECK(len<=sizeof buf&&fread(buf,len,1,f)==1&&!memcmp(buf,v,len));}
}
static void write_book(int audit){
 FILE *f=openfile(PLUS ".tree",audit?"rb":"wb");
 FILE *out=audit?NULL:openfile(PLUS ".csv","wb");
 FILE *in=openfile(SAME ".csv","r");char line[16384];
 int hd[]={0x6401,2,plan.count+nj,plan.used+nj};blockio(f,hd,sizeof hd,audit);
 CHECK(fgets(line,sizeof line,in));if(!audit)fputs(line,out);
 for(int i=0;i<plan.count+nj;i++){
  Board b;int key[4];U info[2];Place s={0};
  if(i<plan.count){
   s=plan.p[i];Parent p=P[i];b=p.b;
   key[0]=s.source;key[1]=p.raw;key[2]=db[s.source].v;key[3]=p.ply;
   CHECK(!s.count||!p.num);info[0]=s.view;info[1]=s.count+p.num;
   CHECK(fgets(line,sizeof line,in)&&atoi(line)==i&&strchr(line,'\n'));
   if(!audit){
    if(!p.num)fputs(line,out);
    else{
     char *last=strstr(line,",0,,\n");CHECK(last);*last=0;
     fprintf(out,"%s,%d,,",line,p.num);
    }
   }
  }else{
   int k=i-plan.count;Job j=J[k];Extra x=E[k];
   b=after_white(j);put(&b,0,x.choice);
   key[0]=n+1+k;key[1]=-i;key[2]=0;key[3]=P[j.id].ply+2;info[0]=info[1]=0;
   if(!audit){
    char black[700],white[700];stones(&b,0,black);stones(&b,1,white);
    fprintf(out,"%d,%d,%d,%s,%s,,",i,-i,key[3],black,white);
    if(x.total)fprintf(out,"%d",x.total);
    fputs(",0,,\n",out);
   }
  }
  blockio(f,key,sizeof key,audit);blockio(f,&b,sizeof b,audit);blockio(f,info,sizeof info,audit);
  U seen[N]={0};
  for(int j=0;j<info[1];j++){
   Pair a;
   if(s.count)a=plan.e[s.first+j];
   else{
    int k=P[i].first+j;CHECK(J[k].id==i);
    a=(Pair){plan.count+k,J[k].w,E[k].choice,0,0};
    if(!audit)fprintf(out,"%s%s=%s:%d:0",j?" | ":"",coord[a.b],coord[a.w],a.child);
   }
   CHECK(a.w<N&&a.b<N&&a.w!=a.b&&free_at(&b,a.w)&&free_at(&b,a.b)&&!seen[a.w]++);
   U moves[]={a.w,a.b,a.t};blockio(f,moves,3,audit);blockio(f,&a.child,sizeof(int),audit);
  }
  if(i<plan.count&&P[i].num){
   for(int j=0;j<N;j++)CHECK(seen[j]==free_at(&b,j));
   if(!audit)fputc('\n',out);
  }
 }
 CHECK(fgetc(in)==EOF);done(in);if(audit)CHECK(fgetc(f)==EOF);else done(out);done(f);
}
static void review_line(FILE *f,int mode,int i,int k,Analysis a){
 Parent p=P[i];int t=to_game[i];char path[256],black[700],white[700];
 Board b=p.b;strcpy(path,paths[i]);
 int w=NONE,m=NONE;
 if(mode!=2){
  w=J[k].w;m=E[k].choice;
  put(&b,1,w);strcat(path," ");strcat(path,coord[rot[t][w]]);
  if(mode==1){put(&b,0,m);strcat(path," ");strcat(path,coord[rot[t][m]]);}
 }
 Board game=turn(&b,t);stones(&game,0,black);stones(&game,1,white);
 CHECK(a.move<N&&free_at(&b,a.move));
 int total=bound_of(a);
 fprintf(f,"%s,%s,%d,%d,",mode==2?"PARENT":mode==0?"AFTER_WHITE":"AFTER_BLACK",total>33?"OVER_33":a.mate<0?"WHITE_WIN":in33(a)?"WITHIN_33":"NO_MATE",i,p.raw);
 if(k>=0)fprintf(f,"%d",plan.count+k);
 fprintf(f,",%d,%c,%s,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d,%s,%s,%d,%s\n",
 a.ply,(a.ply&1)?'W':'B',path,black,white,w==NONE?"":coord[rot[t][w]],m==NONE?"":coord[rot[t][m]],coord[rot[t][a.move]],a.ev,total,a.limit,a.ms,
 p.rt,mode==2?worst[i]:E[k].total,t,w==NONE?"":coord[w],m==NONE?"":coord[m],p.rt&&p.rt<=33&&(openct[i]||latect[i]),p.rm==NONE?"":coord[rot[t][p.rm]]);
}
static void reports(void){
 FILE *pr=openfile(PLUS "_parents.csv","wb");
 FILE *detail=openfile(PLUS "_checks.csv","wb");
 FILE *review=openfile(PLUS "_rapfi_review.csv","wb");
 FILE *pend=openfile(PLUS "_pending.csv","wb");
 const char *head="position,status,parent_id,parent_source_index,child_id,ply,turn,game_path,game_black,game_white,game_added_white,game_added_black,game_rapfi_move,ev,rapfi_total,budget,ms,old_rapfi_total,extension_bound,stored_to_game,stored_added_white,stored_added_black,parent_33_discrepancy,old_game_white\n";
 fputs(head,review);fputs(head,pend);
 fputs("id,source_index,ply,fast_status,fast_bound,white_moves,strict_33,all_methods_33,over_33,unresolved,extension_bound,old_rapfi_total,old_rapfi_move,retest_budget,retest_ms,retest_ev,retest_move,stored_to_game,game_path\n",pr);
 fputs("id,parent_id,white,black,ply,reply_status,vct_move,vct_total,child_status,child_total,rapfi_move,rapfi_ev,rapfi_total,child_ev,child_rapfi_total,strict_33,method,total_bound,within_33\n",detail);
 int npending=0,nreview=0;
 for(int j=0;j<np;j++){
  int i=ranked[j];Parent p=P[i];Analysis a=Original[i];CHECK(a.limit);
  if(openct[i])worst[i]=0;
  fprintf(pr,"%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d,%s,%s,%d,%s\n",i,p.raw,p.ply,p.status,p.bound,p.num,strictok[i],good[i],latect[i],openct[i],worst[i],p.rt,p.rm==NONE?"":coord[p.rm],a.limit,a.ms,a.ev,coord[a.move],to_game[i],paths[i]);
  if((!p.rt||p.rt>33)&&!in33(a)){
   if(p.rt&&(!a.mate||bound_of(a)>p.rt)){
    a=(Analysis){p.ply,p.rt-p.ply,p.rm,0,p.limit,-1,""};
    sprintf(a.ev,"-M%d",a.mate);
   }
   review_line(review,2,i,-1,a);nreview++;
  }
 }
 for(int k=0;k<nj;k++){
  Job j=J[k];Extra x=E[k];int i=j.id,ply=P[i].ply+2;
  Analysis a=x.a[0],b=x.a[1];int ok=x.total&&x.total<=33;
  fprintf(detail,"%d,%d,%s,%s,%d,%s,%s,%d,%s,%d,%s,%s,%d,%s,%d,%d,%s,%d,%d\n",plan.count+k,i,coord[j.w],coord[x.choice],ply,reason[j.type],j.b==NONE?"":coord[j.b],j.d?ply-1+j.d:0,reason[x.type],x.child,a.limit?coord[a.move]:"",a.ev,bound_of(a),b.ev,bound_of(b),fastok(k)||childok(k),name_of[x.cls],x.total,ok);
  if(a.limit&&!in33(a)){review_line(review,0,i,k,a);nreview++;}
  if(b.limit&&!in33(b)){review_line(review,1,i,k,b);nreview++;}
  if(!ok){CHECK(b.limit);review_line(pend,1,i,k,b);npending++;}
 }
 done(detail);done(pr);done(review);done(pend);
 printf("Manual review: %d Rapfi positions; %d pending new leaves\n",nreview,npending);
}
