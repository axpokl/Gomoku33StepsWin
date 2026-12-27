#include "core.h"
int main(void){
 input4();table=calloc(4194304,sizeof(Cell));jobs4=calloc(JOB4,sizeof(Trial));CHECK(jobs4&&table);
 for(int i=0;i<NG;i++)if(g[i].active&&g[i].cost)for(int w=0;w<N;w++){
  int j=g[i].to[w];if(!j||(j>0&&!g[j].cost))continue;
  Board b=g[i].b,key;put(&b,1,w);int frame=canonical84(b,&key);Cell *s=audit_lookup(key,1);int a=s->listed;
  int weight=j<0?1:g[j].cost,depth=j<0?0:height4[j];
  if(!a){a=s->listed=++nums4;CHECK(nums4<JOB4);jobs4[a-1]=(Trial){b,i,w,j,g[i].m[w],g[i].ply+2,weight,depth,0};}
  Trial *q=jobs4+a-1;q->refs++;if(q->weight<weight)q->weight=weight;if(q->depth<depth)q->depth=depth;
 }
 free(table);qsort(jobs4,nums4,sizeof(Trial),cmp4);
 int h[20]={0},hard[20]={0},big[20]={0};FILE *f=openfile(D4 "scratch_work.bin","wb");CHECK(fwrite(&nums4,4,1,f)==1&&fwrite(jobs4,sizeof(Trial),nums4,f)==nums4);done(f);
 f=openfile(D4 "upstream.csv","wb");fputs("task,parent,white,reply,child,ply,depth,weight,refs,black,defenses\n",f);
 for(int i=0;i<nums4;i++){
  Trial a=jobs4[i];h[a.depth]++;hard[a.depth]+=a.weight>=100;big[a.depth]+=a.weight>=20;
  if(a.depth&&a.weight>=10){fprintf(f,"%d,%d,%s,%s,%d,%d,%d,%d,%d,",i,a.i,coord[a.w],coord[a.old],a.j,a.ply,a.depth,a.weight,a.refs);board96(f,a.b);fputc(10,f);}
 }
 done(f);for(int k=0;k<20;k++)if(h[k])printf("depth=%d all=%d >=20=%d >=100=%d\n",k,h[k],big[k],hard[k]);printf("jobs=%d\n",nums4);return 0;
}
