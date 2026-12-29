// Recompute each white2 maximum over the 222 real fourth moves.
#include "trial.hpp"
int main(){
 loadTrial();auto ref=read("v87.csv");auto root=book.page(0);
 map<pair<int,int>,vector<string>> fix;
 string line;ifstream gains(dest+"gains.csv");require(getline(gains,line));
 while(getline(gains,line)){
  auto c=split(line);int w=z(c[0]),v=z(c[2]);
  require(z(c[1])==root.move[w]&&stoi(c[4])==ref[0].cap[w]);
  require(fix.emplace(make_pair(w,v),c).second);
 }
 vector<vector<string>> variants;ifstream src(dest+"probe.csv");require(getline(src,line));
 while(getline(src,line)){auto c=split(line);if(stoi(c[9]))variants.push_back(c);}
 ofstream initial(dest+"white4_pre_swap.csv");initial<<"white2,black3,white4,black5,source,goal,total,excess\n";
 ofstream gained(dest+"swap_gains.csv");
 gained<<"white2,black3,white4,black5,goal,old_total,shorter_total,source_row,rotation\n";
 int ns=0;
 int nfix=0,met=0,wl=0,ok=0,todo=0,was=0;
 ofstream out(dest+"white2.csv"),un(dest+"white4_pending.csv"),late(dest+"white2_pending.csv");
 string header="white2,source,black3,goal,base_v121,main_trial,with_outer,with_swaps,passed,white4_missing,outer_gains,swap_gains\n";
 out<<header;late<<header;un<<"white2,black3,white4,black5,source,goal,total,excess\n";
 ifstream base("map/v122/final_limits.csv");require(getline(base,line));set<int> seen;
 while(getline(base,line)){
  auto c=split(line);int w=z(c[0]),l=root.link[w],k=ix.at(l/8),goal=ref[0].cap[w];
  require(w!=112&&seen.insert(w).second&&goal==stoi(c[2])&&root.cap[w]==stoi(c[3]));
  int used=0,before=0,outer=0,after=0,bad=0,changes=0,added=0;
  auto p=book.page(l/8);
  for(int j=0;j<225;j++)if(values[k][j]){
   int v=transform(l%8,j),d=values[k][j],b=transform(l%8,delta[k][j]?delta[k][j]-1:p.move[j]);
   require(v!=w&&v!=112&&v!=root.move[w]&&d<=root.cap[w]&&b!=v&&b!=112&&b!=root.move[w]&&b!=w);
   before=max(before,d);used++;was+=d>goal;
   auto it=fix.find({w,v});
   if(it!=fix.end()){
    auto&row=it->second;require(d==stoi(row[5])&&d>goal);
    d=stoi(row[6]);require(d<=goal);nfix++;changes++;
   }
   outer=max(outer,d);
   if(d>goal){
    initial<<pt(w)<<","<<pt(root.move[w])<<","<<pt(v)<<","<<pt(b)<<","<<c[1]<<","<<goal<<","<<d<<","<<d-goal<<"\n";
    for(auto&s:variants){
     int h=stoi(s[9]);if(h>goal)continue;
     int a=0;
     for(;a<8;a++){
      int first=transform(a,z(s[0])),second=transform(a,z(s[2]));
      if(transform(a,z(s[1]))==root.move[w]&&((first==w&&second==v)||(first==v&&second==w)))break;
     }
     if(a==8)continue;
     int m=transform(a,z(s[8]));require(m!=w&&m!=v&&m!=112&&m!=root.move[w]);
     gained<<pt(w)<<","<<pt(root.move[w])<<","<<pt(v)<<","<<pt(m)<<","<<goal<<","<<d<<","<<h<<","<<s[4]<<","<<a<<"\n";
     ns++;added++;d=h;break;
    }
   }
   after=max(after,d);
   if(d>goal){
    bad++;todo++;
    un<<pt(w)<<","<<pt(root.move[w])<<","<<pt(v)<<","<<pt(b)<<","<<c[1]<<","<<goal<<","<<d<<","<<d-goal<<"\n";
   }
  }
  require(used==222&&before==stoi(c[4])&&bad+changes+added==stoi(c[7])&&after<=before);
  if(c[1]=="wl"){wl++;ok+=!bad;}met+=!bad;
  for(auto f:{&out,&late})if(f==&out||bad)*f<<pt(w)<<","<<c[1]<<","<<pt(root.move[w])<<","<<goal<<","<<int(root.cap[w])<<","<<before<<","<<outer<<","<<after<<","<<!bad<<","<<bad<<","<<changes<<","<<added<<"\n";
 }
 require(out&&late&&un&&nfix==int(fix.size())&&seen.size()==224&&wl==52);
 printf("white2=%d/224 wl=%d/52 outer=%d/172 pending=%d white4=%d/49728 before=%d left=%d outer_fixed=%d swap_fixed=%d\n",met,ok,met-ok,224-met,49728-todo,was,todo,nfix,ns);
}

