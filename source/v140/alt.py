from pathlib import Path
s=Path('source/v137/bounds.cpp').read_text().split('int main()')[0]
s=s.replace('if(r==1||u.second>=0)return {Blocked,-1};','''if(r==1||u.second>=0)return {Blocked,-1};
   // With three plies left, Black needs two distinct winning points after
   // the move and must cover any immediate White win.
   if(r==3){
    int first[225]{};
    for(int i=0;i<572;i++)if(black[i]==3&&!white[i]){
     int a=-1,b=-1;
     for(int x:table137.lines[i])if(!this->b[x]){if(a<0)a=x;else b=x;}
     require(a>=0&&b>=0);
     for(int m:{a,b})if(u.first<0||u.first==m){
      int other=a+b-m+1;
      if(first[m]&&first[m]!=other)return {Mate,m};
      first[m]=other;
     }
    }
    return {Blocked,-1};
   }''').replace('depth?4:12','depth?10:24')
s+=r'''
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();
 vector<vector<string>> jobs;string line;ifstream in("map/v137/proof_bounds.csv");require(getline(in,line));
 while(getline(in,line)){auto c=split(line);if(c[5]=="-1"&&c[6]=="0")jobs.push_back(c);}
 require(jobs.size()==230);
 ofstream out("map/v140/exact.csv"),trace("map/v140/responses.csv");
 out<<"task,cap,legal,refuted,unknown,mate,nodes,path\n";
 trace<<"task,black,white,result,nodes\n";
 int done=0,blocked=0;
 parallel129(0,jobs.size(),[&](int j,tactics::Engine&,int){
  auto c=jobs[j];auto b=decode130(c[13]);int m=z(split(c[13],' ').back());require(b[m]==1);b[m]=0;
  Defense137 core;core.set(b);
  int n=0,denied=0,unknown=0,mate=-1,count=0;
  ostringstream tr;
  for(int x=0;x<225;x++)if(!b[x]){
    n++;core.nodes=0;core.maxNodes=stoi(c[3])==6?8000:12000;
    core.pref=x==m?z(c[4]):-1;
    core.put(x,1);auto v=core.finish(x,1)?Solved137{Mate,-1}:core.solve(stoi(c[3]),true,0);
    core.put(x,-1);require(core.b==b);
    if(v.result==Blocked){denied++;require(v.move>=0);}
    else if(v.result==Mate)mate=x;
    else unknown++;
    count+=core.nodes;
    tr<<c[0]<<","<<pt(x)<<","<<(v.result==Blocked?pt(v.move):"")<<","<<v.result<<","<<core.nodes<<"\n";
  }
  lock_guard<mutex> lock(gate);
  trace<<tr.str();out<<c[0]<<","<<c[2]<<","<<n<<","<<denied<<","<<unknown<<","<<(mate>=0?pt(mate):"")<<","<<count<<","<<c[13]<<"\n";out.flush();trace.flush();
  blocked+=denied==n;printf("%d refuted=%d\n",++done,blocked);
 },4);
}
'''
Path('source/v140/alt.cpp').write_text(s)
