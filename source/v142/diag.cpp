#include "../v136/tasks.hpp"
ofstream raw142("map/v142/raw.txt");
#include "trace.hpp"
int main(){
 init129();tactics::init();cert::init();
 const string path="h8 g7 i7 i8 g9 f10 j8 g8 j6 k5 h6 g5";
 auto q=make_unique<tactics::Engine>();ofstream out("map/v142/local.csv");
 out<<"move,cap,method,length,nodes,cut,first,kind,order\n";
 vector<string> moves={"-","k9","j9","g6","l10"};
 for(auto m:moves)for(int cap:{21,23,27}){
  auto b=decode130(path);int d=12;if(m!="-"){b[z(m)]=1;d++;}
  if(d==13){
    auto h=direct130(*q,b,d,cap);
    out<<m<<","<<cap<<",direct,"<<(h.total?h.total-d:0)<<","<<h.nodes<<",,,"<<h.kind<<","<<h.order<<"\n";
  }
  fill(*q,b,1);
  for(int order:{0,128,192}){
   q->order=order;
   for(int n:{5000,500000}){
    q->nodes=0;q->budget=n;q->cut=false;q->out.clear();q->saved.clear();q->three=true;++q->epoch;
    int v=d==12?q->attack(cap-d,nullptr):q->solve(min(12,cap-d),n);
    if(d==13&&v>0){
     cert::Reader r{};r.end=q->out.data()+q->out.size();r.three=q->three;auto u=q->out.data();Byte stones[225];memcpy(stones,q->board,225);require(r.skip(u,v)==r.end&&r.replay(stones,u,v,true)<=v);
    }
    out<<m<<","<<cap<<","<<(d==12?"attack":"solve")<<n<<","<<v<<","<<q->nodes<<","<<q->cut<<","<<(d==12&&v>0?pt(q->out[0]):"")<<","<<(q->three?"VCT":"VCF")<<","<<order<<"\n";
   }
  }
  fill(*q,b,-1);
 }
 out.close();
 ofstream e("map/v142/engine.csv");e<<"move,ply,cap,order,reply,estimate,accepted,depth\n";
 for(int cap:{225,23,21})for(auto m:moves)for(int sorted:{0,1}){
  Farm farm(1); auto b=decode130(path);int d=12;if(m!="-"){b[z(m)]=1;d++;}
  raw142<<"=== "<<m<<" cap "<<cap<<" sorted "<<sorted<<endl;
  auto v=probe142(engines[0],b,d,cap,600000,0,sorted,split(path+(m=="-"?"":" "+m),' '));
  e<<m<<","<<d<<","<<cap<<","<<sorted<<","<<pt(v.m)<<","<<v.estimate<<","<<v.total<<","<<v.depth<<endl;
 }
}
