#pragma once
#include "trial.hpp"
#include <charconv>
#undef NOMINMAX
namespace cert {
#define main audit_main
#include "../v121/verify.cpp"
#undef main
}
#undef check
struct Hit{int total=0,kind=0,nodes=0,us=0,order=0;};
Hit testWin(tactics::Engine&q,int d,int lim,int preferred=0,bool exhaustive=false){
 if(q.set[40].n||lim<d)return {};
 if(q.set[5].n)return {d,1};
 if(q.set[32].n||lim<d+2)return {};
 int rem=min(12,lim-d);
 for(int order:{preferred,0,1,2,3,4,5,6,7,48,64,80,128,144,192}){
  q.order=order;auto start=Clock::now();int len=q.solve(rem,5000);
  auto dt=Clock::now()-start;
  if(len<2){if(!q.cut&&!exhaustive)break;continue;}
  if(dt>chrono::milliseconds(10))continue;
  cert::Reader r{};r.end=q.out.data()+q.out.size();r.three=q.three;
  auto b=q.out.data();Byte board[225];memcpy(board,q.board,225);
  require(len<=rem&&q.nodes<=5000&&r.skip(b,len)==r.end&&r.replay(board,b,len,true)<=len);
  return {len+d,q.three?3:2,q.nodes,int(chrono::duration_cast<chrono::microseconds>(dt).count()),order};
 }
 return {};
}
void fill(tactics::Engine&q,const Board&b,int sign){for(int i=0;i<225;i++)if(b[i])q.update(i,sign*b[i]);}

