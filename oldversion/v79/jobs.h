#include "sync.h"
static void jobs79(void){
 input79();resume79(BASE79 "_compact.proof");
 Board b={0};put(&b,0,112);reconstruct(0,b);ntasks=0;
 for(int i=1;i<=amount;i++){
  Task77 *p=work+i;p->ai=NONE;
  if(p->hard<=4)tasks[ntasks++]=(Job73){p->b,i,0,0,p->ply,33,{0}};
 }
 printf("remaining unique %d, selected %d\n",amount,ntasks);
}
