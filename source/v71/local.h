/* A quiet black reply may start a strict attack at the next leaf.
   Use other responses in this parent as suggestions only. Always replay. */
static int picks[MAXP][8];
static volatile LONG localok;
static unsigned __stdcall suggest(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=q->quick=1;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=nj)break;
  if(fastok(k))continue;
  Job j=J[k];int i=j.id,ply=row[i].ply+2;
  Board b=after_white(j);
  int first=choose(k);
  for(int a=-1;a<8;a++){
   int m=a<0?first:picks[i][a];if(m==NONE){if(a<0)continue;break;}
   if((a>=0&&first==m)||!free_at(&b,m))continue;
   Board c=b;put(&c,0,m);
   Result r=evaluate_leaf(q,&c,ply,vcf_limit,vct_limit);
   if(won(r)&&ply+r.depth<=33){
    reuse[k]=m+1;InterlockedIncrement(&localok);break;
   }
  }
 }
 free(q->tr.v);free(q);return 0;
}
static void alternatives(void){
 for(int n=0;n<np;n++){
  int i=ids[n],score[N]={0},lo=start[i]-1;
  for(int k=lo;k<lo+N-row[i].ply;k++){
   Analysis a=E[k].a[0];
   if(a.limit)score[a.move]+=in33(a)?500:100;
   if(fastok(k))score[J[k].b]++;
  }
  /* Geometry breaks ties and offers alternatives at unsampled parents. */
  for(int u=0;u<N;u++)if(free_at(&row[i].b,u)){
   int v=0;
   for(int k=0;k<degree[u];k++){
    int nblack=0,nwhite=0;
    for(int l=0;l<5;l++){
     int m=line5[around[u][k]].cell[l];
     nblack+=has(&row[i].b,0,m);nwhite+=has(&row[i].b,1,m);
    }
    if(!nwhite)v+=nblack*nblack;
    if(!nblack)v+=nwhite;
   }
   score[u]=score[u]*1000+v;
  }
  for(int j=0;j<8;j++){
   int best=NONE;
   for(int u=0;u<N;u++)if(score[u]&&(best==NONE||score[u]>score[best]))best=u;
   picks[i][j]=best;if(best<N)score[best]=0;
  }
 }
 pool(14,suggest);
 FILE *f=openfile(PLUS "_local.tmp","wb");CHECK(fwrite(reuse,sizeof(int),nj,f)==(size_t)nj);done(f);
 int left=0,missing=0;
 for(int k=0;k<nj;k++)if(!fastok(k)&&!reuse[k]){
  left++;if(!E[k].a[0].limit)missing++;
 }
 printf("Explicit verified responses %ld; remaining %d including %d missing engine responses\n",localok,left,missing);
}
static void load_local(void){
 FILE *f=fopen(PLUS "_local.tmp","rb");
 if(!f){
  f=fopen(PLUS "_quiet.csv","r");if(!f)return;
  char line[256];CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   int id,parent,w,m;
   CHECK(sscanf(line,"%d,%d,%d,%d",&id,&parent,&w,&m)==4);
   int k=id-nodes;CHECK(k>=0&&k<nj&&J[k].id==parent&&J[k].w==w&&m>=0&&m<N&&!reuse[k]);
   Board b=after_white(J[k]);CHECK(free_at(&b,m));reuse[k]=m+1;
  }
  done(f);return;
 }
 CHECK(fread(reuse,sizeof(int),nj,f)==(size_t)nj&&fgetc(f)==EOF);done(f);
 for(int k=0;k<nj;k++)if(reuse[k]){
  Board b=after_white(J[k]);CHECK(reuse[k]>0&&reuse[k]<=N&&free_at(&b,reuse[k]-1));
 }
}
static void save_local(void){
 FILE *f=openfile(PLUS "_quiet.csv","wb");fputs("child_id,parent_id,white0,black0\n",f);
 for(int k=0;k<nj;k++)if(reuse[k])fprintf(f,"%d,%d,%d,%d\n",nodes+k,J[k].id,J[k].w,reuse[k]-1);
 done(f);
}
