#define PATHLIB
#include "../v106/best.c"
int main(void){
 SetProcessAffinityMask(GetCurrentProcess(),65535);input4();loadpool4();readchanges4();attach6();reduce6();
 FILE *f=openfile("map/v107/scratch_graph.bin","wb");int n=0;
 for(int i=0;i<LIM4;i++)if(reach4[i]){Vertex *p=g+i;
 CHECK(fwrite(&i,4,1,f)==1&&fwrite(p,sizeof *p,1,f)==1&&fwrite(p->to,4,N,f)==N);n++;}
 done(f);CHECK(n==649845);printf("snapshot=%d\n",n);return 0;
}
