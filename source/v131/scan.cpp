#include "base.hpp"
#include "../v84/cores.h"
#include "../v127/transfer.hpp"
vector<Board> learned;
Page makePage(int id){
 auto&r=rows[seen[id]];Page p;
 for(int w=0;w<225;w++){p.cap[w]=r.cap[w];p.move[w]=r.m[w];p.link[w]=r.link[w];}
 return p;
}
struct Route{
 int m,source,total,kind,weight;Set127 ok;
};
struct Summary127{
 int best=99,move=-1,coverage=0,sharedBest=99;
 int id,d,n,tries=0,pass=0,used=0,quick=0,multi=0,alt=0,old=0,same=0,change=0,more=0,withAlt=0;
 int high=0,nodes=0,us=0;
 Set127 matched,retain;
 vector<Byte> saved;
};
void analyze(tactics::Engine&q,const Position&u,Summary127&out){
 auto pg=makePage(u.id);auto&r=out;
 r.id=u.id;r.d=u.ply;r.n=225-u.ply;
 Set127 legal;int minCap[225]{},freq[225]{},d=r.d+2;
 vector<int> actions;
 for(int w=0;w<225;w++)if(pg.cap[w]){
  legal.set(w);int m=pg.move[w];
  if(!freq[m]++)actions.push_back(m);
  if(!minCap[m]||pg.cap[w]<minCap[m])minCap[m]=pg.cap[w];
 }
 r.tries=actions.size();require(legal.count()==r.n);
 stable_sort(actions.begin(),actions.end(),[&](int a,int b){
  return minCap[a]!=minCap[b]?minCap[a]<minCap[b]:freq[a]>freq[b];
 });
 fill(q,u.b,1);
 vector<Route> plans;
 auto candidate=[&](int m,int source,int goal,int order=0){
  auto a=solve127(q,m,d,goal,legal,order);
  if(!a.total)return false;
  r.pass++;r.nodes=max(r.nodes,a.nodes);r.us=max(r.us,a.us);r.high=max(r.high,a.total-d);
  auto ok=a.valid;
  for(int w=0;w<225;w++)if(pg.cap[w]<a.total)ok.reset(w);
  // An answer to a single defense does not compress two branches.
  if(a.total<r.best||(a.total==r.best&&int(ok.count())>r.coverage)){
   r.best=a.total;r.move=m;r.coverage=int(ok.count());
  }
  if(ok.count()>=2)r.sharedBest=min(r.sharedBest,a.total);
  if(ok.count()>=2)plans.push_back({m,source,a.total,a.kind,int(ok.count()),ok});
  return true;
 };
 for(int m:actions){
  // Test each distinct previously played black response. Do not drop
  // slower lines simply because the quickest black move was found.
  if(!candidate(m,0,minCap[m])&&minCap[m]<min(u.upper,d+12))
   candidate(m,0,u.upper);
 }
 // Also look for independent choices that the published book never uses.
 // The attack search only orders moves. A candidate must pass solve127.
 Set127 existing;
 for(auto&a:plans)existing|=a.ok;
 if(existing!=legal){
  int spare=-1;
  for(int j=0;j<q.set[4].n;j++){
   int m=*q.gaps(q.set[4].ids[j]);if(!freq[m]){spare=m;break;}
  }
  if(spare<0&&u.upper>=d+2&&!q.set[4].n){
   q.nodes=0;q.budget=350;q.cut=false;q.out.clear();q.saved.clear();q.three=true;q.order=0;++q.epoch;
   if(q.attack(min(13,u.upper-d+1),nullptr)>0&&!q.out.empty()&&!freq[q.out[0]])spare=q.out[0];
   if(spare<0){
    int score[225]{},best=0;
    for(int s:{3,2})for(int j=0;j<q.set[s].n;j++){
     auto holes=q.gaps(q.set[s].ids[j]);
     for(int t=0;t<5-s;t++){
      int m=holes[t];if(!freq[m]&&(score[m]+=s==3?100:1)>best){best=score[m];spare=m;}
     }
    }
   }
  }
  if(spare>=0){r.alt++;candidate(spare,1,u.upper);}
 }
 fill(q,u.b,-1);
 stable_sort(plans.begin(),plans.end(),[](auto&a,auto&b){
  
  if(a.total!=b.total)return a.total<b.total;
  return a.weight>b.weight;
 });
 for(auto&a:plans){
  if(!a.source){if(!r.quick)r.quick=a.weight;r.multi++;}
  auto fresh=a.ok&~r.matched;
  if(!a.source)r.old+=(int)fresh.count();else r.more+=(int)fresh.count();
  if(fresh.any()){
   r.used++;r.saved.push_back(a.m);r.saved.push_back(a.total);r.saved.push_back(a.kind);
   for(int j=0;j<225;j+=8){
    int byte=0;for(int k=0;k<8&&k+j<225;k++)if(fresh[j+k])byte|=1<<k;
    r.saved.push_back(byte);
   }
  }
  r.matched|=a.ok;
  for(int w=0;w<225;w++)if(a.ok[w]&&pg.move[w]==a.m)r.retain.set(w);
 }
 r.same=r.retain.count();r.withAlt=r.matched.count();r.change=r.withAlt-r.same;
 require(r.old+r.more==r.withAlt);r.old=existing.count();r.more=r.withAlt-r.old;
 require(r.old+r.more==r.withAlt&&r.withAlt<=r.n&&r.old>=r.quick&&r.same<=r.old);
}

