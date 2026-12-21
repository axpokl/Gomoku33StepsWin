#pragma once
#include "../v78/upstream.h"
#define load77 load79
#define read32 read32v79
#define u8 byte79
#include "../v78/read.h"
#undef load77
#undef read32
#undef u8
#define BASE79 "map/h8_v80_relaxed33_few"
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
 int n=load79("map/h8_v79_relaxed33_few_merged.proof");CHECK(n==84695);
 Board b={0};put(&b,0,112);layout78(0,b);initial79=last78;
 for(int ply=31;ply>=1;ply-=2)for(int i=0;i<=last78;i++)if(state[i]&&state[i]->depth==ply){
  State77 *s=state[i];oldcap[i]=s->limit;int max=0;
  for(int j=0;j<s->used;j++){int d=bound79(s,s->edge[j]);if(!d)open79[i]++;if(d>max)max=d;}
  if(!open79[i])before[i]=max;
 }
}
static int prior80[MAXID],deeper80[MAXID];
static void read80(const char *path,int *out){
 FILE *f=openfile(path,"r");char s[256];CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
  int mode,id,d;CHECK(sscanf(s,"%*d,%d,%d,%*d,%*[^,],%*d,%*d,%*[^,],%*[^,],%d",&mode,&id,&d)==3);
  if(mode==0&&d>0&&d<=33)out[id]=d;
 }
 done(f);
}
static void parents80(void){
 input79();read80("map/h8_v79_relaxed33_few_ai.csv",prior80);
 for(int i=0;i<=last78;i++)if(state[i]&&!before[i]&&!prior80[i]){
  State77 *s=state[i];tasks[ntasks++]=(Job73){s->board,i,i,NONE,s->depth,33,{0}};
 }
 CHECK(ntasks==965);
}
