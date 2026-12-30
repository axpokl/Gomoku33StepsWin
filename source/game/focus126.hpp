#pragma once
#include <map>
namespace focus126 {
using Grid=array<Byte,225>;
// Explicit white defenses in the last corrected pruned wl before whole-board fill.
// Store every symmetry, including stabilizers. Keys include both colors.
inline map<Grid,Grid> original;
inline void load(){
 if(!original.empty())return;
 ifstream f("map/v86/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi.csv");
 string line;require(bool(getline(f,line)));int parents=0;
 while(getline(f,line)){
  istringstream in(line);string col[10];for(auto&c:col)getline(in,c,',');
  int n=stoi(col[7]);if(!n)continue;
  Grid b{},w{};
  for(int j:{3,4})for(char*p=col[j].data();*p;){
   int m=tactics::coord(p);require(!b[m]);b[m]=j==3?1:8;
  }
  // Each original group is black=white:child:frame, separated by |.
  istringstream parts(col[9]);string item;
  while(getline(parts,item,'|')){
   auto eq=item.find('=');require(eq!=string::npos);
   char *p=item.data()+eq+1;int m=tactics::coord(p);
   require(*p==':'&&!b[m]&&!w[m]);w[m]=1;
  }
  require(count(w.begin(),w.end(),1)==n);parents++;
  for(int t=0;t<8;t++){
   Grid rotated{};for(int j=0;j<225;j++)if(b[j])rotated[transform(t,j)]=b[j];
   auto&mask=original[rotated];
   for(int j=0;j<225;j++)if(w[j])mask[transform(t,j)]=1;
  }
 }
 Grid root{};root[112]=1;auto&m=original.at(root);
 require(parents==766&&count(m.begin(),m.end(),1)==52);
}
struct Selection{
 Grid show{},matches{};
 int shown=0,anchor=-1,reply=-1,limit=0,covered=0;
 bool recorded=false;
};
// A winning real line with an extra white stone gives a PASS strategy:
// keep the missing white stone virtual. If later played, put the virtual
// stone on any other empty square. The real white stones remain a subset.
// A real defense is counted only with its own proven move AND bound.
inline Selection select(const Grid&board,const Grid&cap,const Grid&move,const vector<int>&frames){
 Selection a;int freq[225]{};
 for(int w=0;w<225;w++)if(cap[w]&&(!a.limit||cap[w]<a.limit))a.limit=cap[w];
 if(!a.limit)return a;
 for(int w=0;w<225;w++)if(cap[w]==a.limit)freq[move[w]]++;
 for(int w=0;w<225;w++)if(cap[w]==a.limit&&(a.reply<0||freq[move[w]]>freq[a.reply])){
  a.reply=move[w];a.anchor=w;
 }
 Grid equivalents{};
 for(int t:frames)equivalents[transform(t,a.reply)]=1;
 auto it=original.find(board);a.recorded=it!=original.end();
 if(a.recorded)a.show=it->second;
 for(int w=0;w<225;w++)if(cap[w]){
  if(cap[w]<=a.limit&&equivalents[move[w]])a.matches[w]=1;
 }
 // If one orientation needs a special response, show its whole orbit.
 for(int w=0;w<225;w++)if(cap[w]&&!a.matches[w])
  for(int t:frames)a.matches[transform(t,w)]=0;
 for(int w=0;w<225;w++)if(cap[w]){
  a.covered+=a.matches[w];
  if(!a.recorded)a.show[w]=!a.matches[w];
  a.shown+=a.show[w];
 }
 return a;
}
}