// Iterate through all actual branches, including long subtrees. In a
// PASS simulation keep the original white stone as a virtual obstacle.
// For each added real white x, prove the same strategy works against
// the stronger opponent holding BOTH stones. x==original is a direct use.

using Matrix127=array<Set127,225>;
struct NodeResult{
 int best=99,move=-1,anchor=-1,hits=0,sharedBest=99;
 int used[4]{},retry=0,slow=0,high=0,peak=0,primary=0,primarySame=0;
 vector<Byte> hints;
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
   r.sharedBest=min(r.sharedBest,limits[x]);if(p.move[x]==m)r.mixSame.set(x);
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
 auto&u=all[i];auto p=makePage(u.id);auto&r=state127[i];int d=u.ply+2;
 Summary127 fast;
 analyze(q,u,fast);
 r.fast=fast.matched;r.unchanged=fast.retain;
 r.sharedBest=fast.sharedBest;r.best=fast.best;r.move=fast.move;r.hits=fast.coverage;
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
   Tested127 a;int first=0;
   int ntry=0;int hint=learned.empty()?0:learned[i][w];
   for(int ord:{hint,0,1,2,3,4,5,6,7,48,64,80,128,144,192,224,19,57,113,164,177,195,213,253}){
    if(ntry&&ord==hint)continue;
    auto trial=solve127(q,m,d,p.cap[w],legal,ord);
    if(!ntry++){
     first=trial.nodes;
     if(!trial.total)r.retry++;
     else if(trial.us>=1000||trial.nodes>850)r.slow++;
    }
    if(!trial.total)continue;
    if(!a.total||trial.total<a.total||(trial.total==a.total&&trial.nodes<a.nodes)){
     a=trial;order[w]=ord;
    }
    if(!learned.empty()||(a.nodes<=850&&a.us<1000))break;
   }
   if(!a.total){
    for(int more=0;more<256&&!a.total;more++){
     auto x=solve127(q,m,d,p.cap[w],legal,more);if(x.total){a=x;order[w]=more;}
    }
   }
   if(!a.total){printf("UNSOLVED page=%d w=%d m=%d d=%d cap=%d\n",u.id,w,m,d,int(p.cap[w]));r.missing++;q.update(w,-8);r.extra.reset();continue;}
   r.used[a.kind]++;r.peak=max(r.peak,a.us);
   if(order[w]){r.hints.push_back(w);r.hints.push_back(order[w]);}
   ok=a.valid;cap[w]=a.total;r.nodes=max(r.nodes,a.nodes);r.us=max(r.us,a.us);
  }
  r.direct++;q.update(w,-8);
  ok&=~lost;ok.reset(m);ok.set(w);
  // In the augmented parent, white cannot play the occupied x itself.
  if(r.rows)(*r.rows)[w]=ok;
  r.extra&=ok;
  ok&=allow[cap[w]];
  require(ok[w]&&!ok[m]);
  if(cap[w]<r.best||(cap[w]==r.best&&int(ok.count())>r.hits)){
   r.best=cap[w];r.move=m;r.hits=int(ok.count());r.anchor=w;
  }
  if(ok.count()>=2){
   r.sharedBest=min(r.sharedBest,cap[w]);r.anchors++;support[w]=ok;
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
 if(!r.missing)for(int w=0;w<225;w++)if(p.cap[w])require(r.best<=p.cap[w]);
 require(r.direct+r.missing==225-u.ply&&r.unique+r.virtualPass+r.fast.count()==225-u.ply);
}

