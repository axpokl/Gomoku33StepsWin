#include "../v136/tasks.hpp"
int main(){
 init129();tactics::init();cert::init();seed136();string s;vector<vector<string>> jobs;
 map<pair<int,string>,int> old;
 ifstream f("map/v143/fixed.csv");require(getline(f,s));while(getline(f,s)){auto c=split(s);old[{stoi(c[0]),c[1]}]=stoi(c[2]);}
 require(old.size()==1953);
 ifstream retry("map/v143/long.csv");require(getline(retry,s));int n=0;while(getline(retry,s)){auto c=split(s);old[{stoi(c[0]),c[1]}]=stoi(c[3]);n++;}require(n==65);
 map<int,int> prev;ifstream a("map/v143/rapfi.csv");require(getline(a,s));while(getline(a,s)){auto c=split(s);prev[stoi(c[0])]=stoi(c[5]);}
 ifstream in("map/v143/jobs.csv");require(getline(in,s));while(getline(in,s)){auto c=split(s);int id=stoi(c[0]);if(!prev[id]&&!old[{id,split(c[11],' ').back()}])jobs.push_back(c);}
 ofstream out("map/v143/deep.csv");out<<"task,move,limit,total,budget,depth\n";Farm farm(12);
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int slot){
 auto c=jobs[j];auto b=decode130(c[11]);auto seq=split(c[11],' ');int d=seq.size(),cap=stoi(c[3]);Choice h;int n=0;
 for(int budget:{24000000,60000000}){n=budget;h=mate(engines[slot],b,d,cap,n,budget==24000000?2:6);if(h.total)break;}
 lock_guard<mutex> lock(gate);out<<c[0]<<","<<seq.back()<<","<<cap<<","<<h.total<<","<<n<<","<<h.depth<<endl;
 },farm.n);
}
