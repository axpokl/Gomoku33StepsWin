#include "../v136/tasks.hpp"
struct Trial138 {int id,round,top,ply,cap,kind[4]{},refs=0,leaf[4]{},over=0,inner=0;};
const string resultDir="map/v137/";
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();seed136();
 string line;
 ifstream tasks(resultDir+"audit.csv");require(getline(tasks,line));
 map<int,Trial138> current;
 while(getline(tasks,line)){
  auto c=split(line);int id=stoi(c[0]);auto&e=current[id];e.id=id;e.round=stoi(c[1]);
  e.top=stoi(c[7])?5:stoi(c[9])?4:0;e.ply=base[stoi(c[2])].ply+2;e.cap=stoi(c[6]);
 }
 auto engine=make_unique<tactics::Engine>();
 ofstream direct(resultDir+"direct_kinds.csv");
 direct<<"parent,white,ply,prior,kind,prior_cap,limit,bound,remaining,changed\n";
 ifstream saved(dest135+"verified.dat",ios::binary),tight(dest135+"inherited.csv");
 map<pair<int,int>,pair<int,int>> reduced;require(getline(tight,line));
 while(getline(tight,line)){
  auto c=split(line);if(stoi(c[8])||stoi(c[7]))continue;
  reduced[{stoi(c[0]),z(c[1])}]={stoi(c[4]),stoi(c[6])};
 }
 int n=0,changed=0;
 for(int i=0;i<base.size();i++){
  Board total{},kind{},order{};for(auto p:{&total,&kind,&order})require(saved.read((char*)p->data(),225));
  auto&a=base[i];int d=a.ply+2;
  for(int w=0;w<225;w++)if(total[w]&&!a.link[w]){
    int prior=kind[w],type=prior,value=total[w],cap=a.cap[w];
    auto it=reduced.find({i,w});bool rerun=false;
    if(it!=reduced.end()){
     cap=it->second.first;int old=it->second.second;
     if(!old)continue;
     if(value>cap){
      auto b=a.pos;b[w]=8;b[a.move[w]]=1;
      auto h=direct130(*engine,b,d,cap);rerun=true;
      type=h.kind;value=old;changed++;
     }
    }
    require(value<=cap&&d<=value&&prior>=1&&prior<=3);
    direct<<i<<","<<pt(w)<<","<<d<<","<<prior<<","<<type<<","<<int(total[w])<<","<<cap<<","<<value<<","<<value-d<<","<<rerun<<"\n";n++;
  }
 }
 direct.close();printf("direct=%d rerun=%d\n",n,changed);require(n==1370432);
 map<int,map<int,int>> preferred;
 ifstream orders(resultDir+"orders.csv");require(getline(orders,line));
 while(getline(orders,line)){auto c=split(line);preferred[stoi(c[0])][stoi(c[1])]=stoi(c[2]);}
 ofstream out(resultDir+"proof_kinds.csv");
 out<<"task,round,root_kind,real_ply,cap,five,vcf,vct,no_hit,book_links,subpages\n";
 for(int r=1;r<=11;r++){
  if(r==9)continue;
  string path=(r<=5?dest135:r<=7?dest136:resultDir)+"round"+to_string(r)+".tmp";
  ifstream data(path,ios::binary);require(data);int id;vector<Proposal> moves;long long count=0;
  while(get130(data,id,moves)){
   auto&row=current.at(id);if(row.round!=r)continue;
   auto&top=moves.back();require(row.ply==top.d&&top.cap==row.cap);
   auto&pref=preferred[id];
   for(int j=0;j<moves.size();j++){
    auto&a=moves[j];if(a.inner){row.inner++;continue;}
    auto b=a.b;b[a.w]=8;b[a.m]=1;
    int order=pref.count(j)?pref.at(j):0;
    fill(*engine,b,1);
    auto h=testWin(*engine,a.d,a.cap,order,true);
    fill(*engine,b,-1);
    row.kind[h.kind]++;count++;
    if(j+1==moves.size())row.top=h.kind;
   }
   out<<id<<","<<r<<","<<row.top<<","<<row.ply<<","<<row.cap<<","<<row.kind[1]<<","<<row.kind[2]<<","<<row.kind[3]<<","<<row.kind[0]<<","<<row.inner<<","<<moves.size()<<"\n";
  }
  out.flush();printf("round=%d short=%lld\n",r,count);
 }
}
