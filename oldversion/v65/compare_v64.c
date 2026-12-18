#include "../v64/graph.h"
#include "../v64/plan.h"
int main(void){
 init();restore(FAST);Plan a=read_plan(2),b=read_plan(3);
 CHECK(a.count==b.count&&a.used==b.used);
 for(int i=0;i<a.count;i++){
  Place x=a.p[i],y=b.p[i];CHECK(x.source==y.source&&x.count==y.count&&x.view==y.view);
  int idx[N];for(int m=0;m<N;m++)idx[m]=-1;
  for(int k=0;k<x.count;k++){int m=a.e[x.first+k].w;CHECK(idx[m]==-1);idx[m]=x.first+k;}
  for(int k=0;k<y.count;k++){Pair v=b.e[y.first+k];CHECK(idx[v.w]>=0);Pair u=a.e[idx[v.w]];CHECK(u.b==v.b&&u.child==v.child&&u.t==v.t);idx[v.w]=-1;}
 }
 printf("Identical states=%d replies=%d\n",a.count,a.used);return 0;
}
