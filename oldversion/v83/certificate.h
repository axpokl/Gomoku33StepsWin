/* Encode only search certificates for the original positions.
   No inferred, imported or AI-rated position is accepted. */
#define EVIDENCE83 OUT83 "vct.proof"
typedef struct {int target,budget,total,mode;} Bound83;
static Bound83 chosen83[COUNT83];
static void put83(FILE *f,int n){CHECK(n>=0&&n<256&&fputc(n,f)==n);}
static int get83(FILE *f){int a=fgetc(f);CHECK(a!=EOF);return a;}
static void encode83(FILE *f,Trace *t,int k){
 int count=0;for(int m=k;m;m=t->v[m].next)count++;
 put83(f,count);
 for(;k;k=t->v[k].next){
  Step w=t->v[k];CHECK(w.child);Step b=t->v[w.child];CHECK(!b.next&&b.move<N);
  put83(f,w.move);put83(f,b.move);encode83(f,t,b.child);
 }
}
static int decode83(FILE *f,Trace *t,int left,int isroot){
 int count=get83(f),head=0;U seen[256]={0};
 CHECK(count<=N+1&&(!count||left>=2));
 while(count--){
  int w=get83(f),b=get83(f);
  CHECK((w<N||(isroot&&w==NONE))&&!seen[w]&&b<N);seen[w]=1;
  int child=decode83(f,t,left-2,0),sub=link_step(t,b,child,0);
  head=link_step(t,w,sub,head);
 }
 return head;
}
static int cert83(int readback){
 char line[4096],*r[24];int count=0,capok=0;
 FILE *data=openfile(OUT83 "vct.csv","r");CHECK(fgets(line,sizeof line,data));
 while(fgets(line,sizeof line,data)){
  CHECK(fields76(line,r)==13);int id=number76(r[0],COUNT83-1);
  Row83 *u=rows83+id;CHECK(!strcmp(u->stones,r[3])&&u->ply==atoi(r[1])&&u->cap==atoi(r[2]));
  int d=number76(r[7],33);if(!d)continue;
  CHECK(d>u->ply&&d%2&&d<=atoi(r[4])&&(!strcmp(r[6],"VCF")||!strcmp(r[6],"VCT")));
  Bound83 *a=chosen83+id;
  if(!a->total||d<a->total)*a=(Bound83){atoi(r[4]),atoi(r[5]),d,!strcmp(r[6],"VCT")};
 }
 done(data);vcf_limit=5000;Search *q=workspace();
 FILE *f=openfile(EVIDENCE83,readback?"rb":"wb");
 const char *magic="V83VCT01";
 for(int i=0;i<8;i++){if(readback){CHECK(get83(f)==magic[i]);}else put83(f,magic[i]);}
 for(int i=0;i<COUNT83;i++){
  Row83 *u=rows83+i;Bound83 a=chosen83[i];
  if(readback){CHECK(get83(f)==a.total);}else put83(f,a.total);
  if(!a.total)continue;
  if(readback){
   CHECK(get83(f)==a.mode);q->tr.n=q->tr.last=0;
   q->tr.last=decode83(f,&q->tr,a.total-u->ply,1);
   CHECK(replay_win(&q->tr,&u->b,1,a.mode,a.total-u->ply));
  }else{
   int d=prove(q,&u->b,u->ply,a.target,a.budget,NULL);
   CHECK(d==a.total&&q->vct==a.mode);
   put83(f,a.mode);encode83(f,&q->tr,q->tr.last);
  }
  count++;capok+=a.total<=u->cap;
 }
 if(readback){CHECK(fgetc(f)==EOF&&!ferror(f));}
 done(f);release(q);printf("%s replay: 33=%d cap=%d total=%d\n",readback?"verified":"generated",count,capok,COUNT83);return 0;
}
