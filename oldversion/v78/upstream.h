#include "core.h"
static int parent78[MAXID],slot78[MAXID],refs78[MAXID],gaps78[MAXID],sub78[MAXID],seen78[MAXID],last78;
static void layout78(int i,Board b){
 State77 *s=state[i];CHECK(s);
 if(seen78[i]){CHECK(same(&s->board,&b));return;}
 seen78[i]=1;s->board=b;
 if(i>last78)last78=i;
 for(int j=0;j<s->used;j++){
  Answer a=s->edge[j];gaps78[i]+=a.type==GAP;
  if(a.type!=CHILD)continue;
  refs78[a.ref]++;sub78[i]++;parent78[a.ref]=i;slot78[a.ref]=j;
  Board z=b;put(&z,1,a.w);put(&z,0,a.b);layout78(a.ref,turn(&z,a.tr));
 }
}
static void upstream78(void){
 setbuf(stdout,NULL);init();init_lines();read75();load77(V78 "_r4.proof");Board b={0};put(&b,0,112);layout78(0,b);
 for(int i=orig75;i<first75;i++)if(state[i]&&gaps78[i]&&refs78[i]==1&&!sub78[i]){
  State77 *s=state[parent78[i]];Answer a=s->edge[slot78[i]];
  Board z=s->board;put(&z,1,a.w);
  tasks[ntasks++]=(Job73){z,i,0,0,s->depth+1,state[i]->limit,{0}};
 }
 printf("upstream jobs %d\n",ntasks);
}
