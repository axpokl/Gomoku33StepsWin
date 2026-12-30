#include "../v127/positions.hpp"
#include "../v127/transfer.hpp"
struct Via128{int from=-1,w=-1,m=-1,t=0;};
vector<Via128> prev128;
int main(){
 loadPositions();prev128.resize(all.size());
 for(int i=0;i<all.size();i++){
  auto p=book.page(all[i].id);
  for(int w=0;w<225;w++)if(p.link[w]){
   int l=p.link[w],j=seen.at(l/8);if(prev128.at(j).from<0)prev128[j]={i,w,p.move[w],l%8};
  }
 }
 ofstream summary("map/v128/examples.csv");summary<<"page,local_white,local_black,path,total\n";
 auto path=[&](int id,int w,int m){
  int i=seen.at(id);auto p=book.page(id);vector<Via128> steps;
  for(int j=i;j;){auto s=prev128[j];require(s.from>=0);steps.push_back(s);j=s.from;}
  reverse(steps.begin(),steps.end());State s;s.play(112);
  string line="h8";for(auto&step:steps){
   int a=s.frame[step.w],b=s.frame[step.m];
   s.play(a);require(s.expected==b);s.play(b);line+=" "+pt(a)+" "+pt(b);
  }
  require(s.parent==id);for(int a=0;a<225;a++)require(s.board[s.frame[a]]==all[i].b[a]);
  if(w>=0)line+=" "+pt(s.frame[w]);
  if(m>=0)line+=" "+pt(s.frame[m]);
  return line;
 };
 for(auto [id,x]:vector<pair<int,string>>{{424,"h7"},{133135,"h7"},{133135,"c6"}}){
  int w=z(x);auto p=book.page(id);int m=p.move[w];string seq=path(id,w,m);
  printf("page=%d white=%s move=%s path=%s cap=%d\n",id,x.c_str(),pt(m).c_str(),seq.c_str(),int(p.cap[w]));
  summary<<id<<","<<x<<","<<pt(m)<<","<<seq<<","<<int(p.cap[w])<<"\n";
 }
 ifstream file("map/v128/matched_positions.csv");string line;require(getline(file,line));
 ofstream gaps("map/v128/slower_paths.csv");gaps<<"source,kind,ply,original,book,excess,page,path,reply\n";
 int count=0;
 while(getline(file,line)){
  auto a=split(line);if(stoi(a[6])<=0)continue;
  int id=stoi(a[10]),w=a[11].empty()?-1:z(a[11]),m=a[12].empty()?-1:z(a[12]);
  string seq=path(id,w,m),reply;
  if(m<0&&w>=0){string after=path(id,w,book.page(id).move[w]);reply=after.substr(seq.size()+1);}
  gaps<<a[0]<<","<<a[1]<<","<<a[2]<<","<<a[3]<<","<<a[5]<<","<<a[6]<<","<<id<<","<<seq<<","<<reply<<"\n";count++;
 }
 require(gaps&&count==4741);
 // Test a real empty move directly as a separate check on the lone counterexample.
 int id=133135;auto&v=all[seen[id]];auto p=book.page(id);
 auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;fill(q,v.b,1);
 Set127 free;for(int x=0;x<225;x++)if(!v.b[x])free.set(x);
 int passed=0,supported=0;
 ofstream out("map/v128/trial.csv");out<<"black,total,order,kind,nodes,us,restored_within_original_limit\n";
 for(int m=0;m<225;m++)if(free[m]){
  int high=-1;Tested127 best;int order=-1;
  for(int o:{0,1,2,3,4,5,6,7,48,64,80,128,144,192}){
   auto a=solve127(q,m,9,17,free,o);if(!a.total)continue;
   int n=0;for(int w=0;w<225;w++)n+=a.valid[w]&&p.cap[w]>=a.total;
   if(n>high){high=n;best=a;order=o;}
  }
  if(high>=0){
   out<<pt(m)<<","<<best.total<<","<<order<<","<<best.kind<<","<<best.nodes<<","<<best.us<<","<<high<<"\n";
   passed++;supported=max(supported,high);
  }
 }
 printf("paths=%d exception_pass_to17=%d most_restored=%d\n",count,passed,supported);
}
