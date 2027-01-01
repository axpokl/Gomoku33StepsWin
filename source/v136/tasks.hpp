#include "plan.hpp"
vector<Old> base;
struct Gap135 { int i,w,lim; };
vector<Gap135> gaps135;
mutex gate;

const string dest136="map/v136/";
const string dest135="map/v135/";

void seed136(){
 base=read("v90_variant_wl_v88_reselected_v90_base.csv");
 ifstream in(dest135+"missing.csv");string line;require(getline(in,line));
 while(getline(in,line)){
  auto c=split(line);int i=stoi(c[0]),w=z(c[2]),lim=stoi(c[4]);
  require(base.at(i).move[w]==z(c[3])&&lim==base[i].cap[w]&&!base[i].link[w]);
  gaps135.push_back({i,w,lim});
 }
 ifstream lims(dest135+"inherited.csv");require(getline(lims,line));
 while(getline(lims,line)){
  auto c=split(line);int i=stoi(c[0]),w=z(c[1]),v=stoi(c[4]),id=stoi(c[7]);
  base[i].cap[w]=v;
  if(id)gaps135.at(id-1).lim=v;
  else if(!stoi(c[8])&&!stoi(c[6]))gaps135.push_back({i,w,v});
 }
 require(gaps135.size()==25167);
}

