#include "../v90/graph.h"
static void count_zero(void){
 read88();
 FILE *f=openfile("map/v88/leaves.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,f));
 int total=0,fast=0,full=0;
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==14);int k=atoi(v[0]);Leaf *l=leaf+k;
  CHECK(k>COUNT83&&k<=count&&atoi(v[6])==l->cap);l->won=atoi(v[8])?atoi(v[9]):0;
  l->us=atoi(v[11]);total++;full+=!!l->won;fast+=l->won&&(l->us<=100000||atoi(v[8])==1);
  l->kind=atoi(v[8]);
 }done(f);
 for(int mode=0;mode<2;mode++){
  int good=0;U ok[COUNT83]={0};
  for(int ply=33;ply>0;ply-=2)for(int i=0;i<COUNT83;i++)if(rows83[i].ply==ply){
   int win=1;
   for(int w=0;w<N;w++)if(bound88[i][w]){
    int k=leafid[i][w];Leaf *l=leaf+k;
    if(k<=COUNT83){if(!ok[k-1])win=0;}
    else if(!l->won||l->won>bound88[i][w]||(mode&&l->us>100000&&l->kind!=1))win=0;
   }
   good+=ok[i]=win;
  }
  printf("round0 mode=%d parent=%d/%d leaf=%d/%d\n",mode,good,COUNT83,mode?fast:full,total);
 }
}
static void count_first(void){
 graph89();getPrevious();
 for(int mode=0;mode<2;mode++){
  int good=0,passed=0;U ok[PARENT_MAX]={0};
  for(int j=1;j<=njobs89;j++){GraphNode *a=nodes89+jobs89[j];passed+=a->kind&&(!mode||a->us<=100000||a->terminal);}
  for(int ply=33;ply>0;ply-=2)for(int i=0;i<p89;i++)if(parents89[i].ply==ply){
   GraphParent *p=parents89+i;int win=1;
   for(int w=0;w<N;w++)if(p->limit[w]){
    GraphNode *a=nodes89+p->edges[w];
    if(a->parent&&p->limit[w]>=parents89[a->parent-1].worst){if(!ok[a->parent-1])win=0;}
    else if(!a->kind||a->total>p->limit[w]||(mode&&a->us>100000&&!a->terminal))win=0;
   }
   good+=ok[i]=win;
  }
  printf("round1 mode=%d parent=%d/%d leaf=%d/%d\n",mode,good,p89,passed,njobs89);
 }
}
int main(int argc,char **argv){if(argc==1)count_zero();else count_first();return 0;}
