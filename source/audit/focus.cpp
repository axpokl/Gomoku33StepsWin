// Try a fresh direct finish at each ancestor of the remaining late lines.
// Admissible orders must give an independently replayable proof.
#define RESTORE_LIBRARY
#include "restore.cpp"
struct Task{int k,w,m,lim;};vector<Task> tasks;
atomic<int> nextTask{0};
vector<string> findings;
void worker(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
 for(;;){
  int i=nextTask++;if(i>=int(tasks.size()))return;
  auto [k,w,m,lim]=tasks[i];auto&u=g[k];int d=u.d+2;
  for(int z=0;z<225;z++)if(u.pos[z])q.update(z,u.pos[z]);
  q.update(w,8);require(!q.set[40].n);
  int rem=min(12,lim-d);
  for(int a=-1;a<225&&findings[i].empty();a++){
   int b=a<0?m:a;if(q.board[b]||a==m)continue;
   q.update(b,1);
   if(rem>=0&&!q.set[32].n)for(int o:{0,1,2,3,4,5,6,7,48,64,80,128,144,192}){
    q.order=o;int v=0;
    if(!q.set[5].n){
     if(rem<2)break;
     auto start=Clock::now();v=q.solve(rem,5000);
     if(v<0){if(!q.cut)break;continue;}
     if(Clock::now()-start>chrono::milliseconds(10))continue;
     proof::Reader reader{};reader.end=q.out.data()+q.out.size();reader.three=q.three;
     auto p=q.out.data();Byte bd[225];memcpy(bd,q.board,225);
     require(v<=rem&&v>=2&&reader.skip(p,v)==reader.end&&reader.replay(bd,p,v,true)<=v);
    }
    findings[i]=pt(b)+","+to_string(d+v)+","+to_string(o);break;
   }
   q.update(b,-1);
  }
  q.update(w,-8);
  for(int z=0;z<225;z++)if(u.pos[z])q.update(z,-u.pos[z]);
 }
}
int main(){
 tactics::init();proof::init();
 auto base=read("v87.csv");vector<int> tmp;inspect({},tmp);
 vector<Board> cap(g.size()),overrideMove(g.size());
 vector<int>hi(g.size()),reach(g.size());reach[0]=1;
 ifstream f("map/v122/delta.dat",ios::binary);require(f.good());
 int count=0,changed=0;
 while(f.peek()!=EOF){
  int id;require(f.read((char*)&id,4));int w=f.get(),m=f.get(),d=f.get(),k=ix.at(id);
  require(k>0&&w>=0&&w<225&&m>=0&&m<225&&w!=m&&!g[k].pos[w]&&!g[k].pos[m]);
  require(!overrideMove[k][w]&&d>=g[k].d+2&&d<=g[k].d+14&&d%2);
  overrideMove[k][w]=m+1;cap[k][w]=d;count++;
 }
 for(int k=int(g.size())-1;k>=0;k--){
  auto p=book.page(g[k].id);
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(!overrideMove[k][w])cap[k][w]=p.link[w]?hi.at(ix.at(p.link[w]/8)):p.cap[w];
   int d=cap[k][w];require(d>=g[k].d+2&&d<=p.cap[w]&&d%2);
   hi[k]=max(hi[k],d);
  }
 }

 vector<int> goal(g.size(),33);auto p=book.page(0);
 for(int w:{0,32,36}){int k=ix[p.link[w]/8];goal[k]=base[0].cap[w];reach[k]=1;}
 for(int k=1;k<int(g.size());k++)if(reach[k]){
  auto p=book.page(g[k].id);
  for(int w=0;w<225;w++)if(cap[k][w]>goal[k]){
   tasks.push_back({k,w,overrideMove[k][w]?overrideMove[k][w]-1:p.move[w],goal[k]});
   if(!overrideMove[k][w]&&p.link[w]){
    int j=ix[p.link[w]/8];reach[j]=1;goal[j]=min(goal[j],goal[k]);
   }
  }
 }
 findings.resize(tasks.size());vector<thread> threads;
 for(int i=0;i<20;i++)threads.emplace_back(worker,i);
 for(auto&t:threads)t.join();
 ofstream out("map/v122/focus.csv");out<<"id,ply,white,black,goal,existing,child,move,total,order\n";
 int gain=0;
 for(int i=0;i<int(tasks.size());i++){
  auto [k,w,m,lim]=tasks[i];auto&u=g[k];int j=overrideMove[k][w]?0:book.page(u.id).link[w]/8;
  out<<u.id<<","<<u.d<<","<<pt(w)<<","<<pt(m)<<","<<lim<<","<<int(cap[k][w])<<","<<j<<","<<(findings[i].empty()?",,":findings[i])<<"\n";
  if(!findings[i].empty())gain++;
 }
 printf("attempted=%zu improved=%d\n",tasks.size(),gain);
}
