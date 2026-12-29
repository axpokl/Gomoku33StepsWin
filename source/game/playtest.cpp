#define _WIN32_WINNT 0x0A00
#define LIVE_ADVICE
#include "engine.hpp"
#include "published.hpp"
int main(){
 openCompact(book);applyPublished(book);tactics::init();mt19937 rng(1187);
 int instant=0,changed=0;int kinds[4]{},longest=0;double slow=0;
 for(int i=0;i<2240;i++){
  State s;
  try{
   s.play(112);int w=i%224;s.play(w+(w>=112));
   while(!s.winner){
    require(s.ply()<33&&s.in);
    int z=s.expected;
    if(s.ply()%2){
     if(i<1120)z=s.whiteChoice(rng);
     else do{z=rng()%225;}while(s.board[z]);
    }
    const int before=s.cap;bool white=s.ply()%2;
    s.play(z);require(s.cap<=before&&s.cap>=s.ply());
    if(white){
     bool now=false;for(int i=0;i<225;i++)if(!s.board[i]&&s.won(i,1)){now=true;break;}
     if(now){instant++;require(s.won(s.expected,1)&&s.cap==s.ply()+1);}
     changed+=s.cap<before;
    }
    slow=max(slow,s.ms);kinds[s.kind]++;
   }
   require(s.winner==1&&s.cap==s.ply());longest=max(longest,s.ply());
  }catch(...){fprintf(stderr,"bad %d expected=%d ply=%d cap=%d parent=%d\n",i,s.expected,s.ply(),s.cap,s.parent);for(auto m:s.moves)fprintf(stderr,"%d ",m.at);return 1;}
 }
 printf("games=2240 first_defenses=224 max_ply=%d VC5=%d VCF_states=%d VCT_states=%d max_ms=%.4f\n",longest,kinds[1],kinds[2],kinds[3],slow);
 printf("immediate_checks=%d tighter_bounds=%d monotonic=1\n",instant,changed);
 State a;a.play(111);require(!a.in);int w=rapfi(a);printf("Rapfi_white=%d\n",w);if(w<0)return 2;a.play(w);int b=rapfi(a);printf("Rapfi_black=%d\n",b);return b<0?3:0;
}


