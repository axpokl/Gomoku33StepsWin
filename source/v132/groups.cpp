#include "current.hpp"
#include "../game/defaults127.hpp"
#include "../../map/v131/release.hpp"
int main(){
 loadCurrent();
 Book prior;openCompactData(prior,"map/v131/game.g33p",release131::pages,release131::raw,release131::bytes,release131::hash);
 const string dir="map/v132/";
 defaults127::view.load("map/v132/view.g33f",release132::pages);require(defaults127::view.ready);
 auto root=book.page(0),oldRoot=prior.page(0);
 // Compare complete opening subgraphs. Page counts overlap across openings.
 vector<int> order;for(string label:{"h4","e5","f5","g5","h5","f6","g6","h6","g7","h7","a1","b3","h1","a2"})order.push_back(z(label));
 for(int w=0;w<225;w++)if(w!=112)order.push_back(w);
 map<pair<int,int>,int> limits;
 ifstream file(dir+"matched_entries.csv");string line;require(getline(file,line));
 while(getline(file,line)){
  auto a=split(line);
  if(a[1]=="white"&&(a[2]=="2"||a[2]=="4"))limits[{stoi(a[3]),z(a[4])}]=stoi(a[6]);
 }
 ofstream summary(dir+"openings.csv"),gaps(dir+"defenses.csv");
 summary<<"white2,black3,points,wl,v131,v132,main4,default4,shortened4,over_wl2,at_maximum4,reachable_pages,leaf_entries\n";
 gaps<<"white2,black3,white4,old_black5,black5,wl2,wl4,v131,v132,shared,at_maximum\n";
 set<int> visited;vector<bool> reach(all.size());reach[0]=true;
 int n=0,improved=0,entryGain=0,unlisted=0,changed=0;
 for(int z2:order){
  int id=root.link[z2]/8;if(!visited.insert(id).second)continue;
  int w2=limits[{0,z2}],best=root.cap[z2],t=root.link[z2]%8;require(root.link[z2]==oldRoot.link[z2]&&root.move[z2]==oldRoot.move[z2]&&best<=oldRoot.cap[z2]);
  auto p=book.page(id),before=prior.page(id);
  int same=0,primary=0,atMax=0,over=0,better=0,amount=0;
  for(int z=0;z<225;z++)if(root.link[z]/8==id){
   require(root.cap[z]==best&&limits[make_pair(0,z)]==w2);amount++;
  }
  for(int w=0;w<225;w++)if(p.cap[w]){
   int goal=limits[{id,w}];bool shared=defaults127::view.covered(id,w);
   require(p.cap[w]<=before.cap[w]&&p.cap[w]<=best);same+=shared;primary+=!shared;
   atMax+=p.cap[w]==best;over+=w2&&p.cap[w]>w2;
   bool improved4=p.cap[w]<before.cap[w];
   better+=improved4;unlisted+=improved4&&!goal;changed+=before.move[w]!=p.move[w];
   gaps<<pt(z2)<<","<<pt(root.move[z2])<<","<<pt(transform(t,w))<<","<<pt(transform(t,before.move[w]))<<","<<pt(transform(t,p.move[w]))<<","<<(w2?to_string(w2):"")<<","<<(goal?to_string(goal):"")<<","<<int(before.cap[w])<<","<<int(p.cap[w])<<","<<shared<<","<<(p.cap[w]==best)<<"\n";
  }
  require(same+primary==222&&atMax);
  vector<int> queue{seen[id]};vector<bool> touched(all.size());touched[queue[0]]=true;int leaves=0;
  for(int j=0;j<queue.size();j++){
   int index=queue[j];auto&v=all[index];reach[index]=true;
   auto moves=book.page(v.id);require(v.upper<=best);
   for(int w=0;w<225;w++)if(moves.cap[w]){
    int l=moves.link[w];if(!l){leaves++;continue;}
    int next=seen.at(l/8);if(!touched[next]){touched[next]=true;queue.push_back(next);}
   }
  }
  summary<<pt(z2)<<","<<pt(root.move[z2])<<","<<amount<<","<<(w2?to_string(w2):"")<<","<<int(oldRoot.cap[z2])<<","<<best<<","<<primary<<","<<same<<","<<better<<","<<(w2?to_string(over):"")<<","<<atMax<<","<<queue.size()<<","<<leaves<<"\n";
  n+=amount;improved+=amount*(best<oldRoot.cap[z2]);entryGain+=better;
 }
 require(n==224&&visited.size()==35&&count(reach.begin(),reach.end(),true)==all.size()&&summary&&gaps);
 printf("classes=%zu points=%d improved=%d shorter_white4=%d no_wl4_limit=%d changed_black5=%d all_pages=%zu\n",visited.size(),n,improved,entryGain,unlisted,changed,all.size());
}
