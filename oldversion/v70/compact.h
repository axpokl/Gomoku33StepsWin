/* A lossless optional supplement to the original SAME book. Reconstruct
   every white move and child board before accepting the compact table. */
#define RULES BOOK "_defaults.csv"
static int prior[1500000];
static int pt(const char *s){
 for(int i=0;i<N;i++)if(!strcmp(s,coord[i]))return i;
 return NONE;
}
static int board_order(const void *x,const void *y){return memcmp(x,y,sizeof(Board));}
static void unique_count(int symmetry){
 Board *v=malloc((nodes-base)*sizeof(Board));CHECK(v);
 for(int i=base;i<nodes;i++){
  Board best=row[i].b;
  if(symmetry)for(int t=1;t<8;t++){
   Board b=turn(&row[i].b,t);if(board_order(&b,&best)<0)best=b;
  }
  v[i-base]=best;
 }
 qsort(v,nodes-base,sizeof(Board),board_order);
 int distinct=1;
 for(int i=1;i<nodes-base;i++)distinct+=!same(v+i,v+i-1);
 printf("%s distinct=%d duplicates=%d\n",symmetry?"D4":"exact",distinct,nodes-base-distinct);
 free(v);
}
static void compact(void){
 unique_count(0);unique_count(1);
 FILE *f=openfile(ROOT "_vct68.csv","r");char line[16384];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  int id,raw,ply,pass,ok,total;
  CHECK(sscanf(line,"%d,%d,%d,B,%d,%*[^,],%*d,%d,%d",&id,&raw,&ply,&pass,&total,&ok)==6);
  CHECK(id>=0&&id<base&&row[id].ply==ply&&row[id].raw==raw&&ok==(pass&&total<=33));
  prior[id]=ok;
 }
 done(f);
 f=openfile(RULES,"wb");
 fputs("parent_id,first_child_id,legal_white,default_black,default_hits,parent_v68_33,exceptions_white_black\n",f);
 int num=0,skip=0,skipchildren=0,skiphits=0,hits=0,groups=0,over90=0;
 for(int i=0;i<base;i++){
  Row s=row[i];if(!s.n||arc[s.first].id<base)continue;
  int freq[N]={0},m=0;
  for(int j=0;j<s.n;j++)if(++freq[arc[s.first+j].m]==1)groups++;
  for(int j=1;j<N;j++)if(freq[j]>freq[m])m=j;
  hits+=freq[m];over90+=freq[m]*10>=9*s.n;
  if(prior[i]){skip++;skipchildren+=s.n;skiphits+=freq[m];}
  fprintf(f,"%d,%d,%d,%s,%d,%d,",i,arc[s.first].id,s.n,coord[m],freq[m],prior[i]);
  int ex=0;
  for(int j=0;j<s.n;j++){
   Edge70 e=arc[s.first+j];if(e.m!=m)fprintf(f,"%s%s=%s",ex++?" ":"",coord[e.w],coord[e.m]);
  }
  fputc('\n',f);num++;
 }
 CHECK(num==extended);done(f);
 printf("parents=%d groups=%d default hits=%d exceptions=%d >=90pct=%d\n",num,groups,hits,nodes-base-hits,over90);
 printf("directly proven parents=%d children=%d residual parents=%d children=%d hits=%d exceptions=%d\n",
 skip,skipchildren,num-skip,nodes-base-skipchildren,hits-skiphits,nodes-base-skipchildren-hits+skiphits);
 f=openfile(RULES,"r");CHECK(fgets(line,sizeof line,f));int next=base,lines=0;
 while(fgets(line,sizeof line,f)){
  int i,start,count,used,direct,off=0;char name[5];
  CHECK(sscanf(line,"%d,%d,%d,%4[^,],%d,%d,%n",&i,&start,&count,name,&used,&direct,&off)==6);
  int m=pt(name);CHECK(m<N&&i>=0&&i<base&&start==next&&count==row[i].n&&prior[i]==direct);
  int reply[N];for(int w=0;w<N;w++)reply[w]=m;
  for(char *a=strtok(line+off," \r\n");a;a=strtok(NULL," \r\n")){
   char *split=strchr(a,'=');CHECK(split);*split++=0;
   int w=pt(a),b=pt(split);CHECK(w<N&&b<N&&reply[w]==m&&b!=m&&free_at(&row[i].b,w));reply[w]=b;
  }
  int h=0;
  for(int w=0;w<N;w++)if(free_at(&row[i].b,w)){
   Board b=row[i].b;put(&b,1,w);put(&b,0,reply[w]);h+=reply[w]==m;
   CHECK(next<nodes&&row[next].parent==i&&row[next].w==w&&row[next].m==reply[w]&&same(&b,&row[next].b));next++;
  }
  CHECK(h==used&&next==start+count);lines++;
 }
 CHECK(next==nodes&&lines==extended);done(f);
 printf("PASS: reconstructed %d child IDs, white moves, black replies and boards\n",next-base);
}
