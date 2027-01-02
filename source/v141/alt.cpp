#include "../v136/tasks.hpp"
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();seed136();
 vector<vector<string>> jobs;string s;ifstream in("map/v140/deep.csv");require(getline(in,s));
 while(getline(in,s))jobs.push_back(split(s));require(jobs.size()==111);
 Farm farm(6);ofstream out("map/v141/change.csv");
 out<<"task,ply,cap,original,move,before_found,fixed_found,depth,forced_alternative,path\n";
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&q,int k){
 auto&c=jobs[j];int cap=stoi(c[1]);auto b=decode130(c[8]);auto pts=split(c[8],' ');int ply=pts.size(),m=z(pts.back());b[m]=0;
 Choice best{};int verified=0,forced=0;
 for(int frame:{1,6}){
 auto v=mate(engines[k],b,ply-1,cap,frame==1?12000000:48000000,frame);
 if(v.m<0)continue;
 if(best.m<0||v.total||best.m==m)best=v;
 if(v.m==m&&!v.total)continue;
 b[v.m]=1;auto h=mate(engines[k],b,ply,cap,12000000,4);b[v.m]=0;
 if(h.total){best=v;verified=h.total;break;}
 }
 if(!verified&&best.m==m){
 fill(q,b,1);int scores[225]{};
 for(int t:{4,3,2,1,32,24})for(int i=0;i<q.set[t].n;i++){
 auto a=q.gaps(q.set[t].ids[i]);for(int j=0;j<5-(t>=8?t/8:t);j++)scores[a[j]]+=t==4?100000:t==32?50000:t==3?2000:t==24?800:t==2?30:1;}
 fill(q,b,-1);scores[m]=0;
 for(int i=0;i<3;i++){int x=max_element(scores,scores+225)-scores;if(!scores[x])break;scores[x]=0;
 b[x]=1;auto h=mate(engines[k],b,ply,cap,5000000,3);b[x]=0;forced++;
 if(h.total){best={x,0,h.depth,0};verified=h.total;break;}}
 }
 lock_guard<mutex> lock(gate);out<<c[0]<<","<<ply<<","<<cap<<","<<pt(m)<<","<<(best.m<0?"":pt(best.m))<<","<<best.total<<","<<verified<<","<<best.depth<<","<<forced<<","<<c[8]<<"\n";out.flush();
 },farm.n);
}
