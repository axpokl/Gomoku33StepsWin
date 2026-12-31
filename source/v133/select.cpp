#include "plan.hpp"
int main(int argc,char**argv){
 start130();
 ifstream input(folder130+"global.tmp",ios::binary);
 ofstream f(folder130+"fast.tmp",ios::binary),t(folder130+"gains.csv"),ex(folder130+"queue.csv");
 ex<<"page,white,black,old,new,admitted\n";
 int minGain=argc>1?atoi(argv[1]):10;
 int n=0,src,count[34][34]{},chosen[34][34]{};vector<Proposal> a;
 while(get130(input,src,a)){
  auto&v=a.at(0);Ref r(v.b);int old=r.cap(v.w),diff=old-v.cap;
  require(diff>0&&diff%2==0);
  count[v.d][diff]++;
  if(diff>=minGain||v.d<=9&&diff>=6){
   save130(f,src,a);n++;chosen[v.d][diff]++;
   ex<<all[r.i].id<<","<<pt(v.w)<<","<<pt(v.m)<<","<<old<<","<<v.cap<<",1\n";
  }
 }
 t<<"ply,gain,found,admitted_for_check\n";
 for(int i=0;i<34;i++)for(int k=0;k<34;k++)if(count[i][k])t<<i<<","<<k<<","<<count[i][k]<<","<<chosen[i][k]<<"\n";
 for(string line:{"h8 h12","h8 h12 g7 f10","h8 h12 g7 f10 h7 g11","h8 h12 g7 f10 h7 g11 e9","h8 h12 g7 f10 h7 g11 e9 f8 f9"}){
  auto b=decode130(line);Ref r(b);if(r.i<0)continue;
  printf("%s page=%d cap=%d\n",line.c_str(),all[r.i].id,all[r.i].upper);
 }
 printf("picked=%d\n",n);
}
