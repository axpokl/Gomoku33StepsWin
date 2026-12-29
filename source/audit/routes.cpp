// Read only the v121 baseline and the v122 delta. Derive actual upper bounds,
// check the white2 report, and attribute outstanding defenses to their opening.
#define AUDIT_LIBRARY
#include "trace.cpp"
int main(int argc,char**argv){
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
 map<int,vector<int>> groups;
 for(int k=0;k<int(g.size());k++)if(reach[k]){
  auto p=book.page(g[k].id);
  for(int w=0;w<225;w++)if(p.cap[w]){
   changed+=!!overrideMove[k][w];
   if(!overrideMove[k][w]&&p.link[w])reach[ix.at(p.link[w]/8)]=1;
   if(!k){require(p.link[w]);groups[ix.at(p.link[w]/8)].push_back(w);}
  }
 }
 require(changed==count&&groups.size()==35);
 string line;ifstream in("map/v122/limits.csv");require(getline(in,line));int n=0,ok=0;
 while(getline(in,line)){
  auto r=split(line);int w=z(r[0]);n++;require(stoi(r[2])==base[0].cap[w]&&stoi(r[4])==cap[0][w]);
  ok+=cap[0][w]<=base[0].cap[w];
 }
 require(n==224);
 ofstream out("map/v122/opening35.csv");
 out<<"white2,source,all_white2,target,trial,excess,white4_over,unique_late_parents,late_leaf_edges,one_defense_left,example_path_to_late_leaf\n";
 int sum=0;
 for(auto&item:groups){
  int root=item.first,w=item.second.front(),limit=base[0].cap[w];
  auto h=book.page(0);
  string whites;
  for(int x:item.second){require(base[0].cap[x]==limit);whites+=pt(x)+" ";}
  whites.pop_back();
  vector<int> pending(g.size());pending[root]=1;
  int over=0,parents=0,leaf=0,one=0;
  for(int k=root;k<int(g.size());k++)if(pending[k]&&hi[k]>limit){
   parents++;auto p=book.page(g[k].id);int bad=0;
   for(int j=0;j<225;j++)if(cap[k][j]>limit){
    bad++;if(k==root)over++;
    if(overrideMove[k][j]||!p.link[j])leaf++;else pending[ix.at(p.link[j]/8)]=1;
   }
   one+=bad==1;
  }
  string seq="";
  if(hi[root]>limit){
   seq="h8 "+pt(w)+" "+pt(h.move[w]);
   int frame[225],next[225];for(int i=0;i<225;i++)frame[i]=transform(h.link[w]%8,i);
   int k=root;
   for(;;){
    auto p=book.page(g[k].id);int j=0;while(j<225&&cap[k][j]!=hi[k])j++;
    require(j<225);
    int m=overrideMove[k][j]?overrideMove[k][j]-1:p.move[j];
    seq+=" "+pt(frame[j])+" "+pt(frame[m]);
    if(overrideMove[k][j]||!p.link[j])break;
    int l=p.link[j];for(int i=0;i<225;i++)next[i]=frame[transform(l%8,i)];
    copy_n(next,225,frame);k=ix.at(l/8);
   }
  }
  sum+=int(item.second.size())*over;
  out<<pt(w)<<","<<(base[0].link[w]?"wl":"v87")<<","<<whites<<","<<limit<<","<<hi[root]<<","<<max(0,hi[root]-limit)<<","<<over<<","<<parents<<","<<leaf<<","<<one<<","<<seq<<"\n";
 }
 require(out.good());
 printf("delta=%d classes=%zu white2_ok=%d/224 white4_over=%d root=%d\n",count,groups.size(),ok,sum,hi[0]);
 return (argc>1&&string(argv[1])=="--strict"&&ok!=224)?3:0;
}
