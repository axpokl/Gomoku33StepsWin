// Recheck v124sym over the original compact game + corners. No runtime AI calls.
#define _WIN32_WINNT 0x0A00
#include "../v123/tactics.hpp"
#include "../game/compact.hpp"
#include "symmetry.hpp"
namespace s124{
const string outDir="map/v124sym/";
using namespace sym124;
struct Tally{int passed=0,slow=0,vcf=0,vct=0,us=0,nodes=0,len=0;};
Tally folded,pruned;
// Same scoring and D4 tie ordering as v120/policy, direct implementation for 12 whites.
int predict(Board b,int w){
 b[w]=8;
 auto key=[](const Board&b,int t){
  array<Byte,450> scores{};
  for(int z=0;z<225;++z)if(b[z])scores[transform(t,z)+(b[z]==1?0:225)]=1;
  return scores;
 };
 int t=0;for(int k=1;k<8;++k)if(key(b,k)>key(b,t))t=k;
 int score[225]{};
 for(auto l:cert::runs){
  int sum=0;for(int k=0;k<5;++k)sum+=b[l.first+k*l.step];
  int weight=sum==4?1000000:sum==32?20000:sum==3?500:sum==24?110:sum==2?8:sum==16?3:0;
  for(int k=0;k<5;++k)score[l.first+k*l.step]+=weight;
 }
 int m=-1;
 for(int z=0;z<225;++z)if(!b[z]&&(m<0||score[z]>score[m]||
      (score[z]==score[m]&&transform(t,z)<transform(t,m))))m=z;
 return m;
}
void checkTrace(const Board &pos,int len,int kind,const Trace &trace){
 cert::Reader cert{};auto b=pos;cert.three=kind==3;const auto *p=trace.data();
 cert.end=p+trace.size();
 require((kind==2||kind==3)&&len>0&&len<=12&&cert.skip(p,len)==cert.end);
 require(cert.replay(b.data(),p,len,true)<=len);
}
State proof(const Board &b,int d,int cap,Tally &t){
 State s;s.moves.resize(d);s.cap=cap;copy(b.begin(),b.end(),s.board.begin());
 s.solveLeaf();checkTrace(b,s.len,s.kind,s.trace);
 require(s.cap<=cap&&s.nodes<=5000);
 ++t.passed;t.vcf+=s.kind==2;t.vct+=s.kind==3;t.slow+=s.ms>10;
 t.us=max(t.us,int(s.ms*1000));t.nodes=max(t.nodes,s.nodes);t.len=max(t.len,s.len);return s;
}
struct Receipt{Board pos{};int len=0,kind=0;Trace bytes;};
void verifyPairs(){
 ifstream rp(outDir+"rapfi.csv");string line;require(getline(rp,line));
 ofstream csv(outDir+"checks.csv"),f(outDir+"traces.bin",ios::binary);
 csv<<"id,path,white,black,local_white,local_black,old_cap,old_child,rapfi,cap,group_frequency,evaluator_matches,kind,len,peak_nodes,peak_us,trace_bytes\n";
 int n=0,predicted=0,mainDefault=0;
 map<Key,int> uniqueWhite,uniqueBlack;set<pair<int,int>> groups;vector<Receipt> logs;
 for(auto &a:samples){
  State s;for(auto &x:split(a.path,' '))s.play(z(x));require(s.parent==a.page&&s.in);
  auto p=book.page(a.page);Board base{};for(int j=0;j<225;++j)base[j]=s.board[s.frame[j]];
  int m=s.local(z(a.move));Key before{},after{};
  for(auto white:{a.high,a.low}){
   int w=s.local(z(white));bool high=w==s.local(z(a.high));debugId=a.page;debugW=w;
   require(!base[w]&&!base[m]&&w!=m&&p.move[w]==m&&p.link[w]/8==(high?a.child:0)&&p.cap[w]==(high?a.cap:17));
   require(getline(rp,line));auto c=split(line);
   int d=s.ply()+2;require(c.size()==12&&stoi(c[0])==n++&&stoi(c[1])==a.page&&z(c[2])==z(white)&&z(c[3])==z(a.move));
   require(stoi(c[4])==d&&c[5]=="17"&&c[6]=="17"&&c[7]=="-M"+to_string(17-d)&&c[8]=="17"&&stoi(c[10])>0&&c[11]=="1");
   auto b=base;b[w]=8;Key kw=canonical(b);b[m]=1;Key kb=canonical(b);
   require(!b[s.local(z(c[9]))]&&!won(b,m)&&!won(b,w));
   if(high){before=kw;after=kb;}else require(before==kw&&after==kb);
   uniqueWhite[kw]++;uniqueBlack[kb]++;groups.emplace(a.page,m);
   bool pred=predict(base,w)==m;predicted+=pred;mainDefault+=p.rank[m]==1;
   int peak=0,peakNodes=0;State h;
   for(int r=0;r<3;++r){
    auto t=proof(b,d,17,folded);
    require(t.cap==17&&t.ms<=10);
    if(r)require(h.kind==t.kind&&h.len==t.len&&h.trace==t.trace);
    peak=max(peak,int(t.ms*1000));peakNodes=max(peakNodes,t.nodes);h=move(t);
   }
   f.put(h.kind);f.put(h.len);int bytes=h.trace.size();f.write((char*)&bytes,4);f.write((char*)h.trace.data(),bytes);
   logs.push_back({b,h.len,h.kind,h.trace});
   csv<<a.page<<','<<a.path<<','<<white<<','<<a.move<<','<<pt(w)<<','<<pt(m)<<','<<int(p.cap[w])<<','<<p.link[w]/8<<','<<c[7]<<",17,"<<p.freq[m]<<','<<pred<<','<<(h.kind==2?"VCF":"VCT")<<','<<h.len<<','<<peakNodes<<','<<peak<<','<<bytes<<'\n';
  }
 }
 csv.close();f.close();require(csv&&f&&rp.peek()==EOF&&n==12&&uniqueWhite.size()==6&&uniqueBlack.size()==6);
 ifstream saved(outDir+"traces.bin",ios::binary);
 for(auto &r:logs){
  int type=saved.get(),len=saved.get(),sz;
  require(saved.read((char*)&sz,4)&&sz>0&&sz==int(r.bytes.size())&&len==r.len&&type==r.kind);
  Trace trace(sz);require(saved.read((char*)trace.data(),sz)&&trace==r.bytes);checkTrace(r.pos,len,type,trace);
 }
 require(saved.peek()==EOF);
 printf("fixed_black_rapfi_17=%d unique_white_decisions=%zu unique_black_positions=%zu default_groups=%zu rank1=%d policy_exact=%d explicit_fallback=%d changed_black=0 folded=6 no_expansion_required=1\n",n,uniqueWhite.size(),uniqueBlack.size(),groups.size(),mainDefault,predicted,n-predicted);
 printf("VCT_runs=%d disk_replay=%zu max_len=%d max_nodes=%d max_us=%d VCF_runs=%d VCT_only_runs=%d\n",folded.passed,logs.size(),folded.len,folded.nodes,folded.us,folded.vcf,folded.vct);
}
struct Row{
 Board b{};int id=0,d=1,oldMax=0,newMax=0;
 bool keep=false;
};
void auditGraph(){
 auto oldEntries=book.entries;auto oldData=book.data;
 map<int,Page> original;
 for(auto &x:patches)original.emplace(x.id,book.page(x.id));
 applySymmetry124(book);
 require(equal(oldData.begin(),oldData.end(),book.data.begin()));
 int amended=0;
 for(int i=0;i<int(oldEntries.size());++i)if(book.entries[i]!=oldEntries[i]){
  require(original.count(i));++amended;
 }
 require(amended==3);
 vector<Row> rows(1);rows.reserve(520000);rows[0].b[112]=1;rows[0].keep=true;
 vector<int> idx(book.entries.size(),-1);idx[0]=0;
 int edges=0,links=0,removed=0,changed=0,oldEdges=0,oldLinks=0,immediate=0;
 for(int k=0;k<int(rows.size());++k){
  auto &u=rows[k];debugId=u.id;
  auto p=book.page(u.id);const Page&old=original.count(u.id)?original.at(u.id):p;
  for(int w=0;w<225;++w){
   debugW=w;
   require(bool(p.cap[w])==!u.b[w]&&old.move[w]==p.move[w]&&old.rank[w]==p.rank[w]&&old.freq[w]==p.freq[w]);
   if(!p.cap[w]){require(!p.link[w]&&!old.link[w]&&!old.cap[w]);continue;}
   ++oldEdges;edges+=u.keep;
   int m=p.move[w],l=p.link[w],prev=old.link[w],d=u.d+2,c=p.cap[w];
   require(!u.b[m]&&m!=w&&c>=d&&c%2&&c<=old.cap[w]&&old.cap[w]<=33);
   u.b[w]=8;require(!won(u.b,w));u.b[m]=1;
   bool five=won(u.b,m);if(five)require(!prev&&!l&&d==c);else require(c>=d+2);
   if(l!=prev||c!=old.cap[w]){
    bool seen=false;
    for(auto &x:patches)if(u.id==x.id)for(int i=0;i<x.n;++i)seen|=x.pair[i].white==w;
    require(seen&&u.keep&&prev&&!l&&c==17&&old.cap[w]>17);++changed;
   }
   if(prev){
    ++oldLinks;links+=u.keep&&l;
    int child=prev/8;require(child>0&&book.entries.at(child));
    if(idx[child]<0){
     idx[child]=int(rows.size());require(rows.size()<rows.capacity());auto &v=rows.emplace_back();v.id=child;v.d=d;
     for(int z=0;z<225;++z)v.b[z]=u.b[transform(prev%8,z)];
    }else{
     auto &v=rows.at(idx[child]);require(v.d==d&&idx[child]>k);
     for(int z=0;z<225;++z)require(v.b[z]==u.b[transform(prev%8,z)]);
    }
    if(u.keep&&l)rows.at(idx[child]).keep=true;
   }
   if(!u.keep&&!prev){
    if(five)++immediate;
    else proof(u.b,d,old.cap[w],pruned);
   }
   u.b[w]=u.b[m]=0;
  }
 }
 int recurred=0,ancestors=0,openings=0;vector<bool> affected(rows.size());
 for(int k=int(rows.size())-1;k>=0;--k){
  auto &u=rows[k];debugId=u.id;
  auto p=book.page(u.id);const Page&old=original.count(u.id)?original.at(u.id):p;
  removed+=!u.keep;affected[k]=original.count(u.id);
  for(int w=0;w<225;++w)if(p.cap[w]){
   debugW=w;
   int a=old.link[w]?rows.at(idx[old.link[w]/8]).oldMax:old.cap[w];
   int b=p.link[w]?rows.at(idx[p.link[w]/8]).newMax:p.cap[w];
   require(a==old.cap[w]&&b==p.cap[w]&&b<=a);
   if(u.keep&&p.link[w]){
    ++recurred;int v=idx[p.link[w]/8];require(rows[v].keep);
    if(affected[v])affected[k]=true;
   }
   u.oldMax=max(u.oldMax,a);u.newMax=max(u.newMax,b);
   if(k==0){require(a==b);++openings;}
  }
  require(u.oldMax==u.newMax);if(affected[k])++ancestors;
 }
 require(changed==6&&recurred==links&&rows[0].newMax==33&&affected[0]&&openings==224);
 require(oldEdges-oldLinks-(edges-links)==pruned.passed+immediate-6);
 printf("old_pages=%zu old_white=%d old_links=%d old_leaves=%d removed_pages=%d removed_leaves=%d old_five=%d old_replayed=%d old_slow=%d old_peak_us=%d\n",rows.size(),oldEdges,oldLinks,oldEdges-oldLinks,removed,pruned.passed+immediate,immediate,pruned.passed,pruned.slow,pruned.us);
 printf("new_pages=%zu new_white=%d new_links=%d new_leaves=%d changed_pages=%d changed_pairs=%d unchanged_defenses=%d child_max_equal=%d parent_path_pages=%d ancestor_cap_changes=0 openings_unchanged=%d root=%d\n",rows.size()-removed,edges,links,edges-links,amended,changed,edges-changed,recurred,ancestors,openings,rows[0].newMax);
 for(auto &a:samples)for(auto white:{a.high,a.low}){
  State s;for(auto &x:split(a.path,' '))s.play(z(x));s.play(z(white));
  require(s.expected==z(a.move)&&s.cap==17);s.play(s.expected);
  require(s.in&&s.cap==17&&s.parent<0&&s.kind>=2&&s.nodes<=5000&&s.len<=12&&s.ms<=10);
 }
 printf("runtime_paths=12 missing_white=0 invalid_link=0 cap_inversions=0 other_changed_branches=0 extra_decoded_bytes=%zu\n",book.data.size()-oldData.size());
}
}
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();openCompact(book);applyCorners(book);
 s124::verifyPairs();s124::auditGraph();
}
