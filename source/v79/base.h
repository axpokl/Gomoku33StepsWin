#pragma once
#include "../v78/upstream.h"
#define load77 load79
#define read32 read32v79
#define u8 byte79
#include "../v78/read.h"
#undef load77
#undef read32
#undef u8
#define BASE79 "map/h8_v79_relaxed33_few"
static int before[MAXID],open79[MAXID],oldcap[MAXID],rep79[MAXID],aiup[MAXID],side79[200000];
static int initial79;
static int bound79(State77 *s,Answer a){
 if(a.type==CERT)return s->pkt[a.ref].d;
 if(a.type==DONE5)return s->depth+2;
 if(a.type==CHILD)return before[a.ref];
 return 0;
}
static void input79(void){
 setbuf(stdout,NULL);init();init_lines();
 int n=load79(V78 "_r7.proof");CHECK(n==90038);
 Board b={0};put(&b,0,112);layout78(0,b);initial79=last78;
 for(int ply=31;ply>=1;ply-=2)for(int i=0;i<=last78;i++)if(state[i]&&state[i]->depth==ply){
  State77 *s=state[i];oldcap[i]=s->limit;int max=0;
  for(int j=0;j<s->used;j++){int d=bound79(s,s->edge[j]);if(!d)open79[i]++;if(d>max)max=d;}
  if(!open79[i])before[i]=max;
 }
 int white=0,up=0,leaves=0;
 for(int i=0;i<=last78;i++)if(state[i]&&!before[i]){
  State77 *s=state[i];rep79[i]=ntasks;white++;side79[ntasks]=0;
  tasks[ntasks++]=(Job73){s->board,i,i,NONE,s->depth,33,{0}};
 }
 for(int i=0;i<=last78;i++)if(state[i]&&!before[i]&&refs78[i]){
  int p=parent78[i];State77 *s=state[p];Answer a=s->edge[slot78[i]];
  Board z=s->board;put(&z,1,a.w);aiup[i]=ntasks;side79[ntasks]=1;up++;
  tasks[ntasks++]=(Job73){z,i,p,a.w,s->depth+1,33,{0}};
 }
 for(int i=0;i<=last78;i++)if(state[i]&&gaps78[i]&&gaps78[i]<=2){
  State77 *s=state[i];
  for(int j=0;j<s->used;j++)if(s->edge[j].type==GAP){
   Answer a=s->edge[j];Board z=s->board;put(&z,1,a.w);side79[ntasks]=2;leaves++;
   tasks[ntasks++]=(Job73){z,i,i,a.w,s->depth+1,33,{0}};
  }
 }
 printf("parents %d previous %d direct %d\n",white,up,leaves);
}
