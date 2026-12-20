/* Lossless supplement. New IDs follow the existing nodes, in parent and
   row-major white move order. No frame change on these two plies. */
static int coord_index(const char *a){
 for(int i=0;i<N;i++)if(!strcmp(a,coord[i]))return i;
 return NONE;
}
static U selected[MAXE];
static void makebook(void){
 FILE *f=openfile(PLUS ".csv","wb");
 fputs("parent_id,first_child_id,legal_white,default_black,default_hits,exceptions_white_black\n",f);
 int hits=0;
 for(int n=0;n<np;n++){
  int i=ids[n],lo=start[i]-1,num=N-row[i].ply,hist[N]={0},best=0;
  for(int k=lo;k<lo+num;k++){
   int m=choose(k);Board b=after_white(J[k]);
   CHECK(m>=0&&m<N&&free_at(&b,m));hist[m]++;
  }
  for(int u=1;u<N;u++)if(hist[u]>hist[best])best=u;
  hits+=hist[best];
  fprintf(f,"%d,%d,%d,%s,%d,",i,nodes+lo,num,coord[best],hist[best]);
  int count=0;
  for(int k=lo;k<lo+num;k++){
   int m=choose(k);
   if(m!=best)fprintf(f,"%s%s=%s",count++?" ":"",coord[J[k].w],coord[m]);
  }
  fputc('\n',f);
 }
 done(f);
 printf("defaults %d, exceptions %d\n",hits,nj-hits);
}
static void readmoves(int compare){
 char buf[4096];FILE *f=openfile(PLUS ".csv","r");CHECK(fgets(buf,sizeof buf,f));
 int k=0;
 for(int n=0;n<np;n++){
  int i,first,size,hits,off=0,map[N];char name[5];
  CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%4[^,],%d,%n",&i,&first,&size,name,&hits,&off)==5&&off>0);
  CHECK(i==ids[n]&&first==nodes+k&&size==N-row[i].ply);
  int m=coord_index(name);CHECK(m<N);for(int u=0;u<N;u++)map[u]=m;
  for(char *a=strtok(buf+off," \r\n");a;a=strtok(NULL," \r\n")){
   char *p=strchr(a,'=');CHECK(p);*p++=0;
   int w=coord_index(a),b=coord_index(p);
   CHECK(w<N&&b<N&&map[w]==m&&b!=m&&free_at(&row[i].b,w));map[w]=b;
  }
  int used=0;
  for(int w=0;w<N;w++)if(free_at(&row[i].b,w)){
   CHECK(k<nj&&J[k].id==i&&J[k].w==w);
   Board b=after_white(J[k]);put(&b,0,map[w]);selected[k]=map[w];
   if(compare)CHECK(map[w]==choose(k));
   used+=map[w]==m;k++;
  }
  CHECK(used==hits);
 }
 CHECK(k==nj&&fgetc(f)==EOF);done(f);
}
static int game_path(int i,char *out){
 int steps[40],len=0,t=0;
 while(i){CHECK(len<40);steps[len++]=i;i=row[i].parent;}
 strcpy(out,"h8");
 while(len){
  Row r=row[steps[--len]];
  sprintf(out+strlen(out)," %s %s",coord[rot[t][r.w]],coord[rot[t][r.m]]);
  t=compose[t][inv[r.frame]];
 }
 return t;
}
static void addpair(char *path,int t,int w,int m){
 sprintf(path+strlen(path)," %s %s",coord[rot[t][w]],coord[rot[t][m]]);
}
static void stones(Board b,int c,char *a){
 *a=0;for(int x=0;x<N;x++)if(has(&b,c,x))strcat(a,coord[x]);
}
static void pathinfo(FILE *f,int id){
 char path[256],black[400],white[400];Board b;int t;
 if(id<nodes){b=row[id].b;t=game_path(id,path);}
 else{
  int k=id-nodes;Job j=J[k];b=after_white(j);put(&b,0,selected[k]);
  t=game_path(j.id,path);addpair(path,t,j.w,selected[k]);
 }
 b=turn(&b,t);stones(b,0,black);stones(b,1,white);
 fprintf(f,",%s,%s,%s\n",path,black,white);
}
typedef struct {Result r;long long ticks;} Measure;
static Measure *results;
static LARGE_INTEGER freq;
static int evaluable(int i){return i>=nodes||(!row[i].n&&!start[i]);}
static int plyof(int i){return i<nodes?row[i].ply:row[J[i-nodes].id].ply+2;}
static unsigned __stdcall timed(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=q->quick=1;
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=nodes+nj)break;
  if(!evaluable(i))continue;
  Board b;
  if(i<nodes)b=i<base?turn(&row[i].b,row[i].view):row[i].b;
  else{b=after_white(J[i-nodes]);put(&b,0,selected[i-nodes]);}
  int ply=plyof(i);
  LARGE_INTEGER t1,t2;QueryPerformanceCounter(&t1);
  Result r=evaluate_leaf(q,&b,ply,vcf_limit,vct_limit);
  QueryPerformanceCounter(&t2);
  results[i]=(Measure){r,t2.QuadPart-t1.QuadPart};
 }
 free(q->tr.v);free(q);return 0;
}
typedef struct {int count,h[7],within,late,slow,heavy;Q calls;long long ticks;} Totals;
static int final33(int i){
 Result r=results[i].r;return won(r)&&r.depth+plyof(i)<=33;
}
static void record_total(Totals *p,int i){
 Measure m=results[i];Result r=m.r;CHECK(r.status>0&&r.status<=CAPPED);
 if(!p->count||m.ticks>results[p->slow].ticks)p->slow=i;
 if(!p->count||r.work>results[p->heavy].r.work)p->heavy=i;
 p->count++;p->h[r.status]++;p->within+=final33(i);p->late+=won(r)&&!final33(i);
 p->ticks+=m.ticks;p->calls+=r.work;
}
static double ms(long long t){return 1000.0*t/freq.QuadPart;}
static double cpu(void){
 FILETIME a,b,c,d;ULARGE_INTEGER k,u;CHECK(GetProcessTimes(GetCurrentProcess(),&a,&b,&c,&d));
 k.HighPart=c.dwHighDateTime;k.LowPart=c.dwLowDateTime;
 u.HighPart=d.dwHighDateTime;u.LowPart=d.dwLowDateTime;return (k.QuadPart+u.QuadPart)*1e-7;
}
static void binary(int writing);
static void verify(double begin){
 readmoves(0);binary(0);CHECK(QueryPerformanceFrequency(&freq));
 results=calloc(nodes+nj,sizeof *results);CHECK(results);threads=14;
 double load=seconds()-begin,ct=cpu(),a=seconds();pool(threads,timed);
 double sec=seconds()-a,cpusec=cpu()-ct;
 printf("scan %.3fs CPU %.3fs\n",sec,cpusec);
 Totals stats[3]={0};int worst=0;
 FILE *f=openfile(PLUS "_vct71.csv","wb"),*p=openfile(PLUS "_vct71_pending.csv","wb");
 setvbuf(f,NULL,_IOFBF,1<<20);setvbuf(p,NULL,_IOFBF,1<<20);
 fputs("id,ply,status,total_bound,within_33,black_calls,us\n",f);
 fputs("id,parent_id,white,black,ply,status,total_bound,black_calls,us,game_path,game_black,game_white\n",p);
 for(int i=0;i<nodes+nj;i++)if(evaluable(i)){
  Measure m=results[i];Result r=m.r;int ply=plyof(i),total=won(r)?ply+r.depth:0;
  record_total(stats,i);record_total(stats+1+(i>=nodes),i);
  fprintf(f,"%d,%d,%s,%d,%d,%u,%.2f\n",i,ply,reason[r.status],total,final33(i),r.work,1000*ms(m.ticks));
  if(!final33(i)){
   fprintf(p,"%d,",i);
   if(i>=nodes){Job j=J[i-nodes];fprintf(p,"%d,%s,%s",j.id,coord[j.w],coord[selected[i-nodes]]);}
   else fputs(",,",p);
   fprintf(p,",%d,%s,%d,%u,%.2f",ply,reason[r.status],total,r.work,1000*ms(m.ticks));pathinfo(p,i);
  }
 }
 done(f);done(p);CHECK(stats[0].count==leaves-np+nj);
 double output=seconds()-begin;
 FILE *s=openfile(PLUS "_vct71_summary.csv","wb");
 fputs("scope,leaves,five,vcf,vct,unknown,limit,refuted,over33,within33,pending,black_calls,mean_calls,max_calls,max_calls_id,sum_ms,mean_ms,max_ms,slow_id,slow_status,slow_calls,scan_s,cpu_s,load_s,all_s,threads\n",s);
 for(int z=0;z<3;z++){
  Totals t=stats[z];Measure slow=results[t.slow];
  char buf[600];
  int len=snprintf(buf,sizeof buf,"%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.0f,%.3f,%u,%d,%.3f,%.6f,%.6f,%d,%s,%u",z==0?"all":z==1?"original":"added",t.count,t.h[FIVE],t.h[FORCE],t.h[THREAT],t.h[UNKNOWN],t.h[CAPPED],t.h[REFUTED],t.late,t.within,t.count-t.within,(double)t.calls,(double)t.calls/t.count,results[t.heavy].r.work,t.heavy,ms(t.ticks),ms(t.ticks)/t.count,ms(slow.ticks),t.slow,reason[slow.r.status],slow.r.work);
  CHECK(len>0&&len<600);puts(buf);fputs(buf,s);
  if(!z)fprintf(s,",%.6f,%.6f,%.6f,%.6f,%d\n",sec,cpusec,load,output,threads);
  else fputs(",,,,,\n",s);
 }
 done(s);worst=stats[0].slow;printf("Slowest leaf %d",worst);pathinfo(stdout,worst);
}
/* Independent reference only. Never read these verdicts in the VCT pass. */
static const char *label(Analysis a){
 if(!a.limit)return "NOT_CHECKED";
 if(a.mate<0)return "WHITE_WIN";
 if(!a.mate)return "NO_MATE";
 return in33(a)?"WITHIN_33":"OVER_33";
}
static void rapfi_reports(void){
 FILE *full=openfile(PLUS "_rapfi_parents.csv","wb");
 FILE *pending=openfile(PLUS "_rapfi_pending.csv","wb");
 FILE *extra=openfile(PLUS "_rapfi_added_pending.csv","wb");
 FILE *events=openfile(PLUS "_rapfi_added.csv","wb");
 char buf[2048];
 const char *parent="id,previous_parent_id,ply,ev,rapfi_total,status,stored_white,game_white,budget,elapsed_ms,prior_bound,prior_within_33,game_path,game_black,game_white_stones\n";
 fputs(parent,full);fputs(parent,pending);
 const char *columns="child_id,parent_id,white,black,ply,after_white_ev,after_white_move,after_white_total,after_black_ev,after_black_total,best_total,status";
 fprintf(extra,"%s,game_path,game_black,game_white\n",columns);fprintf(events,"%s\n",columns);
 FILE *prev=openfile(BOOK "_checks.csv","r");CHECK(fgets(buf,sizeof buf,prev));
 int count=0,unknown=0,over=0,prev33=0;
 for(int i=base;i<nodes;i++){
  CHECK(fgets(buf,sizeof buf,prev)&&atoi(buf)==i);
  if(!start[i])continue;
  int old=0,valid=0,field=0;
  for(char *v=buf;*v;v++)if(*v==','){field++;if(field==17)old=atoi(v+1);if(field==18)valid=atoi(v+1);}
  CHECK(field==18&&valid==(old>0&&old<=33));Analysis a=Original[i];CHECK(a.limit);
  count++;if(!a.mate)unknown++;if(bound_of(a)>33)over++;
  if(!in33(a)&&valid)prev33++;
  char path[300];int frame=game_path(i,path);
  for(int j=0;j<2;j++){
   if(j&&in33(a))continue;
   FILE *f=j?pending:full;
   fprintf(f,"%d,%d,%d,%s,%d,%s,%s,%s,%d,%d,%d,%d",i,row[i].parent,a.ply,a.ev,bound_of(a),label(a),coord[a.move],coord[rot[frame][a.move]],a.limit,a.ms,old,valid);
   pathinfo(f,i);
  }
 }
 CHECK(count==np&&fgetc(prev)==EOF);done(prev);done(full);done(pending);
 printf("Rapfi parents %d, over=%d no mate=%d prior33 among misses=%d\n",count,over,unknown,prev33);
 int checked=0,unrated=0,late=0;
 for(int k=0;k<nj;k++){
  if((fastok(k)||reuse[k])&&!E[k].a[1].limit)continue;
  Job j=J[k];Analysis a=E[k].a[0],b=E[k].a[1];CHECK(a.limit||b.limit);
  int m=selected[k],total=a.move==m?bound_of(a):0;
  if(bound_of(b)&&(!total||bound_of(b)<total))total=bound_of(b);
  checked++;if(!total)unrated++;if(total>33)late++;
  for(int v=0;v<2;v++){
   if(v&&total&&total<=33)continue;
   FILE *f=v?extra:events;
   fprintf(f,"%d,%d,%s,%s,%d,%s,%s,%d,%s,%d,%d,%s",nodes+k,j.id,coord[j.w],coord[m],row[j.id].ply+2,a.ev,a.limit?coord[a.move]:"",bound_of(a),b.ev,bound_of(b),total,total>33?"OVER_33":total?"WITHIN_33":b.mate<0?"WHITE_WIN":"NO_MATE");
   if(v)pathinfo(f,nodes+k);else fputc('\n',f);
  }
 }
 done(extra);done(events);printf("Rapfi assisted replies %d, over=%d no mate=%d\n",checked,late,unrated);
}
static void binary(int writing){
 FILE *f=openfile(PLUS ".tree",writing?"wb":"rb");
 int hd[5]={0x7101,nodes,arcs,np,nj},got[5];
 if(writing)CHECK(fwrite(hd,sizeof hd,1,f)==1);
 else CHECK(fread(got,sizeof got,1,f)==1&&!memcmp(hd,got,sizeof hd));
 for(int n=0;n<np;n++){
  int i=ids[n],lo=start[i]-1,num=N-row[i].ply;
  int rec[3]={i,nodes+lo,num};U buf[N];
  if(writing){
   CHECK(fwrite(rec,sizeof rec,1,f)==1&&fwrite(&row[i].b,sizeof(Board),1,f)==1);
   CHECK(fwrite(selected+lo,1,num,f)==(size_t)num);
  }else{
   Board b;CHECK(fread(got,sizeof rec,1,f)==1&&!memcmp(rec,got,sizeof rec));
   CHECK(fread(&b,sizeof b,1,f)==1&&same(&b,&row[i].b));
   CHECK(fread(buf,1,num,f)==(size_t)num&&!memcmp(buf,selected+lo,num));
  }
 }
 if(!writing)CHECK(fgetc(f)==EOF);
 done(f);
}
