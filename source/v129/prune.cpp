#include "base.hpp"
unordered_map<Key,int,Hash> known129,tighter;
Filter relevant;
ofstream changes,folds;
int main(){
 loadPositions();init129();rows.resize(all.size());known129.reserve(all.size());
 changes.open(base129+"pruning.csv");changes<<"page,white,black,old,new,old_page,new_page\n";
 folds.open(base129+"folds.csv");folds<<"page,ply,prior,bound,former_leaf,folded\n";
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto&r=rows[i];r.get(i);
  auto ins=known129.emplace(canonical(v.b),i);
  if(ins.second)relevant.add(v.b);
  else{r.rep=ins.first->second;r.frame=orientation(all[r.rep].b,v.b);}
 }
 printf("parents=%zu unique=%zu\n",rows.size(),known129.size());
 ifstream input("map/v128/aliases.csv");string line;require(getline(input,line));
 while(getline(input,line)){
  auto c=split(line);if(c[0]!="leaf_cap")continue;
  int i=seen.at(stoi(c[1])),w=z(c[2]);auto b=all[i].b;int m=rows[i].m[w];
  require(m==z(c[3])&&rows[i].cap[w]==stoi(c[4]));b[w]=8;b[m]=1;
  int n=min(stoi(c[4]),stoi(c[8]));int &best=tighter[canonical(b)];if(!best||n<best)best=n;relevant.add(b);
 }
 require(tighter.size()==181);
 int found=0,overlap=0;
 // Resolve every incoming position, including terminals reached by a
 // different move order. Only exact equality can create a shared link.
 for(int i=0;i<all.size();i++){
  auto&u=all[i];auto&r=rows[i];Finger h(u.b);
  for(int w=0;w<225;w++)if(r.cap[w]){
   int m=r.m[w];int &l=r.link[w];if(l){
    auto &child=rows[seen[l/8]];l=8*all[child.rep].id+compose[l%8][child.frame];continue;
   }
   if(!relevant.has(h.key(w,m)))continue;
   Board b=u.b;b[w]=8;b[m]=1;auto key=canonical(b);
   auto best=tighter.find(key);if(best!=tighter.end()&&r.cap[w]>best->second){r.cap[w]=best->second;found++;}
   auto it=known129.find(key);if(it==known129.end())continue;
   int j=it->second;auto&c=rows[j];
   if(!c.leaf)overlap++;
   if(!c.leaf||r.cap[w]<c.leaf)c.leaf=r.cap[w];
   l=all[j].id*8+orientation(all[j].b,b);
  }
 }
 printf("overlap=%d leaf_tighter=%d\n",overlap,found);require(overlap==2940);
 int limit=all.size(),converted=0,linked=0,pruned=0,lower=0,advanced=0;
 for(int d=27;d>=1;d-=2){
  int end=limit;while(limit&&all[limit-1].ply==d)limit--;
  for(int i=limit;i<end;i++)if(rows[i].rep==i){
   auto&r=rows[i];auto p=book.page(all[i].id);r.high=0;
   for(int w=0;w<225;w++)if(r.cap[w]){
    if(int l=r.link[w]){
     auto&c=rows[seen.at(l/8)];require(c.rep==seen.at(l/8));
     if(c.fold){r.link[w]=0;r.cap[w]=c.fold;converted+=bool(p.link[w]);}
     else{r.cap[w]=c.high;linked+=!p.link[w];}
    }
    if(r.cap[w]<p.cap[w]){
     lower++;changes<<all[i].id<<","<<pt(w)<<","<<pt(r.m[w])<<","<<int(p.cap[w])<<","<<int(r.cap[w])<<","<<p.link[w]/8<<","<<r.link[w]/8<<"\n";
    }
    require(r.cap[w]<=p.cap[w]);r.high=max(r.high,int(r.cap[w]));
   }
   advanced+=r.high<all[i].upper;
  }
  if(d>1)parallel129(limit,end,[&](int i,tactics::Engine&q,int){
   auto&r=rows[i];if(r.rep!=i)return;
   int lim=r.leaf?min(r.leaf,r.high):r.high;
   if(r.leaf&&r.leaf<=r.high){r.fold=r.leaf;return;}
   fill(q,all[i].b,1);q.order=0;
   auto result=testWin(q,d,lim,0,false);
   fill(q,all[i].b,-1);
   if(result.total)r.fold=result.total;
  });
  int cnt=0;
  for(int i=limit;i<end;i++)if(rows[i].fold||rows[i].leaf){
   auto&r=rows[i];cnt+=!!r.fold;pruned+=!!r.fold;
   folds<<all[i].id<<","<<d<<","<<all[i].upper<<","<<r.high<<","<<r.leaf<<","<<r.fold<<"\n";
  }
  printf("ply=%d folded=%d\n",d,cnt);
 }
 printf("fold_candidates=%d link_to_leaf=%d leaf_to_link=%d improved_edges=%d lower_page_bounds=%d\n",pruned,converted,linked,lower,advanced);
 storeRows("pruned");
}
