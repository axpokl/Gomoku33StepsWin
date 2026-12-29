// Verify explicit extensions independently from the search. Pending branches
// are never assigned a target as their actual bound.
#define RESTORE_LIBRARY
#include "restore.cpp"
#include <unordered_map>
#include <random>
using U=uint64_t;
U salt[9][225];int cell[8][225];
struct Position {
 U h[8]{};
 Position(const Board&b){
  for(int i=0;i<225;i++)if(b[i])for(int t=0;t<8;t++)h[t]^=salt[b[i]][cell[t][i]];
 }
 U white(int w)const{
  U key=~U(0);for(int t=0;t<8;t++)key=min(key,h[t]^salt[8][cell[t][w]]);
  return key;
 }
};


struct Branch{int m=-1,total=0,order=0;map<int,Branch> next;};
map<pair<int,int>,Branch> choices;
unordered_map<U,int> chosen;
int checked=0,conflicts=0,other=0;
int oriented(const Position&pos,int w,int m){
 U key=pos.white(w);int b=225;
 for(int t=0;t<8;t++)if((pos.h[t]^salt[8][cell[t][w]])==key)b=min(b,cell[t][m]);
 return b;
}
struct Choice{Board pos;int m,cap;string source;int t;};
map<U,vector<Choice>> occurrences;
void record(const Board&b,int w,int m,int d,string source){
 Position pos(b);U key=pos.white(w);
 Board canon{};int frame=-1;int best=oriented(pos,w,m);
 for(int t=0;t<8;t++)if((pos.h[t]^salt[8][cell[t][w]])==key&&cell[t][m]==best){
  Board s{};for(int j=0;j<225;j++)s[cell[t][j]]=j==w?8:b[j];
  if(canon==Board{}||s<canon){canon=s;frame=t;}
 }
 require(canon!=Board{}&&!canon[best]);
 occurrences[key].push_back({canon,best,d,source,frame});
}
int replay(tactics::Engine&q,Branch&v,int w,int d,string source){
 int m=v.m;require(m>=0&&m!=w&&!q.board[m]&&!q.board[w]);
 Board pos{};memcpy(pos.data(),q.board,225);
 Position p(pos);auto hit=chosen.emplace(p.white(w),oriented(p,w,m));if(!hit.second&&hit.first->second!=oriented(p,w,m))conflicts++;
 q.update(w,8);require(!q.set[40].n);q.update(m,1);
 int hi=0;
 if(!v.next.empty()){
  require(!q.set[5].n&&!v.total&&int(v.next.size())==225-d);
  for(auto&[j,a]:v.next)hi=max(hi,replay(q,a,j,d+2,source+pt(w)+pt(m)));
 }else{
  checked++;hi=v.total;require(hi>=d&&hi<=25&&hi-d<=12&&hi%2);
  if(q.set[5].n)require(hi==d);
  else{
   q.order=v.order;int len=-1;
   for(int i=0;i<3;i++){
    auto st=Clock::now();len=q.solve(hi-d,5000);
    if(Clock::now()-st<=chrono::milliseconds(10))break;
    len=-1;
   }
   if(len<2)printf("failed at %d %d d=%d limit=%d order=%d\n",w,m,d,hi,v.order);
   require(len>=2&&len+d<=hi&&q.nodes<=5000);
   proof::Reader reader{};reader.end=q.out.data()+q.out.size();reader.three=q.three;
   auto b=q.out.data();Byte board[225];memcpy(board,q.board,225);
   require(reader.skip(b,len)==reader.end&&reader.replay(board,b,len,true)<=len);
  }
 }
 record(pos,w,m,hi,source+pt(w));q.update(m,-1);q.update(w,-8);return hi;
}
int main(){
 setbuf(stdout,nullptr);tactics::init();proof::init();
 mt19937_64 rng(122);for(auto&a:salt)for(auto&x:a)x=rng();
 for(int t=0;t<8;t++)for(int j=0;j<225;j++)cell[t][j]=transform(t,j);
 
 
  auto base=read("v87.csv");vector<int> tmp;inspect({},tmp);
 vector<Board> cap(g.size()),overrideMove(g.size());
 vector<int>hi(g.size()),reach(g.size());reach[0]=1;
 ifstream f("map/v122/delta.dat",ios::binary);require(f.good());
 int count=0;
 while(f.peek()!=EOF){
  int id;require(f.read((char*)&id,4));int w=f.get(),m=f.get(),d=f.get(),k=ix.at(id);
  require(k>0&&w>=0&&w<225&&m>=0&&m<225&&w!=m&&!g[k].pos[w]&&!g[k].pos[m]);
  require(!overrideMove[k][w]&&d>=g[k].d+2&&d<=g[k].d+14&&d%2);
  overrideMove[k][w]=m+1;cap[k][w]=d;count++;
 }

 for(int deep:{0,1}){
  ifstream input(deep?"map/v122/corner_deep.csv":"map/v122/corner_new.csv");string line;require(getline(input,line));
  while(getline(input,line)){
   auto x=split(line);int id=stoi(x[0]),k=ix.at(id);
   string seq=deep?x[1]:x[1]+x[2]+x[3]+x[4];
   char*p=seq.data();Branch*node=nullptr;
   while(*p){
    int w=tactics::coord(p),m=tactics::coord(p);
    node=node?&node->next[w]:&choices[{k,w}];require(node->m==-1||node->m==m);node->m=m;
   }
   require(node&&!node->total);node->total=stoi(x[x.size()-2]);node->order=stoi(x.back());
  }
 }
 auto engine=make_unique<tactics::Engine>();auto&q=*engine;
 for(auto&[key,node]:choices){
  auto [k,w]=key;auto&u=g[k];debugId=u.id;debugW=w;
  for(int j=0;j<225;j++)if(u.pos[j])q.update(j,u.pos[j]);
  int d=replay(q,node,w,u.d+2,"ext-"+to_string(u.id)+"-");
  for(int j=0;j<225;j++)if(u.pos[j])q.update(j,-u.pos[j]);
  printf("id=%d white=%s new=%s cap=%d\n",u.id,pt(w).c_str(),pt(node.m).c_str(),d);
  cap[k][w]=d;overrideMove[k][w]=node.m+1;
 }
  for(int k=int(g.size())-1;k>=0;k--){
  auto p=book.page(g[k].id);
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(!overrideMove[k][w])cap[k][w]=p.link[w]?hi.at(ix.at(p.link[w]/8)):p.cap[w];
   int d=cap[k][w];require(d>=g[k].d+2&&d<=p.cap[w]&&d%2);
   hi[k]=max(hi[k],d);
  }
 }

 ofstream out("map/v122/final_limits.csv"),bad("map/v122/final_white4.csv");
 out<<"white2,source,deadline,game_total,trial_total,excess,white4_before,white4_after\n";
 bad<<"white2,white4,black5,deadline,trial_total\n";
 int ok=0,sum=0,alive=0;
 for(int k=0;k<int(g.size());k++)if(reach[k]){
  auto&u=g[k];auto p=book.page(u.id);Position pos(u.pos);
  for(int w=0;w<225;w++)if(p.cap[w]){
   int l=p.link[w],m=overrideMove[k][w]?overrideMove[k][w]-1:p.move[w];
   if(!overrideMove[k][w]&&l)reach[ix.at(l/8)]=1;
   auto hit=chosen.find(pos.white(w));
   if(hit!=chosen.end()&&!choices.count({k,w}))record(u.pos,w,m,cap[k][w],"game-"+to_string(u.id)+"-"+pt(w));
   if(hit!=chosen.end()&&hit->second!=oriented(pos,w,m)){
    if(++other<10)printf("shared conflict=%d %s %s\n",u.id,pt(w).c_str(),pt(m).c_str());
   }
   if(choices.count({k,w}))alive++;
   if(k==0){
    int j=ix[l/8],d=cap[0][w],lim=base[0].cap[w],a=0,b=0;
    auto child=book.page(g[j].id);
    for(int z=0;z<225;z++){
     a+=child.cap[z]>lim;
     if(cap[j][z]>lim){
      b++;int reply=overrideMove[j][z]?overrideMove[j][z]-1:child.move[z];
      bad<<pt(w)<<","<<pt(transform(l%8,z))<<","<<pt(transform(l%8,reply))<<","<<lim<<","<<int(cap[j][z])<<"\n";
     }
    }
    ok+=d<=lim;sum+=b;
    out<<pt(w)<<","<<(base[0].link[w]?"wl":"v87")<<","<<lim<<","<<int(p.cap[w])<<","<<d<<","<<max(0,d-lim)<<","<<a<<","<<b<<"\n";
   }
  }
 }
 printf("verified=%d branches_used=%d conflicts_inside=%d conflicts_external_before=%d white2_ok=%d white4_over=%d A1=%d root=%d\n",checked,alive,conflicts,other,ok,sum,cap[0][0],hi[0]);
 ofstream fix("map/v122/unified.csv");
 fix<<"occurrence,move_canonical,limit,selected_source,selected_canonical,selected_limit,transform_to_source,changed_move\n";
 int groups=0,changed=0;
 for(auto&[key,all]:occurrences)if(all.size()>1){
  groups++;int pick=0;
  for(int i=1;i<int(all.size());i++)if(all[i].cap<all[pick].cap)pick=i;
  auto&v=all[pick];
  for(auto&a:all){
   require(a.pos==v.pos&&v.cap<=a.cap);
   int t=0;
   for(;t<8;t++){bool match=true;for(int j=0;j<225;j++)if(cell[v.t][cell[t][j]]!=cell[a.t][j]){match=false;break;}if(match)break;}
   require(t<8);changed+=a.m!=v.m;
   fix<<a.source<<","<<pt(a.m)<<","<<a.cap<<","<<v.source<<","<<pt(v.m)<<","<<v.cap<<","<<t<<","<<(a.m!=v.m)<<"\n";
  }
 }
 fix.close();out.close();bad.close();require(fix&&out&&bad);
 printf("unified_groups=%d switched=%d conflicts_after=0 A1_bound=%d white2_ok=%d/224\n",groups,changed,cap[0][0],ok);
}
