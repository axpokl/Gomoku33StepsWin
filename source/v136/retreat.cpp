#include "tasks.hpp"
#include <map>
// Exhaust the black choices on ply 17 and cover every defense on 18.
// At 19 a win on the final black turn is possible only with two distinct
// winning cells or an immediate five. White must not have its own five.
int points136(Board&b,int color){
 int n=0;
 for(int j=0;j<225;j++)if(!b[j]){
  b[j]=color;bool ok=won(b,j);b[j]=0;
  if(ok&&++n==2)break;
 }
 return n;
}
bool forced136(Board&b,int m){
 b[m]=1;
 bool yes=won(b,m)||(points136(b,8)==0&&points136(b,1)>=2);
 b[m]=0;return yes;
}
int main(){
 init129();tactics::init();cert::init();seed136();
 map<string,vector<int>> lines;string s;
 ifstream f(dest136+"two_ply.csv");require(getline(f,s));
 while(getline(f,s)){
  auto c=split(s);int id=stoi(c[0]);require(stoi(c[7])==0&&stoi(c[1])==21&&split(c[8],' ').size()==19);
  string prefix=c[8];for(int k=0;k<2;k++)prefix.resize(prefix.find_last_of(' '));
  lines[prefix].push_back(id);
 }
 ofstream detail(dest136+"black17.csv"),summary(dest136+"retreat.csv");
 detail<<"parent_path,black17,white18,legal_black19,success\n";
 summary<<"black17_path,affected,black17_options,all_white_pass,black15_path,first_task\n";
 for(auto&[path,ids]:lines){
  Board b=decode130(path);auto coords=split(path,' ');require(coords.size()==17);
  int last=z(coords.back());b[last]=0;
  require(!won(b,z(coords[15])));
  int options=0,passed=0;
  for(int m=0;m<225;m++)if(!b[m]){
   options++;b[m]=1;
   int stop=-1,checked=0;
   if(!won(b,m))for(int w=0;w<225;w++)if(!b[w]){
    b[w]=8;bool ok=false;checked++;
    if(!won(b,w))for(int x=0;x<225&&!ok;x++)if(!b[x])ok=forced136(b,x);
    b[w]=0;
    if(!ok){stop=w;break;}
   }
   require(stop>=0||won(b,m)||checked==208);
   b[m]=0;passed+=stop<0;
   detail<<path.substr(0,path.find_last_of(' '))<<","<<pt(m)<<","<<(stop<0?"":pt(stop))<<","<<207<<","<<(stop<0)<<"\n";
  }
  require(options==209);string prior="";
  for(int k=0;k<15;k++){if(k)prior+=" ";prior+=coords[k];}
  summary<<path<<","<<ids.size()<<","<<options<<","<<passed<<","<<prior<<","<<ids.front()<<"\n";
  printf("affected=%zu options=%d all_defenses=%d path=%s\n",ids.size(),options,passed,path.c_str());
 }
 require(detail&&summary);
}
