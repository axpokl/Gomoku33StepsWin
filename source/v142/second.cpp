#include "../v136/tasks.hpp"
int main(){
 init129();tactics::init();cert::init();auto q=make_unique<tactics::Engine>();
 string p="h8 g7 i7 i8 g9 f10 j8 g8 j6 k5 h6 g5";auto b=decode130(p+" j9 g6");
 fill(*q,b,1);int x=q->fivepoint(32);require(x==z("g4"));
 q->nodes=0;q->budget=500000;q->cut=false;q->three=true;++q->epoch;
 int l=q->attack(9,nullptr);
 cout<<"forced="<<pt(x)<<" result="<<l<<" nodes="<<q->nodes<<" cut="<<q->cut<<endl;
 q->update(x,1);cout<<"after G4 black_win_points="<<q->set[4].n<<" fork="<<q->forkpoints(-1,nullptr,nullptr)<<endl;
 q->update(x,-1);fill(*q,b,-1);
 ifstream in("map/v142/white.csv");string s;require(getline(in,s));map<string,set<int>> seen142;
 while(getline(in,s)){
 auto c=split(s);if(c[0]=="l10")continue;
 auto a=decode130(p+" "+c[0]+" "+c[1]+" "+c[2]);int w=z(c[1]),m=z(c[2]);require(!won(a,w)&&seen142[c[0]].insert(w).second);
 if(stoi(c[3])==1){require(won(a,m));continue;}
 fill(*q,a,1);q->order=stoi(c[5]);int v=q->solve(stoi(c[4])-15,5000);
 require(v>0&&v<=8);
 cert::Reader r{};r.end=q->out.data()+q->out.size();r.three=q->three;auto u=q->out.data();Byte stones[225];memcpy(stones,q->board,225);require(r.skip(u,v)==r.end&&r.replay(stones,u,v,true)<=v);
 fill(*q,a,-1);
 }
 for(auto&row:seen142){require(row.second.size()==212);cout<<row.first<<" replay "<<row.second.size()<<endl;}
 Farm farm(3);
 vector<string> paths={"h8 g7 i7 h9","h8 g7 i7 h9 g9","h8 g7 i7 i8"};
 parallel129(0,3,[&](int i,tactics::Engine&,int k){
  auto board=decode130(paths[i]);int d=split(paths[i],' ').size();
  for(int n:{1000000,10000000}){
   auto v=mate(engines[k],board,d,21,n,0);
   {lock_guard<mutex> lock(gate);cout<<paths[i]<<" next="<<pt(v.m)<<" total="<<v.total<<" budget="<<n<<endl;}
   if(v.total)break;
  }
 },farm.n);
}
