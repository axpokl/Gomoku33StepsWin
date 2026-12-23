#include "repair_graph.h"
int main(void){
 setbuf(stdout,NULL);graph89();getPrevious();select90();enumerate90();lockOld();
 int keys[]={632266,1252446,9531163,9560477,973,1436,1656};
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->board,t);
  for(int w=0;w<N;w++)if(p->limit[w]){
   int t;Board b=appendWhite(views,w,&t);int k=find90(&b,0,0,0,0);
   int found=0;for(int j=0;j<7;j++)found|=k==keys[j];if(!found)continue;
   GraphNode *child=nodes89+p->edges[w];GraphParent *q=child->parent?parents89+child->parent-1:NULL;
   printf("task=%d old_layer=%d old_parent=%d w=%s m=%s cap=%d child_layer=%d child_id=%d board=%s child_worst=%d\n",k,i>=BASE_COUNT,p->number,coord[w],coord[p->move[w]],p->limit[w],q?child->parent>BASE_COUNT:-1,q?q->number:child->parent,p->path,q?q->worst:0);
  }
 }
 return 0;
}