#include "current.hpp"
using Q128=unsigned long long;
struct Entry128{unsigned ref;unsigned short tag;Byte t,cap;};
int rot128[8][225];
Q128 salts[9][225][8];
vector<Board> moves;
int main(){
 loadCurrent();
 for(int t=0;t<8;t++)for(int j=0;j<225;j++){
  int v=rot128[t][j]=transform(t,j);
  for(int c:{1,8})salts[c][j][t]=cert::mix(c*4096+v);
 }
 moves.resize(all.size());
 vector<Key> keys;keys.reserve(all.size());
 for(int i=0;i<all.size();i++){
  auto p=book.page(all[i].id);for(int w=0;w<225;w++)moves[i][w]=p.move[w];keys.push_back(canonical(all[i].b));
 }
 sort(keys.begin(),keys.end());auto end=unique(keys.begin(),keys.end());int up=end-keys.begin();
 printf("parents=%zu unique_parents=%d duplicate_parents=%d\n",all.size(),up,int(all.size())-up);
 ofstream bad("map/v133/aliases.csv"),tab("map/v133/duplicates.csv");
 bad<<"reason,page,white,move,cap,other_page,other_white,other_move,other_cap\n";
 tab<<"after,ply,entries,unique,duplicates,changed_bound_vs_first,non_equivalent_response_vs_first,parent_also_leaf\n";
 long long n[2][6]{},mixed[2]{};set<Key> overlap;
 for(int which=0;which<2;which++){
  int next=0;
  for(int ply=1;ply<=all.back().ply;ply+=2){
   int first=next;while(next<all.size()&&all[next].ply==ply)next++;
   unsigned size=1;while(size<(next-first)*(225-ply)*1.35)size*=2;
   vector<Entry128> table(size);
   int total=0,num=0,over=0,conflicts=0,collide=0;
   for(int i=first;i<next;i++){
    auto&u=all[i];auto p=book.page(u.id);Q128 hash[8]{};
    for(int j=0;j<225;j++)if(u.b[j])for(int t=0;t<8;t++)hash[t]^=salts[u.b[j]][j][t];
    for(int w=0;w<225;w++)if(p.cap[w]&&(!which||!p.link[w])){
     ++total;int m=p.move[w];Q128 key=~0ULL;int orient=0;
     for(int t=0;t<8;t++){Q128 v=hash[t]^salts[8][w][t]^(which?salts[1][m][t]:0);if(v<key)key=v,orient=t;}
     for(unsigned k=cert::mix(key)&(size-1);;k=(k+1)&(size-1)){
      auto&e=table[k];if(!e.ref){e.ref=i*225+w+1;e.tag=key>>48;e.cap=p.cap[w];e.t=0;num++;break;}
      if(e.tag!=key>>48)continue;
      int r=e.ref-1,j=r/225,x=r%225,b=moves[j][x];auto&v=all[j];
      bool same=false,agree=false;
      for(int t=0;t<8;t++){
       bool equal=true;
       for(int a=0;a<225;a++){
        int z=rot128[t][a];int c=a==x?8:(which&&a==b?1:v.b[a]);int d=z==w?8:(which&&z==m?1:u.b[z]);if(c!=d){equal=false;break;}
       }
       if(equal){
        same=true;if(which||rot128[t][b]==m){agree=true;break;}
       }
      }
      if(!same)continue;
      if(!agree||e.cap!=p.cap[w]){
       if(!agree)conflicts++;
       if(e.cap!=p.cap[w]){over++;if(!e.t)mixed[which]++;e.t=1;}
       if(!agree||over<=1000)bad<<(!agree?"response":which?"leaf_cap":"white_cap")<<","<<u.id<<","<<pt(w)<<","<<pt(m)<<","<<int(p.cap[w])<<","<<v.id<<","<<pt(x)<<","<<pt(b)<<","<<int(e.cap)<<"\n";
      }
      break;
     }
    }
   }
   if(which)for(int j=next;j<all.size()&&all[j].ply==ply+2;j++){
    auto&v=all[j];Q128 hash[8]{};
    for(int x=0;x<225;x++)if(v.b[x])for(int t=0;t<8;t++)hash[t]^=salts[v.b[x]][x][t];
    auto key=*min_element(hash,hash+8);
    for(unsigned k=cert::mix(key)&(size-1);;k=(k+1)&(size-1)){
     auto&e=table[k];if(!e.ref)break;if(e.tag!=key>>48)continue;
     int r=e.ref-1,i=r/225,w=r%225,m=moves[i][w];
     Board b=all[i].b;b[w]=8;b[m]=1;if(canonical(b)==canonical(v.b)){printf("overlap parent=%d leaf=%d,%s\n",v.id,all[i].id,pt(w).c_str());collide++;overlap.insert(canonical(v.b));break;}
    }
   }
   int result[]={total,num,total-num,over,conflicts,collide};
   tab<<(which?"black_leaf":"white")<<","<<ply+which+1;
   for(int j=0;j<6;j++){tab<<","<<result[j];n[which][j]+=result[j];}tab<<endl;
  }
  require(next==all.size());
  tab<<(which?"black_leaf":"white")<<",all";for(auto a:n[which])tab<<","<<a;tab<<endl;
  printf("after=%s entries=%lld unique=%lld duplicates=%lld different_cap=%lld conflicts=%lld parent_also_leaf=%lld\n",which?"black_leaf":"white",n[which][0],n[which][1],n[which][2],n[which][3],n[which][4],n[which][5]);
 }
 printf("different_cap_classes_white=%lld different_cap_classes_leaf=%lld shared_parent_leaf_classes=%zu total_distinct_black=%lld\n",mixed[0],mixed[1],overlap.size(),up+n[1][1]-(long long)overlap.size());
 bad.flush();tab.flush();require(tab&&bad&&n[0][0]>n[1][0]&&up==all.size()&&!mixed[0]&&!mixed[1]&&!n[0][4]&&overlap.empty());
}
