#include "base.hpp"
struct Upgrade{Board after;int move,cap,source;};
unordered_map<Key,Upgrade,Hash> white129;
unordered_map<Key,int,Hash> black129;
Filter whiteFilter,blackFilter;
int main(){
 readRows("pruned");
 ifstream rr(base129+"rapfi.csv"),tasks(base129+"candidates.csv"),mp(base129+"mapping.csv");
 string line;require(getline(rr,line)&&getline(tasks,line)&&getline(mp,line));
 vector<vector<string>> answers;
 while(getline(rr,line))answers.push_back(split(line));
 int reject=0,accepted=0;
 while(getline(tasks,line)){
  auto c=split(line);int src=stoi(c[0]),id=stoi(c[1]),w=stoi(c[2]),m=stoi(c[3]),d=stoi(c[4]),cap=stoi(c[5]);
  auto&v=all.at(seen.at(id));Board b=v.b;require(v.ply+2==d&&!b[w]&&!b[m]&&w!=m);
  for(int x=0;x<225;x++)require(b[x]==c.at(8).at(x)-'0');
  require(getline(mp,line));auto a=split(line);require(stoi(a[0])==src);
  auto&ev=answers.at(stoi(a[1]));require(ev[0]==a[1]&&stoi(ev[4])==d&&stoi(ev[5])<=cap);
  if(stoi(ev[11])!=1){reject++;continue;}
  b[w]=8;b[m]=1;
  if(won(b,m))require(ev[7]=="five");
  else require(stoi(ev[8])>d&&stoi(ev[8])<=cap&&ev[7]=="-M"+to_string(stoi(ev[8])-d));
  accepted++;
  int&best=black129[canonical(b)];if(!best||cap<best)best=cap;blackFilter.add(b);
  if(stoi(c[7])){
   b[m]=0;whiteFilter.add(b);require(white129.emplace(canonical(b),Upgrade{b,m,cap,src}).second);
  }
 }
 require(mp.peek()==EOF);printf("accepted=%d rejected=%d white_changes=%zu black_bounds=%zu\n",accepted,reject,white129.size(),black129.size());
 ofstream applied(base129+"edits.csv");applied<<"page,white,prior_black,new_black,prior_cap,new_cap,former_link,new_link\n";
 int changed=0,tightened=0,relinked=0,parents=0;
 // Propagate the exact same black strategy through every orientation and
 // move order, then update all maxima. A target is a verified terminal.
 for(int i=int(all.size())-1;i>=0;i--){
  auto&r=rows[i];auto&v=all[i];Finger h(v.b);int oldhi=r.high;r.high=0;
  for(int w=0;w<225;w++)if(r.cap[w]){
   int m=r.m[w],old=m,prior=r.cap[w],l=r.link[w],oldl=l;
   if(whiteFilter.has(h.key(w))){
    Board b=v.b;b[w]=8;auto it=white129.find(canonical(b));
    if(it!=white129.end()){
     auto&u=it->second;int t=orientation(u.after,b);
     m=rot[t][u.move];require(m!=w&&!v.b[m]&&u.cap<prior);
     changed++;r.m[w]=m;
    }
   }
   if(blackFilter.has(h.key(w,m))){
    Board b=v.b;b[w]=8;b[m]=1;auto it=black129.find(canonical(b));
    if(it!=black129.end()){
     r.cap[w]=min(int(r.cap[w]),it->second);l=r.link[w]=0;
    }
   }
   if(l){require(old==m);r.cap[w]=rows.at(seen.at(l/8)).high;}
   require(r.cap[w]<=prior&&(m==old||(!l&&r.cap[w]<prior)));
   if(r.cap[w]<prior||old!=m||oldl!=l){
    tightened+=r.cap[w]<prior;relinked+=oldl!=l;
    applied<<v.id<<","<<pt(w)<<","<<pt(old)<<","<<pt(m)<<","<<prior<<","<<int(r.cap[w])<<","<<oldl<<","<<l<<"\n";
   }
   r.high=max(r.high,int(r.cap[w]));
  }
  require(r.high<=oldhi);parents+=r.high<oldhi;v.upper=r.high;
 }
 printf("changed=%d tighter=%d parent_to_leaf=%d lower_parents=%d\n",changed,tightened,relinked,parents);
 storeRows("next");
}
