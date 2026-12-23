#define main oldCount90
#include "variant_count.c"
#undef main
static int transformTo(Board from,const Board *to){
 for(int t=0;t<8;t++){Board b=turn(&from,t);if(same(&b,to))return t;}CHECK(0);return -1;
}
static int writeLink(FILE *f,int layer,int parent,Board b,int w,int m,int d,int k){
 int link=linked90(k,d);if(!link)return 0;
 put(&b,1,w);put(&b,0,m);int destLayer,destId,t;
 if(link==2){destLayer=2;destId=bookByNode[k];CHECK(activeBook[destId]);t=transformTo(b,&nodes89[k].board);}
 else{int i=nodes89[k].parent-1;CHECK(activeOld[i]);destLayer=i>=BASE_COUNT;destId=parents89[i].number;t=transformTo(b,&parents89[i].board);}
 fprintf(f,"%d,%d,%s,%s,%d,%d,%d,%d\n",layer,parent,coord[w],coord[m],destLayer,destId,t,d);return 1;
}
int main(void){
 setbuf(stdout,NULL);graph89();getPrevious();apply90();loadBook90();reachable90();
 FILE *f=openfile(OUT90 "links.csv","wb"),*r=openfile(OUT90 "replaced_parents.csv","wb");
 fputs("from_layer,parent,white,black,to_layer,child,transform,limit\n",f);
 fputs("old_layer,old_parent,new_parent,transform\n",r);long long old=0,new=0;int replaced=0;
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;int id=bookByNode[p->node];
  if(id){int t=transformTo(p->board,&nodes89[p->node].board);fprintf(r,"%d,%d,%d,%d\n",i>=BASE_COUNT,p->number,id,t);replaced++;continue;}
  if(!activeOld[i])continue;
  for(int w=0;w<N;w++)if(p->limit[w])old+=writeLink(f,i>=BASE_COUNT,p->number,p->board,w,p->move[w],p->limit[w],p->edges[w]);
 }
 for(int i=1;i<TARGET_MAX;i++)if(books90[i].node){
  Book90 *p=books90+i;Board b=nodes89[p->node].board,views[8];for(int t=0;t<8;t++)views[t]=turn(&b,t);
  for(int w=0;w<N;w++)if(p->total[w]){
   Board z=b;put(&z,1,w);put(&z,0,p->move[w]);int t;z=canonical(z,&t);int k=findNode(z,0);
   if(k)new+=writeLink(f,2,i,b,w,p->move[w],p->total[w],k);
  }
 }
 done(r);done(f);printf("links old=%lld new=%lld replaced=%d\n",old,new,replaced);
 FILE *s=openfile(OUT90 "links_summary.csv","wb");fputs("old_internal,new_internal,replaced_parents\n",s);fprintf(s,"%lld,%lld,%d\n",old,new,replaced);done(s);return 0;
}