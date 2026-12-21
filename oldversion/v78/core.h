#pragma once
#define MAXID 200000
#define EXTEND77
#include "../v77/refine.c"
#define V78 "map/h8_v78"
static void base78(void){
 setbuf(stdout,NULL);init();init_lines();read75();load77(V77 "_extended.proof");
 Board b={0};put(&b,0,112);reconstruct(0,b);
 printf("unique %d\n",amount);
 for(int j=1;j<=amount;j++)work[j].ai=NONE;
}
static int focus78(int i){return work[i].hard<=6;}
