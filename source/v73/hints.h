static void use_engine(void){
 FILE *f=openfile(BASE "_engine.csv","r");char line[256],ev[24];CHECK(fgets(line,sizeof line,f));
 int id,w,m,ply,c,d,ok,used=0,resolved=0;
 Search *q=workspace();
 while(fgets(line,sizeof line,f)){
  CHECK(sscanf(line,"%d,%d,%d,%d,%d,%23[^,],%d,%d",&id,&w,&m,&ply,&c,ev,&d,&ok)==8);
  CHECK(id>=0&&id<plan.count&&m>=0&&m<N&&w>=0&&(w==NONE||w<N));
  Origin *p=orig+id;CHECK(p->num&&p->cap==c&&p->ply+(w!=NONE)==ply&&ok==(d>0&&d<=c));
  if(d){CHECK(ev[0]==(w==NONE?'-':'+')&&ev[1]=='M'&&atoi(ev+2)>0&&ply+atoi(ev+2)==d&&(d&1));}
  if(w==NONE){if(d&&(!p->reported||p->reported>d))p->reported=d;continue;}
  int k=p->first;while(k<p->first+p->num&&a1[k].w!=w)k++;
  CHECK(k<p->first+p->num);Step73 *t=a1+k;
  if(t->d||t->kind==IMPOSSIBLE)continue;
  Board b=p->b;put(&b,1,w);CHECK(free_at(&b,m));used++;
  t->m=m;t->d=use_move(q,b,ply,c,m,32000);
  if(t->d){resolved++;t->kind=IMMEDIATE;}
 }
 release(q);done(f);printf("New engine replies %d, independently solved %d\n",used,resolved);
}
/* Only accept a second move suggestion for the same original ID and
   exactly the same first white and black moves in the original frame. */
static U (*suggest2)[N];
static void order2(void){
 suggest2=malloc((ng+1)*sizeof *suggest2);CHECK(suggest2);memset(suggest2,NONE,(ng+1)*sizeof *suggest2);
 FILE *f=fopen(SAME "_plus2_checks.csv","r"),*g=fopen(SAME "_plus2_plus2_rapfi_added.csv","r");
 if(!f||!g){if(f)done(f);if(g)done(g);return;}
 int *pos=calloc(len,sizeof(int)),*prev=calloc(MAXA,sizeof(int));CHECK(pos&&prev);
 for(int h=0;h<ng;h++)pos[grouplist[h]]=h+1;
 int id,i;char line[1024],ww[6],bb[6];CHECK(fgets(line,sizeof line,f)&&fgets(line,sizeof line,g));
 while(fgets(line,sizeof line,f)){
  CHECK(sscanf(line,"%d,%d,%5[^,],%5[^,]",&id,&i,ww,bb)==4&&id>=0&&id<MAXA&&i>=0&&i<plan.count);
  Origin *p=orig+i;if(!p->num)continue;
  int w=point(ww),m=point(bb);
  for(int k=p->first;k<p->first+p->num;k++)if(a1[k].w==w&&a1[k].m==m){prev[id]=pos[k];break;}
 }
 int count=0;
 while(fgets(line,sizeof line,g)){
  CHECK(sscanf(line,"%*d,%d,%5[^,],%5[^,]",&id,ww,bb)==3&&id>=0&&id<MAXA);
  if(prev[id]){int w=point(ww),m=point(bb);CHECK(w<N&&m<N);suggest2[prev[id]-1][w]=m;count++;}
 }
 printf("Matched earlier second move suggestions: %d\n",count);
 done(f);done(g);free(pos);free(prev);
}
