#include "sync.h"
static int wanted80[MAXTASK],cap80[MAXTASK];
static void jobs79(void){
 input79();resume79(BASE79 "_compact.proof");
 read80("map/h8_v79_relaxed33_few_ai.csv",prior80);read80(BASE79 "_ai.csv",deeper80);
 Board b={0};put(&b,0,112);reconstruct(0,b);ntasks=0;
 for(int i=0;i<=last78;i++)if(state[i]&&gaps78[i]){
  State77 *s=state[i];int strength=prior80[i]?prior80[i]:deeper80[i];
  for(int j=0;j<s->used;j++)if(s->edge[j].type==GAP){
   int k=todo[i][j].key;
   if(strength&&(!cap80[k]||cap80[k]>strength))cap80[k]=strength;
   if(gaps78[i]<=35)wanted80[k]=1;
  }
 }
 for(int i=1;i<=amount;i++){
  Task77 *p=work+i;p->ai=NONE;
  if(wanted80[i])tasks[ntasks++]=(Job73){p->b,i,0,0,p->ply,33,{0}};
 }
 printf("remaining unique %d, selected %d\n",amount,ntasks);
}
