#include "base.hpp"
struct Try129{Board b;int src,first,cap,d;array<int,225> reply{},total{};};
vector<Try129> trials;
int main(){
 init129();tactics::init();cert::init();setbuf(stdout,nullptr);
 ifstream sources(base129+"priorities.csv"),answers(base129+"deep_rapfi.csv");string line;
 require(getline(sources,line)&&getline(answers,line));map<int,string> paths;
 while(getline(sources,line)){auto c=split(line);paths[stoi(c[0])]=c[6];}
 while(getline(answers,line)){
  auto a=split(line);if(a[11]!="1")continue;
  Try129 t{};t.src=stoi(a[1]);t.first=z(a[3]);t.cap=stoi(a[5]);t.d=stoi(a[4]);
  int j=0;for(auto p:split(paths.at(t.src),' '))t.b[z(p)]=j++%2?8:1;
  require(t.d==j+1&&!t.b[t.first]);t.b[t.first]=1;trials.push_back(t);
 }
 require(!trials.empty());
 parallel129(0,trials.size()*225,[&](int j,tactics::Engine&q,int){
  auto&t=trials[j/225];int w=j%225;if(t.b[w])return;
  fill(q,t.b,1);q.update(w,8);require(!q.set[40].n);
  int d=t.d+2,lim=t.cap;
  int used[225]{};
  auto attempt=[&](int m){
   if(m<0||q.board[m]||used[m]++)return;
   q.update(m,1);auto res=testWin(q,d,lim);q.update(m,-1);
   if(!res.total)return;
   t.reply[w]=m;t.total[w]=res.total;
  };
  for(int seed:{0,3,192}){
   q.order=seed;q.out.clear();q.three=true;q.cut=false;q.budget=25000;q.nodes=0;q.saved.clear();++q.epoch;
   if(q.attack(lim-d+1,nullptr)>0&&!q.out.empty()){int m=q.out[0];attempt(m);}
   if(t.total[w]||!q.cut)break;
  }
  for(int s:{4,3,2,1})for(int k=0;k<q.set[s].n&&!t.total[w];k++){
   auto holes=q.gaps(q.set[s].ids[k]);int a[5];for(int h=0;h<5-s;h++)a[h]=holes[h];
   for(int h=0;h<5-s&&!t.total[w];h++)attempt(a[h]);
  }
  for(int m=0;m<225&&!t.total[w];m++)attempt(m);
  q.update(w,-8);fill(q,t.b,-1);
 },8);
 ofstream out(base129+"deep_extension.csv");out<<"source,prior,black,white,reply,goal,verified\n";
 for(auto&t:trials){
  int n=0;for(int w=0;w<225;w++)if(!t.b[w]){
   n+=!t.total[w];out<<t.src<<","<<paths[t.src]<<","<<pt(t.first)<<","<<pt(w)<<","<<(t.total[w]?pt(t.reply[w]):"")<<","<<t.cap<<","<<t.total[w]<<"\n";
  }
  printf("source=%d black=%s found=%d missing=%d\n",t.src,pt(t.first).c_str(),225-t.d-n,n);
 }
}
