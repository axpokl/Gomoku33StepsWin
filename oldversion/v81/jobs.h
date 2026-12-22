#include "sync.h"
static int wanted80[MAXTASK],cap80[MAXTASK];
static void jobs79(void){
 input79();Board b={0};put(&b,0,112);reconstruct(0,b);ntasks=0;
 for(int i=1;i<=amount;i++){
  Task77 *p=work+i;p->ai=NONE;
  if(p->hard<=35){wanted80[i]=1;tasks[ntasks++]=(Job73){p->b,i,0,0,p->ply,33,{0}};}
 }
 printf("unique=%d small-gap jobs=%d\n",amount,ntasks);
}
