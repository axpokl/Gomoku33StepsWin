#pragma once
struct Sub129{int trial,src,page,d,m,h=0;Board b{},reply{},cap{};int child[225]{};};
map<int,vector<Sub129>> subs;
void readBranches(){
 ifstream f("map/v129/branches.csv");string line;require(getline(f,line));
 while(getline(f,line)){
  auto c=split(line);auto&g=subs[stoi(c[0])];int id=g.size();
  auto&t=g.emplace_back();t.trial=stoi(c[0]);t.src=stoi(c[1]);t.page=stoi(c[2]);t.d=stoi(c[3]);t.m=stoi(c[4]);
  require(id==t.page&&c[5].size()==225);
  for(int x=0;x<225;x++)t.b[x]=c[5][x]-'0';
  stringstream ss(c[6]);int w,m,d,l,n=0;
  while(ss>>w>>m>>d>>l){
   require(!t.b[w]&&!t.b[m]&&!t.cap[w]&&m!=w&&d>=t.d+2&&d<=19);
   t.reply[w]=m;t.cap[w]=d;t.child[w]=l;t.h=max(t.h,d);n++;
  }
  require(n==225-t.d);
 }
 for(auto&[k,g]:subs)for(auto&t:g)for(int w=0;w<225;w++)if(t.child[w]){
  auto&v=g.at(t.child[w]);Board b=t.b;b[w]=8;b[t.reply[w]]=1;require(v.h==t.cap[w]&&v.b==b&&v.d==t.d+2);
 }
}
