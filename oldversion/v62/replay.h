static int reached,leaves,tasks;static U *seen,*seenpack;
static FILE *mapfile;
static void replay(int i,int p,int t){
 CHECK(!seen[i]++);seenpack[p]=1;
 State *s=base.s+i,*r=pack.s+p;Board d=turn(&s->board,t);
 CHECK(same(&d,&r->board)&&s->ply==r->ply&&s->win==r->win&&s->total==r->total&&s->n==r->n);
 d=turn(&s->tags,t);CHECK(same(&d,&r->tags));
 CHECK(s->def==NONE&&(!s->win||!s->n));

 if(mapfile)fprintf(mapfile,"%d,%d,%d\n",i,p,t);
 reached++;if(wleaf_node(s))leaves++;
 for(int w=0;w<N&&!s->win;w++)if(free_at(&s->board,w)){
  Edge *a=at(&base,s,w),*b=at(&pack,r,rot[t][w]);
  if(!a){CHECK(!b);tasks++;continue;}
  CHECK(b&&a->b<N&&!a->t&&rot[t][a->b]==reply(r,*b)&&a->estimate==b->estimate);
  replay(a->child,b->child,compose[b->t][t]);
 }
}
static int verify(int output){
 int a=read_graph(&base,BASE),p=read_graph(&pack,PACK);
 Board b={0};put(&b,0,112);CHECK(a==0&&same(&b,&base.s[a].board)&&!base.s[a].win&&base.s[a].ply==1);
 seen=calloc(base.ns,1);seenpack=calloc(pack.ns,1);CHECK(seen&&seenpack);
 if(output)mapfile=openfile(PACK "_map.csv","wb");
 if(mapfile)fprintf(mapfile,"original,representative,to_rep\n");
 replay(a,p,0);

 CHECK(reached==base.ns);
 for(int i=0;i<pack.ns;i++)CHECK(seenpack[i]);
 if(mapfile)done(mapfile);
 printf("replayed=%d pairs=%d book_leaves=%d frontier=%d packed=%d pairs=%d\n",reached,base.ne,leaves,tasks,pack.ns,pack.ne);
 return p;
}

