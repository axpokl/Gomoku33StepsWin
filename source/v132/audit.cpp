#include "plan.hpp"
// Check the retained moves, independently of proposal selection. The position
// is after the prescribed black move, with White to play.
unordered_map<Key,int,Hash> evidence;
void readEvidence(string prefix){
 ifstream log(folder130+prefix+"fixed.csv");string line;require(getline(log,line));
 unordered_map<Key,int,Hash> ids;vector<int> bound;int src;vector<Proposal> seq;
 vector<string> names=prefix.empty()?vector<string>{"simple","deep"}:vector<string>{prefix};
 for(auto name:names){
  ifstream file(folder130+name+".tmp",ios::binary);require(file);
  while(get130(file,src,seq))for(auto&a:seq){
   Board b=a.b;b[a.w]=8;b[a.m]=1;auto key=canonical(b);
   auto p=ids.emplace(key,ids.size());if(!p.second){require(bound.at(p.first->second)<=a.cap);continue;}
   if(!getline(log,line)){require(prefix.empty());return;}
   auto c=split(line);int total=stoi(c[3]),cap=stoi(c[2]),d=stoi(c[1]);
   require(stoi(c[0])==bound.size()&&a.d==d&&cap<=a.cap);
   bound.push_back(cap);
   if(total){
    require(total>=d&&total<=cap&&total%2==1&&((total==d)==won(b,a.m)));
    auto&keep=evidence[key];if(!keep||total<keep)keep=total;
   }
  }
 }
 require(!getline(log,line));
}
int main(){
 readRows("final");
 openCompactData(book,"map/v131/game.g33p",release131::pages,release131::raw,release131::bytes,release131::hash);
 for(string prefix:{"refine","sublevel","lower"})readEvidence(prefix);
 printf("available=%zu\n",evidence.size());
 vector<Proposal> extra;ofstream gaps(folder130+"audit.csv");
 gaps<<"page,w,m,cap,found,link,new_page\n";
 int added=0,changed=0,tighter=0,continued=0,improved=0,direct=0,engine=0,newPages=0;
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto&r=rows[i];bool fresh=v.id>=book.entries.size()||!book.entries[v.id];
  Page old{};if(!fresh)old=book.page(v.id);else newPages++;
  for(int w=0;w<225;w++)if(r.cap[w]){
   int cap=r.cap[w],m=r.m[w];
   if(!fresh){
    require(old.cap[w]>=cap);
    improved+=old.cap[w]>cap;
    if(m==old.move[w]){
     tighter+=cap<old.cap[w];if(!r.link[w]||old.link[w])continue;
     continued++;
    }else changed++;
   }else added++;
   Board b=v.b;b[w]=8;b[m]=1;
   int found=evidence[canonical(b)];
   if(won(b,m)){require(cap==v.ply+2);direct++;}
   else if(found&&found<=cap)engine++;
   else{
    gaps<<v.id<<","<<pt(w)<<","<<pt(m)<<","<<cap<<","<<found<<","<<!!r.link[w]<<","<<fresh<<"\n";
    extra.push_back({v.b,w,m,cap,v.ply+2,!!r.link[w]});
   }
  }
 }
 require(added+changed+continued==extra.size()+direct+engine);
 printf("new_pages=%d new_entries=%d changed_black=%d continued=%d improved_same_black=%d improved_total=%d\n",newPages,added,changed,continued,tighter,improved);
 printf("fixed_rapfi=%d five=%d extra=%zu\n",engine,direct,extra.size());
 ofstream out(folder130+"actual.tmp",ios::binary);if(!extra.empty())save130(out,1,extra);
 require(out&&gaps);
}
