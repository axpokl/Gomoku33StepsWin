#include "../v136/tasks.hpp"
#include "verify.hpp"
#include "vct.hpp"
#include "wl.hpp"
int main(){
 init129();tactics::init();cert::init();seed136();readWl();check143::init();vct143::init();
 map<int,vector<string>> jobs;string s;
 ifstream f("map/v143/jobs.csv");require(getline(f,s));while(getline(f,s)){auto c=split(s);jobs[stoi(c[0])]=c;}
 auto q=make_unique<vct143::Engine>();
 ofstream out("map/v143/replayed.csv");out<<"task,move,local,ply,total,kind,wlBlack,withinTime,order,certificate\n";
 for(string name:{"jobs","extra"}){
 ifstream in("map/v143/"+name+"_vct.csv");require(getline(in,s));
 while(getline(in,s)){
 auto c=split(s);int id=stoi(c[0]),m=z(c[1]),d=stoi(c[2]),total=stoi(c[3]),kind=stoi(c[4]);if(!total)continue;
 auto&j=jobs.at(id);auto pos=decode130(j[11]);auto [i,w,limit]=gaps135.at(id-1);
 auto local=base[i].pos;local[w]=8;local[base[i].move[w]]=1;
 int ori=orientation(pos,local);int old=z(split(j[11],' ').back());pos[old]=0;require(!pos[m]);pos[m]=1;
 require(total<=stoi(j[3])&&total>=d&&total<=d+12);
 int cap=target(pos).cap;bool fast=kind==1;
 if(kind==1){require(won(pos,m)&&total==d);c.resize(8);}
 else{
 vector<Byte> proof;for(int l=0;l<c.at(7).size();l+=2)proof.push_back(stoi(c[7].substr(l,2),nullptr,16));
 check143::Reader r{};r.three=kind==3;auto ptr=proof.data();r.end=ptr+proof.size();Byte stones[225];memcpy(stones,pos.data(),225);
 require(r.skip(ptr,total-d)==r.end&&r.replay(stones,ptr,total-d,true)<=total-d);
 for(int x=0;x<225;x++)if(pos[x])q->update(x,pos[x]);
 q->order=stoi(c[6]);auto start=Clock::now();int v=q->solve(total-d,5000);
 fast=v>0&&v<=total-d&&q->nodes<=5000&&Clock::now()-start<=chrono::milliseconds(10);
 for(int x=0;x<225;x++)if(pos[x])q->update(x,-pos[x]);
 }
 out<<id<<","<<c[1]<<","<<pt(rot[ori][m])<<","<<d<<","<<total<<","<<kind<<","<<cap<<","<<fast<<","<<c[6]<<","<<c[7]<<"\n";
 }
 }
}
