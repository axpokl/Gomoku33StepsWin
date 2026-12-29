// The same ordered, fully checked set of boards feeds Rapfi, the independent
// prover and the compressor. Re-reading a plan never invokes timed search.
#define TEMPLATE_LIB
#include "../v123/default.cpp"
const string adaptiveDir="map/v124/";
#define dest adaptiveDir
vector<int> nextId;
void prepareOuter(){
 tactics::init();cert::init();
 for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 ifstream data(dest+"plans.dat",ios::binary),in(dest+"probe.csv");string line;require(data&&getline(in,line));
 int serial=5000000,slots=0,leaves=0,links=0;
 set<Key> action;
 while(getline(in,line)){
  auto c=split(line);int value=stoi(c[9]);if(!value)continue;
  int w=z(c[0]),b=z(c[1]),v=z(c[2]),goal=stoi(c[3]),t=stoi(c[7]),m=z(c[8]),size=stoi(c[10]),root=stoi(c[13]);
  require(0<t+1&&t<8&&root==size&&size>0&&size<=100&&value<=goal&&goal<=33);
  vector<Row> rows(size+1);require(data.read((char*)&rows[1],sizeof(Row)*size));
  Board actual{};actual[w]=actual[v]=8;actual[b]=actual[112]=1;
  require(!actual[m]&&action.insert(canonical(actual)).second);
  actual[m]=1;
  vector<int> cap(size+1);vector<bool> live(size+1);live[root]=true;
  for(int j=size;j>0;j--)if(live[j]){
   auto&r=rows[j];for(int a=0;a<225;a++)if(int l=r.link[a]){require(l>0&&l/8>0&&l/8<j);live[l/8]=true;}
  }
  for(int j=1;j<=size;j++)if(live[j]){
   auto&r=rows[j];int d=r.ply+2;
   require(r.ply>=5&&r.ply%2==1&&d<=goal);
   require(count(r.b.begin(),r.b.end(),1)==(r.ply+1)/2&&count(r.b.begin(),r.b.end(),8)==r.ply/2);
   for(int a=0;a<225;a++){
    if(r.b[a]){require(!r.cap[a]&&!r.link[a]&&!won(r.b,a));continue;}
    int l=r.link[a],mv=r.move[a],val=r.cap[a];
    require(mv<225&&!r.b[mv]&&a!=mv&&val>=d&&val<=goal&&val%2);
    auto after=r.b;after[a]=8;require(!won(after,a));after[mv]=1;
    if(l){
     require(!won(after,mv)&&cap.at(l/8)==val&&rows[l/8].ply==d);
     for(int k=0;k<225;k++)require(rows[l/8].b[k]==after[transform(l%8,k)]);
     links++;
    }else{require((val==d)==won(after,mv)&&val-d<=12);leaves++;}
    nextId.push_back(l?serial*8+l:0);addTask(r.b,serial+j,a,mv,d,val,goal,l?-1:r.order[a]);cap[j]=max(cap[j],val);
   }
  }
  require(cap[root]==value&&rows[root].ply==5);
  for(int a=0;a<225;a++)require(actual[transform(t,a)]==rows[root].b[a]);
  nextId.push_back((serial+root)*8+t);actual[v]=actual[m]=0;
  addTask(actual,4000000+w,v,m,5,value,goal,-1);links++;slots++;serial+=size;
 }
 require(slots&&data.peek()==EOF&&nextId.size()==incoming);
 int terminal=0;for(auto&a:worklist)terminal+=a.terminal;
 printf("adaptive=%d edges=%d links=%d leaves=%d unique=%zu terminal=%d need_rapfi=%zu\n",slots,incoming,links,leaves,worklist.size(),terminal,worklist.size()-terminal);
}

