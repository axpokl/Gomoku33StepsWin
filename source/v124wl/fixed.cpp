// Keep actual black moves fixed along the first open witness for each white6.
// A negative mate is black winning, as it is now White's turn.
#include "../v123/trial.hpp"
#include "../game/published.hpp"
const string resultsDir="map/v125/fixed_";
void recover(){
 openCompact(book);applyPublished(book);
 map<Key,int> task;set<string> done;
 ifstream f("map/v125/white6.csv");string s;require(getline(f,s));
 ofstream out(resultsDir+"paths.csv");out<<"task,ply,white4,white6,route,game_limit\n";int n=0;
 while(getline(f,s)){
  auto c=split(s);if(stoi(c[6]))continue;n++;
  auto trace=split(c.at(7),' ');require(trace.size()%2&&trace.size()>=7&&trace[0]=="h8"&&trace[1]=="h7"&&trace[2]=="g7");
  Board b{};b[112]=1;int id=0,frame=0;string path="h8";
  for(int d=3;d<=int(trace.size());d+=2){
   int w=z(trace[d-2]),m=z(trace[d-1]);path+=" "+pt(w)+" "+pt(m);
   int lim=0;
   if(id>=0){
    auto p=book.page(id);int j=0;while(j<225&&transform(frame,j)!=w)j++;
    require(j<225&&p.cap[j]);int l=p.link[j];
    if(transform(frame,p.move[j])==m)lim=p.cap[j];else l=0;
    id=l?l/8:-1;
    if(l){int a=0;while(a<8&&transform(a,17)!=transform(frame,transform(l%8,17)))a++;require(a<8);frame=a;}
   }
   if(d>=5&&done.insert(path).second){
    require(lim==33);addTask(b,d,w,m,d,31,31);
    auto p=b;p[w]=8;p[m]=1;
    out<<known.at(canonical(p))<<","<<d<<","<<c[2]<<","<<(d>=7?c[4]:"")<<","<<path<<","<<lim<<"\n";
   }
   require(!b[w]&&!b[m]&&w!=m);b[w]=8;b[m]=1;require(!won(b,w)&&!won(b,m));
  }
 }
 require(n==27&&out);printf("paths=%d unique=%zu\n",n,worklist.size());
}
#define ROUTES_CHECK
#include "../v123/rapfi.cpp"
