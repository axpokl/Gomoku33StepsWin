#include "routes.hpp"
struct Defense{int page,point,goal,priority;};
int main(int argc,char**argv){
 start130();readWl();
 vector<Board> original(all.size()),fast(all.size());
 vector<int> target(all.size(),33),worst(all.size()),old(all.size());
 ifstream input(folder130+"shortverified.tmp",ios::binary);require(input);int id;vector<Proposal> batch;
 while(get130(input,id,batch)){
  auto&p=batch.at(0);Ref ref(p.b);require(ref.i>=0);
  fast[ref.i][rot[ref.t][p.w]]=p.cap;
 }
 ifstream wlFile("map/v133/matched_entries.csv");string line;require(getline(wlFile,line));
 while(getline(wlFile,line)){
  auto c=split(line);int i=seen.at(stoi(c[3])),bound=stoi(c[6]);if(bound>33)continue;
  if(c[1]=="parent")target[i]=min(target[i],bound);
  else{auto&v=original[i][z(c[4])];if(!v||v>bound)v=bound;}
 }
 long long totals[34][8]{};
 for(int i=0;i<all.size();i++){
  auto&p=rows[i];
  for(int w=0;w<225;w++)if(p.link[w]){
   int j=seen.at(p.link[w]/8);require(j>i);
   target[j]=min({target[j],target[i],original[i][w]?int(original[i][w]):33});
  }
 }
 vector<Defense> jobs;
 ofstream bottleneck(folder130+"critical.csv");
 bottleneck<<"page,ply,white,black,before,after_short,goal,source,linked\n";
 for(int i=int(all.size())-1;i>=0;i--){
  auto&v=all[i];auto&p=rows[i];int ply=v.ply+1;auto&sum=totals[ply];
  Board caps=p.cap;int high=0,hits=0;
  for(int w=0;w<225;w++)if(p.cap[w]){
   int cap=p.link[w]?worst.at(seen.at(p.link[w]/8)):int(p.cap[w]);
   if(fast[i][w])cap=min(cap,int(fast[i][w]));
   require(cap&&cap<=p.cap[w]);caps[w]=cap;
   if(cap>high){high=cap;hits=0;}hits++;
  }
  worst[i]=high;
  for(int w=0;w<225;w++)if(caps[w]){
   int goal=min(target[i],original[i][w]?int(original[i][w]):33);
   bool added=!original[i][w];
   sum[0]++;sum[1]+=added;sum[2]+=p.cap[w]>goal;sum[3]+=caps[w]>goal;
   sum[4]+=added&&caps[w]>goal;sum[5]+=p.cap[w]>caps[w];
   if(caps[w]<=goal)continue;
   if(ply<=6||!added)bottleneck<<v.id<<","<<ply<<","<<pt(w)<<","<<pt(p.m[w])<<","<<int(p.cap[w])<<","<<int(caps[w])<<","<<goal<<","<<int(original[i][w])<<","<<!!p.link[w]<<"\n";
   if(ply==2||ply+1>goal)continue;
   if(ply<=6||!added||ply<=12&&caps[w]==high&&hits<=3){
    int rank=ply==4?0:ply==6?1:!added?2:3;
    jobs.push_back({i,w,goal,rank});
   }
  }
 }
 ofstream stats(folder130+"limits.csv");stats<<"white_ply,checked,additional,over_before,over_after_short,added_over_after_short,shorter_including_backprop\n";
 for(int i=2;i<=32;i+=2){stats<<i;for(int j=0;j<6;j++)stats<<","<<totals[i][j];stats<<endl;}
 bottleneck.close();
 stable_sort(jobs.begin(),jobs.end(),[](auto x,auto y){return x.priority<y.priority;});
 int maxjobs=argc>1?atoi(argv[1]):8200;
 if(jobs.size()>maxjobs)jobs.resize(maxjobs);
 printf("tasks=%zu\n",jobs.size());
 ofstream out(folder130+"wave.tmp",ios::binary),csv(folder130+"wave.csv");
 csv<<"page,white,ply,old,target,attempt,solved,batches,queries\n";
 mutex guard;Farm farm(15);extended=criticalSearch=true;int count=0,good=0,src=4000000;
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&q,int k){
  auto a=jobs[j];auto&v=all[a.page];int old=rows[a.page].cap[a.point];
  spent=0;directFirst=true;
  int limit=a.goal;
  stopAt=Clock::now()+chrono::milliseconds(v.ply==3?3500:v.ply==5?400:160);
  Route r;bool ok=patchEdge(r,a.page,a.point,limit,q,engines[k]);
  if(!ok&&old>limit+2){
   r={};spent=0;limit=old-2;stopAt=Clock::now()+chrono::milliseconds(v.ply==3?2400:120);
   ok=patchEdge(r,a.page,a.point,limit,q,engines[k]);
  }
  lock_guard<mutex> h(guard);
  if(ok){good++;for(auto&seq:r.chosen)save130(out,++src,seq);}
  csv<<v.id<<","<<pt(a.point)<<","<<v.ply+1<<","<<old<<","<<a.goal<<","<<limit<<","<<ok<<","<<r.chosen.size()<<","<<spent<<endl;
  if(++count%500==0||count==jobs.size())printf("searched=%d success=%d\n",count,good);
 },farm.n);
 require(csv&&out);
}