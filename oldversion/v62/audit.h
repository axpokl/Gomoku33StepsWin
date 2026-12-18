/* Re-read CSV exports separately. Check every state, pair, white point,
   default group, primary path and search input against the loaded trees. */
#include <stdarg.h>
static FILE *table(const char *name,const char *suffix){
 char buf[1024];snprintf(buf,sizeof buf,"%s%s.csv",name,suffix);FILE *f=openfile(buf,"rb");
 CHECK(fgets(buf,sizeof buf,f));return f;
}
static void expect(FILE *f,const char *fmt,...){
 char got[2048],want[2048];va_list ap;va_start(ap,fmt);int n=vsnprintf(want,sizeof want,fmt,ap);va_end(ap);
 CHECK(n>=0&&n<(int)sizeof want&&fgets(got,sizeof got,f));
 if(strcmp(got,want)){fprintf(stderr,"found %s expected %s",got,want);exit(2);}
}
static void eof_check(FILE *f){CHECK(fgetc(f)==EOF);done(f);}
static void audit_csv(Graph *g,const char *name,int root){
 FILE *nodes=table(name,""),*edges=table(name,"_edges"),*jobs=table(name,"_frontier");
 FILE *rules=g==&pack?table(name,"_rules"):NULL;
 for(int i=0;i<g->ns;i++){
  State *s=g->s+i;
  char list[3][800]={{0}};int count[3]={0},responses[N]={0};
  for(int m=0;m<N;m++){
   Edge *e=at(g,s,m);
   if(e){responses[reply(s,*e)]++;continue;}
   if(s->win&&free_at(&s->board,m))continue;
   int k=has(&s->board,0,m)?0:has(&s->board,1,m)?1:2;
   strcat(list[k],coord[m]);count[k]++;
  }
  CHECK(count[0]+count[1]==s->ply&&count[0]==count[1]+1);
  expect(nodes,"%d,%d,%d,%d,%d,%s,%s,%d,%d,%s,%d\n",i,i==root,s->ply,s->row,s->total,list[0],list[1],s->win,s->n,co(s->def),count[2]);
  if(count[2])expect(jobs,"%d,%d,%d,%s\n",i,s->ply,32-s->ply,list[2]);
  for(int j=0;j<s->n;j++){
   Edge e=g->e[s->first+j];expect(edges,"%d,%s,%s,%d,%d,%d\n",i,co(e.w),e.b==NONE?"*":co(e.b),e.child,e.t,e.estimate);
  }
  if(rules)for(int m=0;m<N;m++)if(responses[m]){
   char cells[800]="";
   for(int w=0;w<N;w++){Edge *e=at(g,s,w);if(e&&reply(s,*e)==m)strcat(cells,coord[w]);}
   expect(rules,"%d,%s,%s,%d,%s\n",i,s->def==m?"default":"exception",coord[m],responses[m],cells);
  }
 }eof_check(nodes);eof_check(edges);eof_check(jobs);if(rules)eof_check(rules);
}
static int audit_outputs(void){
 int root=verify(0);audit_csv(&base,BASE,0);audit_csv(&pack,PACK,root);
 FILE *paths_in=table(BASE,"_paths"),*map=table(PACK,"_map"),*moves=table(PACK,"_search_moves"),*ps=table(PACK,"_search"),*bs=table(BASE,"_search");
 char buf[1024],state[32];int solved=0,unknown=0,limited=0,failed=0,won=0;
 result=calloc(pack.ns,sizeof *result);CHECK(result);
 for(int i=0;i<pack.ns;i++){
  State *s=pack.s+i;Result *r=result+i;
  for(int w=0;w<N&&!s->win;w++)if(free_at(&s->board,w)&&!at(&pack,s,w)){
   CHECK(fgets(buf,sizeof buf,moves));int p,d;char white[8],black[8],method[32];
   if(strstr(buf,",,")){
    CHECK(sscanf(buf,"%d,%7[^,],,%31[^,],%d",&p,white,method,&d)==4&&d==0);
    int k=!strcmp(method,"UNKNOWN")?UNKNOWN:!strcmp(method,"LIMIT")?LIMIT:!strcmp(method,"REFUTED")?FAIL:-1;
    CHECK(k>=0);r->count[k]++;
   }else{
    CHECK(sscanf(buf,"%d,%7[^,],%7[^,],%31[^,],%d",&p,white,black,method,&d)==5);
    CHECK(!strcmp(method,"VCF")||!strcmp(method,"VCT"));
    int m=0;while(m<N&&strcmp(coord[m],black))m++;
    CHECK(m<N&&m!=w&&free_at(&s->board,m)&&d>=1&&(d&1)&&s->ply+1+d<=33);
    CHECK(!five(&s->board,1,w));if(d==1)CHECK(five(&s->board,0,m));
    r->count[WIN]++;if(r->depth<1+d)r->depth=1+d;
   }CHECK(p==i&&!strcmp(white,coord[w]));
  }
  r->status=r->count[FAIL]?FAIL:r->count[UNKNOWN]+r->count[LIMIT]?UNKNOWN:WIN;
  for(int j=0;j<s->n;j++){
   int c=pack.e[s->first+j].child;CHECK(c<i);
   if(result[c].status==FAIL)r->status=FAIL;
   if(result[c].status!=WIN&&r->status==WIN)r->status=UNKNOWN;
   if(result[c].depth+2>r->depth)r->depth=result[c].depth+2;
  }
  int id,ply,total,n,u,l,f;
  CHECK(fgets(buf,sizeof buf,ps)&&sscanf(buf,"%d,%d,%31[^,],%d,%d,%d,%d,%d,",&id,&ply,state,&total,&n,&u,&l,&f)==8);
  CHECK(id==i&&ply==s->ply&&!strcmp(state,status_name[r->status])&&total==(r->status==WIN?ply+r->depth:0)&&total<=33);
  CHECK(n==r->count[WIN]&&u==r->count[UNKNOWN]&&l==r->count[LIMIT]&&f==r->count[FAIL]);
 }
 for(int i=0;i<base.ns;i++){
  int p,t,id;CHECK(fgets(buf,sizeof buf,map)&&sscanf(buf,"%d,%d,%d",&id,&p,&t)==3&&id==i&&p>=0&&p<pack.ns&&t>=0&&t<8);
  Board b=turn(&base.s[i].board,t);CHECK(same(&b,&pack.s[p].board));
  Result *r=result+p;solved+=r->count[WIN];unknown+=r->count[UNKNOWN];limited+=r->count[LIMIT];failed+=r->count[FAIL];
  won+=wleaf_node(base.s+i)&&r->status==WIN;
  expect(bs,"%d,%d,%s,%d,%d\n",i,p,status_name[r->status],r->status==WIN?base.s[i].ply+r->depth:0,wleaf_node(base.s+i));
  CHECK(fgets(buf,sizeof buf,paths_in));char *q=strtok(buf,", ");CHECK(q&&atoi(q)==i);
  int j=0;q=strtok(NULL," \r\n");CHECK(q&&!strcmp(q,"h8"));
  while((q=strtok(NULL," \r\n"))){
   int w=0;while(w<N&&strcmp(coord[w],q))w++;
   Edge *e=at(&base,base.s+j,w);q=strtok(NULL," \r\n");CHECK(e&&q&&!strcmp(coord[e->b],q));j=e->child;
  }CHECK(j==i);
 }
 eof_check(paths_in);eof_check(map);eof_check(moves);eof_check(ps);eof_check(bs);
 CHECK(solved+unknown+limited+failed==tasks);
 printf("CSV/TREE consistency PASS. Base leaves %d/%d. Solved=%d unknown=%d limit=%d refuted=%d root=%s\n",won,leaves,solved,unknown,limited,failed,status_name[result[root].status]);
 return 0;
}

