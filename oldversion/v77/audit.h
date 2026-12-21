/* Optional comparison only. The standalone proof check reads no CSV. */
static void compare77(void){
 static U pending[MAXID][N],legacy_limit[MAXID][N],strict[MAXID];
 char buf[4096];int prior=0;
 FILE *f=openfile(PREFIX "_old_gaps_pending.csv","r");CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  int i;char m[6];CHECK(sscanf(buf,"%d,%*[^,],%5[^,],",&i,m)==2&&i>=0&&i<MAXID);
  int w=pt77(m);CHECK(w<N&&!pending[i][w]);pending[i][w]=1;prior++;
 }
 done(f);
 f=openfile("map/wl_v74_excluded.csv","r");CHECK(fgets(buf,sizeof buf,f));
 FILE *out=openfile(V77 "_legacy.csv","wb");
 fputs("parent_id,original_path,white_stored,old_reason,discarded_white_total,v75_pending,reachable,proven_total,within_discarded_total,actual_parent_path,actual_white,actual_black\n",out);
 int count=0,reach=0,valid=0,historical=0,active=0,slow=0,old=0;
 while(fgets(buf,sizeof buf,f)){
  char *v[12]={buf};for(int j=1;j<12;j++){
   char *sep=strchr(v[j-1],',');CHECK(sep);*sep=0;v[j]=sep+1;
  }
  int i=atoi(v[0]),w=pt77(v[6]),d=0,cap=atoi(v[8]);
  CHECK(i>=0&&i<MAXID&&w<N);count++;
  State77 *s=state[i];char *white="",*black="";int prev=pending[i][w];old+=prev;
  if(s){
   if(cap>0&&cap<=s->limit)legacy_limit[i][w]=cap;
   int j=0;while(j<s->used&&s->edge[j].w!=w)j++;
   CHECK(j<s->used);Answer a=s->edge[j];d=edgevalue(s,a);
   int t=inv[report77[i].frame];white=coord[rot[t][w]];
   if(a.b<N)black=coord[rot[t][a.b]];
   reach++;valid+=!!d;active+=prev;historical+=prev&&d;
   slow+=cap>0&&d>cap;
  }
  fprintf(out,"%d,%s,%s,%s,%d,%d,%d,%d,%s,%s,%s,%s\n",i,v[2],v[6],v[10],cap,prev,!!s,d,!d||cap<=0?"":d<=cap?"1":"0",report77[i].path,white,black);
 }
 done(f);done(out);CHECK(prior==old);
 /* Sensitivity to discarded white totals. Recompute every ancestor. */
 int closed=0,stopped=0;
 for(int depth=31;depth>0;depth-=2)for(int i=0;i<MAXID;i++)if(state[i]&&state[i]->depth==depth){
  State77 *s=state[i];int complete=1,worst=0;
  for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];int bound=a.type==CHILD?strict[a.ref]:edgevalue(s,a);
   int cap=legacy_limit[i][a.w];
   if(cap&&bound>cap){bound=0;stopped++;}
   if(!bound)complete=0;
   else if(bound>worst)worst=bound;
  }
  if(complete){strict[i]=worst;closed++;}
 }
 FILE *limits=openfile(V77 "_strict_summary.txt","wb");
 fprintf(limits,"additional_check=discarded_white_totals\nclosed_groups=%d\nblocked_edges=%d\nproof_root_ok=%d\n",closed,stopped,!!strict[0]);done(limits);
 printf("prior exclusions=%d reachable=%d proved=%d above discarded total=%d old pending=%d reachable=%d proved=%d\n",count,reach,valid,slow,prior,active,historical);
}
