#include "plan.hpp"
int main(){
 start130();
 vector<int> target(all.size(),33);
 vector<Board> local(all.size());
 ifstream f("map/v133/matched_entries.csv");string line;require(getline(f,line));
 while(getline(f,line)){
  auto a=split(line);int i=seen.at(stoi(a[3])),cap=stoi(a[6]);if(cap>33)continue;
  if(a[1]=="parent")target[i]=min(target[i],cap);
  else local[i][z(a[4])]=cap;
 }
 for(int i=0;i<all.size();i++)for(int w=0;w<225;w++)if(auto l=rows[i].link[w]){
  int j=seen[l/8];require(j>i);target[j]=min({target[j],target[i],local[i][w]?int(local[i][w]):33});
 }
 // Reuse candidates from the full empty-defense run. Validate on the current board.
 ifstream in("map/v133/global.tmp",ios::binary);require(in);
 ofstream out(folder130+"short.tmp",ios::binary);
 int src,count=0;vector<Proposal> batch;
 while(get130(in,src,batch)){
  auto&v=batch.at(0);Ref r(v.b);if(r.i<0)continue;
  int w=rot[r.t][v.w],cap=r.cap(v.w);
  if(cap<=v.cap)continue;
  int goal=min(target[r.i],local[r.i][w]?int(local[r.i][w]):33);
  if((cap>goal&&v.cap<=goal)||(v.d<=11&&cap-v.cap>=8)||(v.d<=9&&cap==all[r.i].upper&&cap-v.cap>=4)){
   save130(out,++count,batch);
  }
 }
 printf("selected=%d\n",count);require(out);
}