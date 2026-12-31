#include "plan.hpp"
// Every proposal comes from a closed tree. An existing page may supply
// omitted replies only if their already proved caps are tight enough.
struct Pick {int i=0,w=0,m=0,cap=0,src=0;};
struct End130{int page=-1,leaf=0,source=0;};
unordered_map<Key,Pick,Hash> choices;
unordered_map<Key,End130,Hash> endings;
Filter whiteFilter,blackFilter;
int newId=2500000;
int findPage(const Board&b,int d){
 auto it=lookup130.emplace(canonical(b),all.size());
 if(!it.second)return it.first->second;
 while(seen.at(newId)>=0)++newId;int i=seen[newId]=all.size();
 all.push_back({b,newId++,d,33});rows.emplace_back();return i;
}
void terminal(const Board&b,int cap,bool inner,int src){
 auto&x=endings[canonical(b)];blackFilter.add(b);
 if(!inner&&(!x.leaf||x.leaf>cap)){x.leaf=cap;x.source=src;}
}
void propose(int i,int w,int m,int d,bool inner,int src){
 auto b=all[i].b;require(!b[w]&&!b[m]&&w!=m&&d>=all[i].ply+2&&d%2);
 b[w]=8;whiteFilter.add(b);auto &pick=choices[canonical(b)];
 if(!pick.cap||d<pick.cap||(d==pick.cap&&src==0&&pick.src))pick={i,w,m,d,src};
 b[m]=1;terminal(b,d,inner,src);
}
int main(int argc,char**argv){
 start130();int n=all.size(),groups=0,added=0;set<int> exclude;ifstream skip(folder130+"exclude.txt");int src;
 while(skip>>src)exclude.insert(src);
 for(int a=1;a<argc;a++){
  ifstream data(folder130+string(argv[a])+".tmp",ios::binary);require(data);
  vector<Proposal> lines;
  while(get130(data,src,lines)){
   if(exclude.count(src))continue;
   for(auto&p:lines){
    int i=findPage(p.b,p.d-2);int t=orientation(p.b,all[i].b);
    propose(i,rot[t][p.w],rot[t][p.m],p.cap,p.inner,src);
   }
   groups++;added+=lines.size();
  }
 }
 require(groups>0);printf("batches=%d proposals=%d added_pages=%zu white=%zu\n",groups,added,rows.size()-n,choices.size());
 // The choice for every transposition has to be no worse than the
 // previous strategy. Prefer it on a tie. Compare real stone sets.
 for(int i=0;i<n;i++){
  auto&v=all[i];auto&r=rows[i];Finger h(v.b);
  for(int w=0;w<225;w++)if(r.cap[w]&&whiteFilter.has(h.key(w))){
   auto b=v.b;b[w]=8;if(!choices.count(canonical(b)))continue;
   propose(i,w,r.m[w],r.cap[w],!!r.link[w],0);
  }
 }
 for(auto&item:endings){
  auto it=lookup130.find(item.first);if(it!=lookup130.end())item.second.page=it->second;
 }
 int changed=0,better=0;
 struct RefEnd{int i,w;End130*e;};vector<RefEnd> affected;
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto&r=rows[i];Finger h(v.b);
  for(int w=0;w<225;w++)if(!v.b[w]){
   if(whiteFilter.has(h.key(w))){
    auto b=v.b;b[w]=8;auto it=choices.find(canonical(b));
    if(it!=choices.end()){
     auto&p=it->second;auto orig=all[p.i].b;orig[p.w]=8;
     int t=orientation(orig,b),m=rot[t][p.m];
     if(i<n){
      require(p.cap<=r.cap[w]);
      if(p.cap==r.cap[w]&&p.src==0&&m!=r.m[w]){
       auto old=b;old[r.m[w]]=1;auto test=b;test[m]=1;if(canonical(old)==canonical(test))m=r.m[w];
      }
      changed+=m!=r.m[w];better+=p.cap<r.cap[w];
     }
     r.m[w]=m;r.cap[w]=p.cap;r.link[w]=0;
    }
   }
   int m=r.m[w];require(r.cap[w]&&!v.b[m]&&m!=w);
   if(blackFilter.has(h.key(w,m))){
    auto b=v.b;b[w]=8;b[m]=1;auto it=endings.find(canonical(b));if(it==endings.end())continue;
    auto&e=it->second;
    if(i<n){
     auto old=book.page(v.id);
     if(!old.link[w]&&old.move[w]==m&&(!e.leaf||old.cap[w]<e.leaf)){
      e.leaf=old.cap[w];e.source=0;
     }
    }
    affected.push_back({i,w,&e});
   }
  }
 }
 printf("changed=%d tighter=%d touched=%zu\n",changed,better,affected.size());
 for(auto&a:affected){
  auto&r=rows[a.i];auto&e=*a.e;int j=e.page,w=a.w;
  if(j<0){require(e.leaf&&e.leaf<=r.cap[w]);r.link[w]=0;r.cap[w]=e.leaf;}
  else{
   auto b=all[a.i].b;b[w]=8;b[r.m[w]]=1;rows[j].leaf=e.leaf;
   r.link[w]=8*all[j].id+orientation(all[j].b,b);
  }
 }
 int down=0,folded=0;
 for(int ply=31;ply>=1;ply-=2)for(int i=0;i<all.size();i++)if(all[i].ply==ply){
  auto&v=all[i];auto&r=rows[i];int high=0;
  for(int w=0;w<225;w++)if(r.cap[w]){
   if(r.link[w]){
    int j=seen.at(r.link[w]/8);auto&c=rows.at(j);int cap=c.high;
    if(c.leaf&&c.leaf<=cap){cap=c.leaf;r.link[w]=0;folded++;}
    if(cap>r.cap[w])printf("bad parent=%d w=%s child=%d cap=%d expected=%d\n",v.id,pt(w).c_str(),all[j].id,cap,r.cap[w]);
    require(cap>0&&cap<=r.cap[w]);r.cap[w]=cap;
   }
   high=max(high,int(r.cap[w]));
  }
  require(high&&high<=v.upper);if(i<n&&high<v.upper)down++;v.upper=r.high=high;
 }
 markReachable129();vector<Position> ordered;vector<Row> sorted;vector<int> order;
 int oldKept=0,newKept=0;for(int i=0;i<all.size();i++)if(rows[i].keep){
  order.push_back(i);if(i<n)oldKept++;else newKept++;
 }
 stable_sort(order.begin(),order.end(),[](int i,int j){return all[i].ply<all[j].ply;});
 ordered.reserve(order.size());sorted.reserve(order.size());fill(seen.begin(),seen.end(),-1);
 for(int i:order){seen[all[i].id]=ordered.size();ordered.push_back(all[i]);sorted.push_back(rows[i]);}
 all.swap(ordered);rows.swap(sorted);
 printf("down=%d folded=%d retired=%d added=%d\n",down,folded,n-oldKept,newKept);
 storeRows("final");
}
