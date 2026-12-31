#include "original_lines.hpp"
#include "../../map/v131/release.hpp"
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();readWl();
 openCompactData(book,"map/v131/game.g33p",release131::pages,release131::raw,release131::bytes,release131::hash);
 ofstream list(folder130+"blockers.csv");
 list<<"class,page,white,ply,path,black,child,total,wl_after_white,wl_after_black,alternatives\n";
 for(string name:{"h5","h6","g6","h7"}){
  struct Row{int id,t,d;string path;};
  set<int> seen;auto p=book.page(0);int w=z(name),l=p.link[w];
  vector<Row> queue{{l/8,l%8,3,"h8 "+name+" "+pt(p.move[w])}};
  for(int i=0;i<queue.size();i++){
   auto u=queue[i];auto b=decode130(u.path);auto row=book.page(u.id);
   for(int x=0;x<225;x++)if(row.cap[x]==33){
    int y=transform(u.t,x),m=transform(u.t,row.move[x]),link=row.link[x];
    Board a=b;require(!a[y]&&!a[m]);a[y]=8;Board c=a;c[m]=1;
    auto path=u.path+" "+pt(y);
    list<<name<<","<<u.id<<","<<pt(x)<<","<<u.d+1<<","<<path<<","<<pt(m)<<","<<link/8<<",33,"<<target(a).cap<<","<<target(c).cap<<",";
    if(name=="h5"||u.d<9)for(auto [d,f]:wlMoves(a,31))list<<pt(f)<<"="<<d<<" ";
    list<<"\n";
    if(link&&seen.insert(link/8).second)queue.push_back({link/8,compose[u.t][link%8],u.d+2,path+" "+pt(m)});
   }
  }
  cout<<name<<" pages="<<queue.size()<<endl;
 }
 require(list);
}
