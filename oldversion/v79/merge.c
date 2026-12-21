#include "sync.h"
static int bucket[1<<19],link79[MAXID],winner79[MAXID],which[MAXID],d79[MAXID],orient79[MAXID],changeTo[MAXID],changeBy[MAXID];
static long long cost79[MAXID];
static Board standard[MAXID];
static int key79(int i){
 Board *b=&state[i]->board;standard[i]=*b;
 for(int k=1;k<8;k++){
  Board c=turn(b,k);if(memcmp(&c,&standard[i],sizeof c)<0){standard[i]=c;orient79[i]=k;}
 }
 Q h=0;for(int k=0;k<2;k++)for(int j=0;j<4;j++){h^=standard[i].a[k][j];h*=1099511628211ULL;h^=h>>21;}
 int slot=h&((1<<19)-1);
 for(int k=bucket[slot];k;k=link79[k])if(same(standard+i,standard+k))return k;
 link79[i]=bucket[slot];bucket[slot]=i;return i;
}
static int better79(int i,int k){
 return !k||cost79[i]<cost79[k]||(cost79[i]==cost79[k]&&d79[i]<d79[k]);
}
int main(void){
 input79();resume79(BASE79 ".proof");
 int matches=0,changed=0,nowproved=0;DWORD start=GetTickCount();
 for(int depth=31;depth>0;depth-=2){
  for(int i=0;i<=last78;i++)if(state[i]&&state[i]->depth==depth){
   State77 *s=state[i];int all=1,worst=0;long long size=1;
   for(int j=0;j<s->used;j++){
    Answer *a=s->edge+j;int d=0;
    if(a->type==CHILD){
     int prior=a->ref,k=changeTo[prior];
     if(k&&k!=prior){
      Answer prev=*a;CHECK(d79[k]>0);
      a->ref=k;a->tr=compose[changeBy[prior]][a->tr];a->limit=d79[k];
      change79(i,prev,*a,0);changed++;
     }
     d=d79[a->ref];size+=smaller(100000000,(int)cost79[a->ref]);
    }else{
     size++;if(a->type==CERT)d=s->pkt[a->ref].d;
     else if(a->type==DONE5)d=depth+2;
    }
    if(!d)all=0;
    if(worst<d)worst=d;
   }
   d79[i]=all?worst:0;cost79[i]=size>100000000?100000000:size;
   if(!i)continue;
   int k=which[i]=key79(i);if(i!=k)matches++;
   if(all&&better79(i,winner79[k]))winner79[k]=i;
  }
  for(int i=1;i<=last78;i++)if(state[i]&&state[i]->depth==depth){
   int k=winner79[which[i]];if(!k||k==i)continue;
   changeTo[i]=k;int t=changeBy[i]=compose[inv[orient79[k]]][orient79[i]];
   Board z=turn(&state[i]->board,t);CHECK(same(&z,&state[k]->board));nowproved+=!d79[i];
  }
 }
 printf("matches=%d redirected=%d matching_open_to_proof=%d\n",matches,changed,nowproved);
 publish79(BASE79 "_merged");printf("seconds=%.2f\n",(GetTickCount()-start)/1000.);return 0;
}
