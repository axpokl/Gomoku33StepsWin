#include "../v136/tasks.hpp"
int main(){
 init129();tactics::init();cert::init();seed136();
 vector<vector<string>> jobs;string line;ifstream in("map/v141/change.csv");require(getline(in,line));
 while(getline(in,line)){auto c=split(line);if(c[6]=="0"&&c[3]!=c[4])jobs.push_back(c);}
 require(jobs.size()==28);Farm farm(5);ofstream out("map/v141/fixed28.csv");
 out<<"task,ply,cap,move,total,depth,budget,path\n";
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int k){
 auto c=jobs[j];auto b=decode130(c[9]);int m=z(c[4]),old=z(c[3]);require(!b[m]&&b[old]==1);b[m]=1;b[old]=0;
 auto v=mate(engines[k],b,stoi(c[1]),stoi(c[2]),18000000,7);
 lock_guard<mutex> lock(gate);out<<c[0]<<","<<c[1]<<","<<c[2]<<","<<c[4]<<","<<v.total<<","<<v.depth<<",18000000,"<<c[9].substr(0,c[9].find_last_of(' ')+1)<<c[4]<<"\n";out.flush();
 },farm.n);
}
