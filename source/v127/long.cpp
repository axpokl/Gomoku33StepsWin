#include "positions.hpp"
// Iterate through all actual branches, including long subtrees. In a
// PASS simulation keep the original white stone as a virtual obstacle.
// For each added real white x, prove the same strategy works against
// the stronger opponent holding BOTH stones. x==original is a direct use.
#include "transfer.hpp"
using Matrix127=array<Set127,225>;
struct NodeResult{
 unique_ptr<Matrix127> rows;
 Set127 pre,mixed,mixSame;
 vector<Byte> choices;
 Set127 extra,fast,unchanged;
 int unique=0,direct=0,virtualPass=0,same=0,other=0,anchors=0,fastOld=0,missing=0,nodes=0,us=0;
 vector<Byte> records;
};
vector<NodeResult> state127;
// Keep the first black move fixed. A later white y can select a different
// virtual source v. v cannot be x or y, and the entire source continuation
// must still work with the real white x already on the board.
static int rot127[8][225];
void combine(int i,const Page&p,const Set127&legal,const Set127*allow,const Set127*lost){
 auto&r=state127[i];auto&u=all[i];
 if((legal&~r.unchanged).none())return;
 vector<int> src;
 for(int v=0;v<225;v++)if(p.link[v])src.push_back(v);
 sort(src.begin(),src.end(),[&](int a,int b){
  if(p.move[a]!=p.move[b])return p.move[a]<p.move[b];
  return p.cap[a]<p.cap[b];});
 for(int j=0,k;j<int(src.size());j=k){
  int m=p.move[src[j]];k=j;
  while(k<int(src.size())&&p.move[src[k]]==m)++k;
  if(k-j<2)continue;
  Matrix127 hit{};
  Set127 group;int limits[225]{};
  for(int h=j;h<k;++h){
   int v=src[h],l=p.link[v];auto&c=state127[seen.at(l/8)];
   if(c.missing)continue;
   require(c.rows!=nullptr);
   for(int y=0;y<225;y++){
    int z=rot127[l%8][y];if(!legal[z]||z==v||z==m)continue;
    auto b=(*c.rows)[y]&c.pre;
    Set127 rotated;
    if(l%8==0)rotated=b;
    else for(int x=0;x<225;x++)if(b[x])rotated.set(rot127[l%8][x]);
    rotated.reset(v);hit[z]|=rotated&~lost[v];
   }
   int lim=p.cap[v];
   if(h==j||(h+1<k&&p.cap[src[h+1]]==lim))continue;
   auto ok=legal&allow[lim]&~group;ok.reset(m);
   for(int y=0;y<225&&ok.any();y++)if(legal[y]&&y!=m){
    bool occupied=ok[y];ok&=hit[y];if(occupied)ok.set(y);
   }
   group|=ok;
   for(int x=0;x<225;x++)if(ok[x])limits[x]=lim;
  }
  if(group.count()<2)continue;
  for(int x=0;x<225;x++)if(group[x]){
   if(p.move[x]==m)r.mixSame.set(x);
   if(!r.mixed[x]||m==p.move[x]){
    if(r.choices.empty())r.choices.resize(450);
    r.choices[x*2]=m;r.choices[x*2+1]=limits[x];
   }
  }
  r.mixed|=group;
 }
 r.unchanged|=r.mixSame;
}
void analyze(tactics::Engine&q,int i){
 auto&u=all[i];auto p=book.page(u.id);auto&r=state127[i];int d=u.ply+2;
 fill(q,u.b,1);
 Set127 legal,byLimit[34],allow[34];
 for(int w=0;w<225;w++)if(p.cap[w]){legal.set(w);byLimit[p.cap[w]].set(w);}
 for(int v=33;v>=1;v-=2)allow[v]=byLimit[v]|(v==33?Set127{}:allow[v+2]);
 require(!q.set[5].n&&!q.set[40].n&&!q.set[32].n);
 r.pre=r.extra=legal&~Transfer::gaps(q,24);Set127 lose[225];
 array<Set127,225> support{};
 int cap[225]{},order[225]{};Set127 same;
 for(int w=0;w<225;w++)if(legal[w]){
  int m=p.move[w],l=p.link[w];Set127 ok;
  q.update(w,8);require(!q.set[40].n);
  auto lost=lose[w]=Transfer::gaps(q,32);
  if(l){
   int j=seen.at(l/8);require(j>i&&all[j].ply==d);
   const auto &child=state127[j];require(child.direct+child.missing==225-d);
   if(child.missing){r.missing++;q.update(w,-8);r.extra.reset();continue;}
   for(int v=0;v<225;v++)if(child.extra[v])ok.set(transform(l%8,v));
   cap[w]=p.cap[w];
  }else{
   // Recompute the exact real-board response under its own deadline.
   Tested127 a;
   for(int ord:{0,1,2,3,4,5,6,7,48,64,80,128,144,192}){
    a=solve127(q,m,d,p.cap[w],legal,ord);
    if(a.total){order[w]=ord;break;}
   }
   if(!a.total){r.missing++;q.update(w,-8);r.extra.reset();continue;}
   ok=a.valid;cap[w]=a.total;r.nodes=max(r.nodes,a.nodes);r.us=max(r.us,a.us);
  }
  r.direct++;q.update(w,-8);
  ok&=~lost;ok.reset(m);ok.set(w);
  // In the augmented parent, white cannot play the occupied x itself.
  if(r.rows)(*r.rows)[w]=ok;
  r.extra&=ok;
  ok&=allow[cap[w]];
  require(ok[w]&&!ok[m]);
  if(ok.count()>=2){
   r.anchors++;support[w]=ok;
   for(int x=0;x<225;x++)if(ok[x]&&p.move[x]==m)same.set(x);
  }
 }
 fill(q,u.b,-1);
 auto matched=r.fast;auto unresolved=legal&~matched;
 Set127 recovered;
 // Prefer the existing response, then the tightest eligible alternative.
 for(int phase=0;phase<2;phase++){
  for(int lim=d;lim<=u.upper&&unresolved.any();lim+=2)for(int w=0;w<225;w++)if(cap[w]==lim&&support[w].any()){
   auto fresh=support[w]&unresolved;if(fresh.none())continue;
   for(int x=0;x<225;x++)if(fresh[x]){
    if(!phase&&p.move[x]!=p.move[w])continue;
    r.records.push_back(x);r.records.push_back(w);r.records.push_back(cap[w]);r.records.push_back(order[w]);
    unresolved.reset(x);recovered.set(x);
   }
  }
 }
 r.virtualPass=recovered.count();r.same=(same&recovered).count();r.other=r.virtualPass-r.same;
 r.unchanged|=same;r.unique=unresolved.count();
 combine(i,p,legal,allow,lose);
 r.mixed&=unresolved;
 require(r.direct+r.missing==225-u.ply&&r.unique+r.virtualPass+r.fast.count()==225-u.ply);
}
int main(){
 loadPositions();state127.resize(all.size());
 for(int t=0;t<8;t++)for(int x=0;x<225;x++)rot127[t][x]=transform(t,x);
 ifstream samefile("map/v127/retain.dat",ios::binary);
 ifstream in("map/v127/routes.dat",ios::binary);char magic[8];int ct;
 require(in.read(magic,8)&&!memcmp(magic,"G33PASS1",8)&&in.read((char*)&ct,4)&&ct==all.size());
 for(int i=0;i<ct;i++){
  int id;require(in.read((char*)&id,4));int n=in.get(),k=seen.at(id);require(n>=0&&k==i);auto p=book.page(id);
  for(int b=0;b<225;b+=8){int bits=samefile.get();require(bits>=0);state127[k].unchanged|=Set127(bits)<<b;}
  for(int j=0;j<n;j++){
   int m=in.get(),v=in.get(),kind=in.get();auto&u=state127[k];require(kind>=1&&kind<=3);
   for(int x=0;x<225;x+=8){
    int mask=in.get();require(mask>=0);
    for(int h=0;h<8;h++)if(mask>>h&1){
     int w=x+h;require(w<225&&!u.fast[w]&&p.cap[w]>=v&&m!=w);
     u.fast.set(w);if(p.move[w]==m)u.unchanged.set(w);
    }
   }
  }
 }
 require(in.peek()==EOF&&samefile.peek()==EOF);
 ofstream mixed("map/v127/mix.dat",ios::binary),statsMix("map/v127/mix_depth.csv"),keep("map/v127/ui.dat",ios::binary);
 mixed.write("G33MIX01",8);
 long long countMix[6]{};
 statsMix<<"white_ply,added,same,changed,remaining,any_same,all_covered\n";
 ofstream out("map/v127/long.dat",ios::binary),report("map/v127/long_depth.csv"),left("map/v127/remaining.csv");
 out.write("G33LONG1",8);report<<"white_ply,pages,real,proved_base,missing_base,usable_anchors,fast,extra_same,extra_changed,remaining,all_covered,zero,propagated_boards,max_us,max_nodes\n";
 left<<"page,white_ply,white_defenses\n";
 auto start=Clock::now();long long sum[14]{};int next=all.size();
 vector<unique_ptr<tactics::Engine>> engines;for(int k=0;k<18;k++)engines.emplace_back(make_unique<tactics::Engine>());
 for(int ply=27;ply>=1;ply-=2){
  int end=next;while(next&&all[next-1].ply==ply)--next;
  for(int i=next;i<end;i++)if(i)state127[i].rows=make_unique<Matrix127>();
  long long cnt[6]{};
  atomic<int> cursor{next},finished{0};vector<thread> crew;
  for(int k=0;k<18;k++)crew.emplace_back([&,k]{
   for(;;){int i=cursor++;if(i>=end)break;analyze(*engines[k],i);
    if(++finished%30000==0)printf("ply=%d pages=%d/%d time=%.1f\n",ply,int(finished),end-next,chrono::duration<double>(Clock::now()-start).count());
   }
  });
  for(auto&t:crew)t.join();
  for(int i=end;i<all.size()&&all[i].ply==ply+2;i++)state127[i].rows.reset();
  long long n[14]{};
  for(int i=next;i<end;i++){
   auto&u=state127[i];int id=all[i].id;
   require(u.records.size()==u.virtualPass*4);
   int stats[]={1,225-ply,u.direct,u.missing,u.anchors,int(u.fast.count()),u.same,u.other,u.unique,!u.unique,u.unique==225-ply,u.extra.any(),u.us,u.nodes};
   for(int j=0;j<14;j++){if(j<12)n[j]+=stats[j];else n[j]=max(n[j],(long long)stats[j]);}
   auto used=u.fast;
   if(u.virtualPass){
    out.write((char*)&id,4);out.put(u.virtualPass);out.write((char*)u.records.data(),u.records.size());
    for(int j=0;j<u.records.size();j+=4)used.set(u.records[j]);
   }
   require((u.mixed&used).none());
   int added=u.mixed.count(),same=(u.mixed&u.mixSame).count(),rem=u.unique-added;
   if(added){
    mixed.write((char*)&id,4);mixed.put(added);
    for(int x=0;x<225;x++)if(u.mixed[x]){mixed.put(x);mixed.put(u.choices.at(2*x));mixed.put(u.choices.at(2*x+1));}
   }
   used|=u.mixed;require((u.unchanged&~used).none());
   keep.write((char*)&id,4);
   for(int b=0;b<225;b+=8)keep.put(int(((u.unchanged>>b)&Set127(255)).to_ulong()));
   cnt[0]+=added;cnt[1]+=same;cnt[2]+=added-same;cnt[3]+=rem;cnt[4]+=u.unchanged.count();cnt[5]+=!rem;
   if(rem){
    auto p=book.page(id);left<<id<<","<<ply+1<<",";
    for(int w=0;w<225;w++)if(!used[w]&&p.cap[w])left<<pt(w);
    left<<"\n";
   }
  }
  statsMix<<ply+1;for(int j=0;j<6;j++){statsMix<<","<<cnt[j];countMix[j]+=cnt[j];}statsMix<<endl;
  report<<ply+1;for(int j=0;j<14;j++){report<<","<<n[j];if(j<12)sum[j]+=n[j];else sum[j]=max(sum[j],n[j]);}report<<endl;
  printf("white=%d pages=%lld added=%lld remaining=%lld missing=%lld seconds=%.2f\n",ply+1,n[0],n[6]+n[7],n[8],n[3],chrono::duration<double>(Clock::now()-start).count());
 }
 report<<"all";for(auto n:sum)report<<","<<n;report<<endl;
 statsMix<<"all";for(auto n:countMix)statsMix<<","<<n;statsMix<<endl;
 require(keep&&mixed&&statsMix&&!sum[3]);printf("mixed=%lld remaining=%lld same_options=%lld\n",countMix[0],countMix[3],countMix[4]);
 require(!next&&sum[1]==109406886&&out&&left&&report);
 printf("base=%lld missing=%lld anchors=%lld fast=%lld extra_same=%lld extra_changed=%lld remaining=%lld max_us=%lld max_nodes=%lld\n",sum[2],sum[3],sum[4],sum[5],sum[6],sum[7],sum[8],sum[12],sum[13]);
}