int main(int argc,char**argv){
 string name=argc>1?argv[1]:"pruned";
 readRows(name);
 DWORD_PTR fast=preferred84(GetCurrentProcess());int pool=fast?min(14,__builtin_popcountll(fast)):12;
 if(fast)SetProcessAffinityMask(GetCurrentProcess(),fast);
 printf("workers=%d performance_mask=%llx\n",pool,(unsigned long long)fast);
 for(auto&v:all)v.upper=rows[seen[v.id]].high;
 if(name!="pruned"){
  learned.resize(all.size());ifstream prior(base129+"prior_order.csv");string line;
  require(getline(prior,line));
  while(getline(prior,line)){auto a=split(line);int i=seen.at(stoi(a[0]));if(i>=0)learned[i][stoi(a[1])]=stoi(a[2]);}
 }
 state127.resize(all.size());
 ofstream exceptions(base129+name+"_ordinary.csv");
 exceptions<<"page,white_ply,ordinary_min,pass,pass_move,pass_anchor,pass_hits,shared_min,reason\n";
 long long noOrdinary=0,noShared=0,lateShared=0,latePass=0;
 for(int t=0;t<8;t++)for(int x=0;x<225;x++)rot127[t][x]=transform(t,x);
 ofstream data(base129+name+"_mask.tmp",ios::binary),order(base129+name+"_order.csv"),stats(base129+name+"_summary.csv"),missing(base129+name+"_missing.csv");
 stats<<"white_ply,pages,legal,same_black,shared,ordinary,direct_default,virtual_default,primary_single,fastest_over_ordinary,first_failed,first_expensive,hints,missing,vc5,vcf,vct,max_nodes,max_us\n";
 order<<"page,white,order\n";missing<<"page,missing\n";
 auto start=Clock::now();long long sum[18]{};int next=all.size();
 for(int ply=all.back().ply;ply>=1;ply-=2){
  int end=next;while(next&&all[next-1].ply==ply)--next;
  for(int i=next;i<end;i++)if(i)state127[i].rows=make_unique<Matrix127>();
  parallel129(next,end,[&](int i,tactics::Engine&q,int){analyze(q,i);},pool);
  for(int i=end;i<all.size()&&all[i].ply==ply+2;i++)state127[i].rows.reset();
  long long subtotal[18]{};
  for(int i=next;i<end;i++){
   auto&r=state127[i];auto&v=all[i];auto&p=rows[i];auto shared=r.fast|r.mixed;
   for(int k=0;k<r.records.size();k+=4)shared.set(r.records[k]);
   int older=99;for(int w=0;w<225;w++)if(p.cap[w]&&!shared[w])older=min(older,int(p.cap[w]));
   require((r.unchanged&~shared).none());
   if(older==99)noOrdinary++;
   else if(r.sharedBest==99||r.sharedBest>older||r.best>older){
    noShared+=r.sharedBest==99;lateShared+=r.sharedBest!=99&&r.sharedBest>older;latePass+=r.best>older;
    exceptions<<v.id<<","<<ply+1<<","<<older<<","<<r.best<<","<<(r.move<0?"":pt(r.move))<<","<<(r.anchor<0?"":pt(r.anchor))<<","<<r.hits<<","<<r.sharedBest<<","<<(r.sharedBest==99?"none":"slower")<<"\n";
   }
   int n=225-ply,cover=shared.count();
   int cnt[]={1,n,int(r.unchanged.count()),cover,n-cover,r.anchor<0,r.anchor>=0,r.hits<2,r.best>older,r.retry,r.slow,int(r.hints.size()/2),r.missing,r.used[1],r.used[2],r.used[3],r.nodes,r.us};
   for(int a=0;a<18;a++){if(a<16)subtotal[a]+=cnt[a];else subtotal[a]=max(subtotal[a],(long long)cnt[a]);}
   if(r.missing)missing<<v.id<<","<<r.missing<<endl;
   for(size_t k=0;k<r.hints.size();k+=2)order<<v.id<<","<<int(r.hints[k])<<","<<int(r.hints[k+1])<<"\n";
   data.write((char*)&v.id,4);data.put(r.move);data.put(r.best);data.put(r.anchor);data.put(r.hits);
   for(int w=0;w<225;w+=8)data.put(((r.unchanged>>w)&Set127(255)).to_ulong());
   vector<Byte>().swap(r.choices);vector<Byte>().swap(r.records);vector<Byte>().swap(r.hints);
  }
  stats<<ply+1;for(int a=0;a<18;a++){stats<<","<<subtotal[a];if(a<16)sum[a]+=subtotal[a];else sum[a]=max(sum[a],subtotal[a]);}stats<<endl;
  printf("white=%d pages=%d shared=%lld missing=%lld hints=%lld seconds=%.2f\n",ply+1,end-next,subtotal[3],subtotal[12],subtotal[11],chrono::duration<double>(Clock::now()-start).count());
 }
 stats<<"all";for(auto n:sum)stats<<","<<n;stats<<endl;
 require(order&&missing&&stats&&data&&!sum[8]);
 printf("total=%lld default=%lld same=%lld missing=%lld\n",sum[1],sum[3],sum[2],sum[12]);
 printf("all_shared=%lld no_shared=%lld shared_slower=%lld pass_slower=%lld\n",noOrdinary,noShared,lateShared,latePass);
 return sum[12]?3:0;
}
