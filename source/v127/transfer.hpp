#pragma once
#include <bitset>
using Set127=bitset<225>;
// Each bit represents one real white stone that can precede this proof.
// Read the full PASS certificate once. A stone can suppress an existing
// threat or create a counter, but can never create a new black threat.
struct Transfer {
 tactics::Engine &q;
 bool three;
 const Byte* end;
 static Set127 gaps(tactics::Engine&q,int score){
  Set127 a;
  for(int i=0;i<q.set[score].n;i++){
   auto z=q.gaps(q.set[score].ids[i]);
   for(int j=0;j<5-(score<8?score:score/8);j++)a.set(z[j]);
  }
  return a;
 }
 Set127 attack(int m){
  // Black m has already been played. Intersect all ways this particular
  // attack can be disrupted, including both ends of a straight open three.
  Set127 bad;bad.set();
  if(q.set[5].n)return {};
  bool found=false;
  for(int j=0;j<tactics::deg[m];j++){
   int k=tactics::hit[m][j].id;auto &a=q.win[k];auto&l=tactics::lines[k];
   if(a.score==4){
    Set127 gap;gap.set(*q.gaps(k));bad&=gap;found=true;
   }
   if(three&&a.score==3&&(a.blank&1)&&!q.board[l.beyond]){
    Set127 open;open.set(q.gaps(k)[0]);open.set(q.gaps(k)[1]);open.set(l.beyond);
    bad&=open;found=true;
   }
  }
  require(found);return bad;
 }
 // At a missing reply the policy is to make a double four immediately.
 // Reject any placement allowing a counter-four, and recheck the fork
 // for each placement that might disable it.
 Set127 implicit(const Set127& free){
  Set127 bad;
  if(free.none())return bad;
  for(int j=0;j<q.set[16].n;j++){
   auto h=q.gaps(q.set[16].ids[j]);
   for(int t=0;t<3;t++)if(free[h[(t+1)%3]]||free[h[(t+2)%3]])bad.set(h[t]);
  }
  auto critical=gaps(q,3);
  for(int w=0;w<225;w++)if(critical[w]&&!bad[w]){
   q.update(w,8);tactics::Mask destroy;
   if(q.forkpoints(-1,&destroy,nullptr)<0){
    if(free.count()>size_t(free[w]))bad.set(w);
   }else for(int z;(z=destroy.take())>=0;)if(free[z])bad.set(w);
   q.update(w,-8);
  }
  return bad;
 }
 Set127 defend(const Byte*ptr,int left){
  require(ptr<end&&left>=2&&!q.set[40].n&&!q.set[32].n&&!q.set[5].n);
  Set127 bad=gaps(q,24);
  int forced=q.fivepoint(4),n=*ptr++;
  if(forced==-2){
   require(!n);auto endpoints=gaps(q,4);
   if(endpoints.count()==2)bad|=endpoints;
   return bad;
  }
  const Byte* branch[256]={};
  cert::Reader r{};r.end=end;
  for(int i=0;i<n;i++){
   int w=*ptr++;branch[w]=ptr;ptr=r.skip(ptr+1,left-2);
  }
  if(forced>=0){require(branch[forced]);bad.set(forced);}
  Set127 free;
  for(int w=forced>=0?forced:0;w<(forced>=0?forced+1:225);w++)if(!q.board[w]){
   auto a=branch[w]?branch[w]:branch[255];
   if(!a){free.set(w);continue;}
   int m=*a++;require(m!=w&&!q.board[m]);
   q.update(w,8);q.update(m,1);
   auto block=attack(m);block.set(m);
   if(!q.set[5].n)block|=defend(a,left-2);
   // White cannot play the same stone twice.
   block.reset(w);bad|=block;
   q.update(m,-1);q.update(w,-8);
  }
  return bad|implicit(free);
 }
};
struct Tested127{
 int total=0,kind=0,nodes=0,us=0;
 Set127 valid;
};
Tested127 solve127(tactics::Engine&q,int move,int d,int lim,const Set127& legal,int order=0,int budget=5000){
 require(!q.board[move]&&!q.set[40].n&&!q.set[5].n);
 Tested127 a;q.update(move,1);
 if(q.set[5].n){a.total=d;a.kind=1;a.valid=legal;}
 else if(lim>=d+2){
  q.order=order;auto start=Clock::now();int len=q.solve(min(lim-d,12),budget);
  auto dur=Clock::now()-start;
  if(len>=2&&dur<=chrono::milliseconds(10)&&q.nodes<=5000){
   require(len<=12&&d+len<=lim);
   cert::Reader r{};r.three=q.three;auto b=q.out.data();r.end=b+q.out.size();
   Byte board[225];memcpy(board,q.board,225);
   require(r.skip(b,len)==r.end&&r.replay(board,b,len,true)<=len);
   Transfer t{q,q.three,r.end};
   a.valid=legal&~t.defend(b,len);a.total=d+len;a.kind=q.three?3:2;
   a.nodes=q.nodes;a.us=int(chrono::duration_cast<chrono::microseconds>(dur).count());
  }
 }
 q.update(move,-1);a.valid.reset(move);return a;
}
