#include "tasks.hpp"
int main(){
 setbuf(stdout,nullptr);
 init129();tactics::init();cert::init();
 struct Case{string family,seq;int limit;};
 vector<Case> list;
 ifstream in(dest136+"h4_replies.csv");string s;require(getline(in,s));
 while(getline(in,s)){auto c=split(s);if(!stoi(c[5]))list.push_back({"defense",c[9],stoi(c[3])});}
 require(list.size()==1);
 ifstream re(dest136+"retreat.csv");require(getline(re,s));set<string> prev;
 while(getline(re,s))prev.insert(split(s).at(4));
 for(string a:prev)list.push_back({"preceding",a.substr(0,a.find_last_of(' ')),21});
 for(string a:{"h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7 j9 i9","h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7 l7 h6","h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7 j7 h6","h8 g7 i7 i8 g9 f10 j8 k9 j6 k5 k7","h8 h4 g9 f6 h9 i3 e7","h8 h4 g9 f6 h9 i3"})
  list.push_back({"ancestor",a,a.size()>15&&a.substr(0,5)=="h8 h4"?19:21});
 ofstream file(dest136+"followup.csv");
 file<<"kind,ply,goal,confirmed,depth,orientation,budget,reply,position\n";
 Farm farm(5);
 parallel129(0,list.size(),[&](int i,tactics::Engine&,int k){
  auto task=list[i];auto board=decode130(task.seq);int d=split(task.seq,' ').size();
  for(int budget:{950000,3600000,9500000,19500000}){
   int t=budget==950000?1:budget==3600000?4:budget==9500000?6:7;
   auto value=mate(engines[k],board,d,task.limit,budget,t);
   lock_guard<mutex> lock(gate);
   file<<task.family<<","<<d<<","<<task.limit<<","<<value.total<<","<<value.depth<<","<<t<<","<<budget<<","<<(value.m<0?"":pt(value.m))<<","<<task.seq<<"\n";
   file.flush();require(file);
   printf("ply=%d cap=%d engine=%d depth=%d budget=%d next=%s line=%s\n",d,task.limit,value.total,value.depth,budget,value.m<0?"":pt(value.m).c_str(),task.seq.c_str());
   if(value.total)break;
  }
 },farm.n);
}
