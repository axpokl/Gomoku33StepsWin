#include "../v136/tasks.hpp"
int main(){
 init129();tactics::init();cert::init();auto q=make_unique<tactics::Engine>();
 string prefix="h8 g7 i7 i8 g9 f10 j8 g8 j6 k5 h6 g5";ofstream out("map/v142/white.csv");
 out<<"black13,white14,black15,kind,total,order,forced\n";
 for(string m:{"j9","k9","g6","l10"}){
  Board b=decode130(prefix+" "+m);
  for(int w=0;w<225;w++)if(!b[w]){
   b[w]=8;fill(*q,b,1);int force=q->fivepoint(32);
   vector<int> moves;auto add=[&](int x){if(x>=0&&!b[x]&&find(moves.begin(),moves.end(),x)==moves.end())moves.push_back(x);};
   add(force);if(q->set[4].n)add(q->gaps(q->set[4].ids[0])[0]);
   for(int order:{0,128,192}){
    q->order=order;q->nodes=0;q->budget=5000;q->cut=false;q->three=true;q->out.clear();q->saved.clear();++q->epoch;
    if(q->attack(9,nullptr)>0)add(q->out[0]);
   }
   fill(*q,b,-1);
   Hit hit{};int best=-1;
   auto test=[&](int x){if(b[x]||hit.total)return;b[x]=1;auto h=direct130(*q,b,15,23);b[x]=0;if(h.total){hit=h;best=x;}};
   for(int x:moves)test(x);
   if(!hit.total)for(int x=0;x<225;x++)test(x);
   out<<m<<","<<pt(w)<<","<<(best<0?"":pt(best))<<","<<hit.kind<<","<<hit.total<<","<<hit.order<<","<<(force<0?"":pt(force))<<"\n";
   b[w]=0;
  }
 }
 out.close();
 ofstream u("map/v142/compare111.csv");u<<"task,ply,original,strict,fixedOrig,fixedStrict,attackOrig,moveOrig,attackStrict,moveStrict\n";
 string s;ifstream in("map/v141/change.csv");require(getline(in,s));map<int,int> limits;ifstream lim("map/v140/deep.csv");require(getline(lim,s));while(getline(lim,s)){auto v=split(s);limits[stoi(v[0])]=stoi(v[2]);}
 while(getline(in,s)){
 auto c=split(s);int id=stoi(c[0]),d=stoi(c[1]),old=limits.at(id),cap=stoi(c[2]);auto b=decode130(c[9]);
 u<<id<<","<<d<<","<<old<<","<<cap<<","<<direct130(*q,b,d,old).total<<","<<direct130(*q,b,d,cap).total;
 b[z(c[3])]=0;fill(*q,b,1);
 for(int k:{old,cap}){
 int v=-1,x=-1;
 for(int l=1;l<=min(13,k-d+1)&&v<0;l+=2)for(int o:{0,128,192}){
 q->order=o;q->nodes=0;q->budget=5000;q->cut=false;q->three=true;q->out.clear();q->saved.clear();++q->epoch;
 v=q->attack(l,nullptr);if(v>0){x=q->out[0];break;}
 }
 u<<","<<(v>0?v+d-1:0)<<","<<(x>=0?pt(x):"");
 }
 fill(*q,b,-1);u<<"\n";
 }
}
