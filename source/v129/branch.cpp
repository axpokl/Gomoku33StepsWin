#include "base.hpp"
struct Try129{Board b;int src,first,cap,d;array<int,225> reply{},total{};};

#define ROUTES_CHECK
const string resultsDir="map/v129/branch_";
void recover(){}
#define main rapfi_main
#define orientation frame129
#include "../v123/rapfi.cpp"
#undef orientation
#undef main
int findMove(Engine&e,const Board&b,int ply,int cap,int budget){
 fprintf(e.in,"INFO max_moves %d\nINFO max_node %d\nINFO time_left 50000000\nBOARD\n",cap,budget);
 int next[2]{};
 for(int n=0;n<ply;n++){
  int&x=next[n%2];while(x<225&&b[x]!=(n%2?8:1))x++;
  require(x<225);fprintf(e.in,"%d,%d,%d\n",x%15,x/15,n%2+1);x++;
 }
 fputs("DONE\n",e.in);require(!fflush(e.in));int pv=-1,length=0;char line[8192];
 for(;;){
  require(fgets(line,sizeof(line),e.out));
  int x,y;if(sscanf(line,"%d,%d",&x,&y)==2){
   int m=x+y*15;require(m>=0&&m<225&&!b[m]);
   return pv==m&&length>0&&length%2&&length+ply<=cap?m:-1;
  }
  char* ev=strstr(line," ev "),*p=strstr(line," pv ");
  if(ev&&p){
   pv=tolower(p[4])-'a'+15*(atoi(p+5)-1);length=0;
   if(sscanf(ev+4,"+M%d",&length)!=1)sscanf(ev+4,"M%d",&length);
  }
 }
}
void solveEdge(Try129&t,int w,tactics::Engine&q){
  fill(q,t.b,1);q.update(w,8);require(!q.set[40].n);
  int d=t.d+2,lim=t.cap;
  int used[225]{};
  auto attempt=[&](int m){
   if(m<0||q.board[m]||used[m]++)return;
   q.update(m,1);auto res=testWin(q,d,lim);q.update(m,-1);
   if(!res.total)return;
   t.reply[w]=m;t.total[w]=res.total;
  };
  for(int seed:{0,3,192}){
   q.order=seed;q.out.clear();q.three=true;q.cut=false;q.budget=25000;q.nodes=0;q.saved.clear();++q.epoch;
   if(q.attack(lim-d+1,nullptr)>0&&!q.out.empty()){int m=q.out[0];attempt(m);}
   if(t.total[w]||!q.cut)break;
  }
  for(int s:{4,3,2,1})for(int k=0;k<q.set[s].n&&!t.total[w];k++){
   auto holes=q.gaps(q.set[s].ids[k]);int a[5];for(int h=0;h<5-s;h++)a[h]=holes[h];
   for(int h=0;h<5-s&&!t.total[w];h++)attempt(a[h]);
  }
  for(int m=0;m<225&&!t.total[w];m++)attempt(m);
  q.update(w,-8);fill(q,t.b,-1);

}
struct Branch{
 Try129 t;array<int,225> child{};
};
vector<Branch> tree[12];
bool build129(int i,Try129 t,tactics::Engine&q,Engine&e){
 auto&tree129=tree[i];int curr=tree129.size();if(curr>=48||t.d>=19)return false;
 tree129.push_back({t});auto&s=tree129[curr];
 for(int w=0;w<225;w++)if(!t.b[w]&&!s.t.total[w])solveEdge(s.t,w,q);
 for(int w=0;w<225;w++)if(!t.b[w]&&!s.t.total[w]){
  Board b=t.b;b[w]=8;int m=-1;
  for(int n:{20000,200000,2400000}){m=findMove(e,b,t.d+1,t.cap,n);if(m>=0)break;}
  if(m<0){printf("trial=%d ply=%d white=%s unresolved\n",i,t.d+1,pt(w).c_str());return false;}
  b[m]=1;Try129 child;child.src=t.src;child.b=b;child.d=t.d+2;child.first=m;child.cap=t.cap;
  s.child[w]=tree129.size();s.t.reply[w]=m;
  if(!build129(i,child,q,e))return false;
  s.t.total[w]=*max_element(tree129[s.child[w]].t.total.begin(),tree129[s.child[w]].t.total.end());
 }
 return true;
}
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();
 ifstream f(base129+"deep_extension.csv");string line;require(getline(f,line));vector<Try129> tests;
 while(getline(f,line)){
  auto c=split(line);if(tests.empty()||tests.back().src!=stoi(c[0])||tests.back().first!=z(c[2])){
   Try129 t{};t.src=stoi(c[0]);t.cap=stoi(c[5]);int n=0;
   for(auto s:split(c[1],' '))t.b[z(s)]=n++%2?8:1;
   t.first=z(c[2]);t.b[t.first]=1;t.d=n+1;tests.push_back(t);
  }
  auto&t=tests.back();int w=z(c[3]);t.total[w]=stoi(c[6]);if(t.total[w])t.reply[w]=z(c[4]);
 }
 require(tests.size()>0&&tests.size()<=12);
 group=CreateJobObjectA(nullptr,nullptr);require(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};info.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 require(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&info,sizeof info));
 for(int i=0;i<tests.size();i++){tree[i].reserve(48);launch(engines+i);}
 parallel129(0,tests.size(),[&](int i,tactics::Engine&q,int){
  bool ok=build129(i,tests[i],q,engines[i]);printf("trial=%d source=%d parents=%zu complete=%d\n",i,tests[i].src,tree[i].size(),ok);
  if(!ok)tree[i].clear();
 },tests.size());
 for(int i=0;i<tests.size();i++){fputs("END\n",engines[i].in);fclose(engines[i].in);WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);
 ofstream out(base129+"branches.csv");out<<"trial,source,page,ply,first,stones,replies\n";
 for(int i=0;i<tests.size();i++)for(int j=0;j<tree[i].size();j++){
  auto&s=tree[i][j];auto&t=s.t;
  out<<i<<","<<t.src<<","<<j<<","<<t.d<<","<<t.first<<",";
  for(int x:t.b)out<<x;out<<",";
  for(int w=0;w<225;w++)if(!t.b[w]){
   require(t.total[w]>=t.d+2&&t.total[w]<=t.cap);
   out<<w<<" "<<t.reply[w]<<" "<<t.total[w]<<" "<<s.child[w]<<" ";
  }
  out<<endl;
 }
}
