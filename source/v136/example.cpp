
#include "tasks.hpp"
#include <functional>
// Export one accepted expansion as real white points in the incoming orientation.
// Rebuild the legal path, then require every continuation at every explicit page.
const string results135="map/v136/";
int main(int argc,char**argv){
 require(argc==2);start130();
 int task=stoi(argv[1]);

 auto record=[&](string file,int column){
  ifstream input(results135+file);string line;require(getline(input,line));
  while(getline(input,line)){
      line.erase(remove(line.begin(),line.end(),'"'),line.end());
   auto c=split(line);if(stoi(c[column])==task)return c;
  }
  throw runtime_error("missing approved task");
 };
 auto state=record("accepted.csv",0);
 int round=stoi(state[1]);
 require(round>=6&&round<=7&&stoi(state[9])>=0);
 string route=task<=25167?record("round"+to_string(round)+"jobs.csv",0)[2]:"";
 if(route.empty()){
  ifstream in(results135+"inherited.csv");string line;require(getline(in,line));
  int ix=24354;
  while(getline(in,line)){
   auto c=split(line);
   if(!stoi(c[7])&&!stoi(c[8])&&!stoi(c[6])&&++ix==task){route=c[9];break;}
  }
 }
 auto pts=split(route,' ');int start=pts.size();
 require(start%2&&pts.at(0)=="h8");
 Board b{};
 for(int i=0;i<start;i++){
  int m=z(pts[i]);require(m>=0&&m<225&&!b.at(m));b[m]=i%2?8:1;
  require(!won(b,m));
 }
 int id;vector<Proposal> proof;
 ifstream data(results135+"round"+to_string(round)+".tmp",ios::binary);
 while(get130(data,id,proof)&&id!=task){}
 require(data&&id==task);
 auto&top=proof.back();
 require(top.d==start&&top.cap==stoi(state[6])&&top.cap<=stoi(state[5]));
 Board after=top.b;after[top.w]=8;after[top.m]=1;
 int t=0;
 for(;t<8;t++){
  int x=0;
  while(x<225&&after[x]==b[transform(t,x)])x++;
  if(x==225&&transform(t,top.w)==z(pts[start-2])&&transform(t,top.m)==z(pts[start-1]))break;
 }
 require(t<8);
 map<Board,map<int,const Proposal*>> pages;
 for(int j=0;j+1<proof.size();j++){
  auto&e=proof[j];auto p=pages[e.b].emplace(e.w,&e);
  require(p.second||(p.first->second->m==e.m&&p.first->second->cap==e.cap));
 }
 int tested=0,refs=0,worst=0;
 ofstream out(results135+"example_"+to_string(task)+".csv");
 out<<"task,path,white,black,deadline,proved,kind,order,nodes,microseconds\n";
 auto engine=make_unique<tactics::Engine>();
 function<void(const Board&,string,int,int)> visit=[&](const Board&pos,string path,int d,int limit){
    Ref known(pos);
  if(!pages.count(pos)){
   require(known.i>=0&&all[known.i].upper<=limit);
   refs++;return;
  }
  auto&children=pages.at(pos);int high=0;
  require(children.size()<=225-d);
  for(int w=0;w<225;w++)if(!pos[w]){
      if(!children.count(w)){
    int cap=known.cap(w),m=known.move(w);
    require(cap&&cap<=limit&&m>=0&&m!=w&&!pos[m]);
    string wp=pt(transform(t,w)),mp=pt(transform(t,m));
    out<<task<<","<<path<<" "<<wp<<" "<<mp<<","<<wp<<","<<mp<<","<<limit<<","<<cap<<",v134,0,0,0\n";
    high=max(high,cap);refs++;continue;
   }
   auto&e=*children.at(w);Board next=pos;next[w]=8;
   require(!won(next,w)&&!next[e.m]);next[e.m]=1;
   string white=pt(transform(t,w)),black=pt(transform(t,e.m));
   string sequence=path+" "+white+" "+black;
   require(e.cap<=limit&&e.d==d+2);
   Hit h{};
   if(e.inner)visit(next,sequence,d+2,e.cap);
   else{
    h=direct130(*engine,next,d+2,e.cap);
    require(h.total>0&&h.total<=e.cap&&h.nodes<=5000&&h.us<=10000);
    tested++;
   }
   high=max(high,e.cap);
   out<<task<<","<<sequence<<","<<white<<","<<black<<","<<limit<<","<<(e.inner?e.cap:h.total)<<","<<(e.inner?"branch":h.kind==1?"five":h.kind==2?"vcf":"vct")<<","<<h.order<<","<<h.nodes<<","<<h.us<<"\n";
  }
  require(high<=limit);
  worst=max(worst,high);
 };
 visit(after,route,start,top.cap);
 printf("v134_refs=%d\n",refs);
 require(tested==stoi(state[8])&&refs==stoi(state[9])&&worst<=top.cap&&out);
 printf("task=%d route=%s pages=%zu tactical=%d upper=%d\n",task,route.c_str(),pages.size(),tested,worst);
}




