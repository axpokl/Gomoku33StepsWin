int auditId,auditW;
struct Old{
 int ply=0,lim=0;Board pos{},cap{},move{};int link[225]{};
};
const string dir="map/audit/";
vector<Old> read(string path){
 ifstream f(dir+path);string s;require(bool(getline(f,s)));vector<Old>out;out.reserve(6554);
 while(getline(f,s)){
  auditId=out.size();auto c=split(s);require(c.size()==13&&stoi(c[0])==int(out.size()));auto&a=out.emplace_back();a.ply=stoi(c[2]);a.lim=stoi(c[5]);
  for(int j:{3,4})for(char*u=c[j].data();*u;){int m=tactics::coord(u);require(!a.pos[m]);a.pos[m]=j==3?1:8;}
  auto add=[&](int w,int m,int d){auditW=w;require(w!=m&&!a.pos[w]&&!a.pos[m]&&!a.cap[w]&&d>=a.ply+2&&d<=a.lim&&d%2);a.move[w]=m;a.cap[w]=d;};
  int d=0;
  for(auto&u:split(c[10],' '))if(!u.empty()&&u!="|"){if(auto k=u.find('=');k!=string::npos){d=stoi(u);u.erase(0,k+1);}add(z(u),z(c[9]),d);}
  for(auto&u:split(c[11],' '))if(!u.empty()){auto v=split(u,':');add(z(v.at(0)),z(v.at(1)),stoi(v.at(2)));}
  for(auto&u:split(c[12],' '))if(!u.empty()){auto v=split(u,':');a.link[z(v.at(0))]=8*stoi(v.at(1))+stoi(v.at(2));}
  for(int w=0;w<225;w++)require(bool(a.pos[w])!=bool(a.cap[w]));
 }
 require(out.size()==6554);return out;
}

