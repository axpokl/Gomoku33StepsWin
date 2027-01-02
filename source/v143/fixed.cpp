#include "../v136/tasks.hpp"
int main(){
 init129();tactics::init();cert::init();seed136();string s;vector<vector<string>> jobs;
 ifstream in("map/v143/retry.csv");require(getline(in,s));while(getline(in,s))jobs.push_back(split(s));
 ofstream out("map/v143/fixed.csv");out<<"task,move,verified,tight,widest,local,alternative,altTotal,attempts\n";Farm farm(12);
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int slot){
 auto c=jobs[j];auto b=decode130(c[11]);auto seq=split(c[11],' ');int d=seq.size(),strict=stoi(c[5]),route=stoi(c[4]),old=stoi(c[3]),wide=stoi(c[6]),tries=0;
 auto query=[&](int cap,int budget,int frame){tries++;return mate(engines[slot],b,d,cap,budget,frame).total;};
 int initial=query(225,200000,0),best=initial;
 for(int cap:{old,wide,route,strict}){
 if(best&&best<=cap)continue;
 int val=query(cap,1400000,4);if(val&&(!best||val<best))best=val;
 }
 int alt=-1,a=0;
 if(!best||best>strict){auto more=query(strict,3200000,7);if(more)best=more;}
 auto within=[&](int cap){return best<=cap?best:0;};
 lock_guard<mutex> lock(gate);
 out<<c[0]<<","<<seq.back()<<","<<within(route)<<","<<within(strict)<<","<<within(wide)<<","<<within(old)<<","<<(alt<0?"":pt(alt))<<","<<a<<","<<tries<<endl;
 },farm.n);
}

