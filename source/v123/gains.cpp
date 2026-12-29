#ifdef WL_CHECK
#include "../v124wl/gains.hpp"
#elif defined(ADAPT_CHECK)
#include "../v124/plans.hpp"
#else
#define TEMPLATE_LIB
#include "default.cpp"
// Re-materialize only A1 lines which cross a white2 deadline in the positive direction.
vector<int> nextId;
int linkCount=0,seenLeaves=0;
map<tuple<int,int,int,int,int>,int> memoOut;
int includePart(tactics::Engine&q,int id,int hole,int added,int goal,int only=-1){
 auto key=make_tuple(id,hole,added,goal,only);
 if(memoOut.count(key))return memoOut.at(key);
 const auto&r=lines.at(id);Board b=r.b;
 if(hole>=0){require(b[hole]==8);b[hole]=0;}
 if(added>=0){require(!b[added]);b[added]=8;}
 int high=0;
 fill(q,b,1);
 for(int w=0;w<225;w++)if(!b[w]&&(only<0||only==w)){
  int v=w,h=hole,x=added;if(w==hole){require(added>=0);v=added;h=x=-1;}
  require(r.cap[v]);int m=r.move[v],l=r.link[v],d=r.ply+2,val=0;
  require(m!=w&&!b[m]);b[w]=8;require(!won(b,w));b[w]=0;
  if(l){
   fill(q,b,-1);
   const auto&child=lines.at(l/8);int nh=h<0?-1:inv[l%8][h],nx=x<0?-1:inv[l%8][x];
   for(int j=0;j<225;j++){
    int z=transform(l%8,j);
    require((j==nh?0:j==nx?8:child.b[j])==(z==w?8:z==m?1:b[z]));
   }
   val=includePart(q,l/8,nh,nx,goal);
   fill(q,b,1);linkCount++;
  }else{
   q.update(w,8);q.update(m,1);
   for(int n=0;n<3&&!val;n++)val=testWin(q,d,min(goal,int(r.cap[v])+2),r.order[v],true).total;
   require(val);q.update(m,-1);q.update(w,-8);seenLeaves++;
  }
  nextId.push_back(l);addTask(b,id,w,m,d,val,goal,l?-1:r.order[v]);high=max(high,val);
 }
 fill(q,b,-1);require(high&&high<=goal);return memoOut[key]=high;
}
void prepareOuter(){
 tactics::init();cert::init();loadTrial();for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 auto root=book.page(0);int start=root.link[0]/8,t=root.link[0]%8;
 collect(ix.at(start));known.clear();worklist.clear();incoming=0;
#ifdef KEEP_ENTRIES
 edges123.clear();
#endif
 auto ptr=make_unique<tactics::Engine>();
#ifdef SWAP_CHECK
 // The white4/black5 edge is a real parent too. Verify its board in
 // physical coordinates and require a full set of all 220 white6 moves.
 ifstream rows(dest+"probe.csv");string line;require(getline(rows,line));
 int slots=0;
 while(getline(rows,line)){
  auto c=split(line);int d=stoi(c[9]);if(!d)continue;
  int w=z(c[0]),b=z(c[1]),v=z(c[2]),goal=stoi(c[3]),id=stoi(c[4]),h=stoi(c[5]),x=stoi(c[6]),t=stoi(c[7]),m=z(c[8]);
  require(root.move[w]==b&&m!=v&&m!=w&&m!=b&&m!=112);
  collect(ix.at(id));auto row=lines.at(id).b;
  require(row[h]==8&&!row[x]);row[h]=0;row[x]=8;
  Board actual{};actual[w]=actual[v]=8;actual[b]=actual[m]=actual[112]=1;
  for(int j=0;j<225;j++)require(actual[transform(t,j)]==row[j]);
  int val=includePart(*ptr,id,h,x,goal);
  nextId.push_back(id*8+t);actual[v]=actual[m]=0;
  addTask(actual,4000000+w,v,m,5,val,goal,-1);linkCount++;slots++;
 }
 int f=0;for(auto&t:worklist)f+=t.terminal;
 printf("swaps=%d edges=%d internal=%d leaves=%d unique=%zu terminal=%d need_rapfi=%zu\n",slots,incoming,linkCount,seenLeaves,worklist.size(),f,worklist.size()-f);
#else
 ifstream in(dest+"outer_plan.csv");string line;require(getline(in,line));auto ref=read("v87.csv");
 ofstream out(dest+"gains.csv");out<<"white2,black3,white4,black5,target,old_total,new_total,frame\n";int n=0;
 while(getline(in,line)){
  auto c=split(line);if(c[6]!="A1")continue;
  int w=z(c[0]),black=z(c[1]),z4=z(c[2]),black5=z(c[3]),a=stoi(c[5]),goal=ref[0].cap[w];
  int link=root.link[w],k=ix.at(link/8),old=values[k][inv[link%8][z4]];require(black==root.move[w]);
  if(old<=goal)continue;
  int x=inv[t][inv[a][w]],hole=inv[t][0],v=inv[t][inv[a][z4]];
  require(black==transform(a,root.move[0])&&black5==transform(a,transform(t,lines.at(start).move[v==hole?x:v])));
  int val=includePart(*ptr,start,hole,x,goal,v);
  out<<c[0]<<","<<c[1]<<","<<c[2]<<","<<c[3]<<","<<goal<<","<<old<<","<<val<<","<<a<<"\n";n++;
 }
 int five=0;for(auto&t:worklist)five+=t.terminal;
 printf("gains=%d edges=%d internal=%d leaves=%d unique=%zu terminal=%d need_rapfi=%zu\n",n,incoming,linkCount,seenLeaves,worklist.size(),five,worklist.size()-five);
#endif
}
#ifndef OUTER_CHECK
int main(){prepareOuter();}
#endif
#endif
