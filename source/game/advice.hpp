struct Hint{int cap=0,rank=0,kind=0,black=-1,matches=0,nodes=0,estimate=0,other=-1;};
Hint hints[225];
State replies[225];
// Display-only grouping. No legal move, book rank or proof is discarded.
namespace display {
array<int,225> representative,replyGroup,size;
int mainGroup=-1,groups=0,classes=0,singles=0;
void classify(){
 auto frames=panel::framesOf(game());
 groups=classes=singles=0;mainGroup=-1;size.fill(0);
 auto canonical=[&](int z){int first=z;for(int t:frames)first=min(first,transform(t,z));return first;};
 for(int z=0;z<225;z++)if(hints[z].cap){
  representative[z]=canonical(z);classes+=representative[z]==z;
  replyGroup[z]=canonical(hints[z].black);size[replyGroup[z]]++;
 }
 for(int z=0;z<225;z++)if(size[z]){
  groups++;singles+=size[z]==1;
  if(mainGroup<0||size[z]>size[mainGroup])mainGroup=z;
 }
  // Rank once per reply orbit. A rank is display metadata, never a move selector.
  vector<int> order;
  for(int g=0;g<225;g++)if(size[g])order.push_back(g);
  stable_sort(order.begin(),order.end(),[](int a,int b){return size[a]>size[b];});
  int ranks[225]{};
  for(int i=0;i<int(order.size());i++)ranks[order[i]]=i+1;
  for(int w=0;w<225;w++)if(hints[w].cap){
   int g=replyGroup[w];
   hints[w].rank=ranks[g];hints[w].matches=size[g];
  }
}
bool visible(int z){
 if(!hints[z].cap||!overlay)return false;
 if(overlay==2)return representative[z]==z;
 if(overlay==3)return replyGroup[z]!=mainGroup;
 if(overlay==4)return size[replyGroup[z]]==1;
 return true;
}
}

int scanDone=0,queued=0,found=0;
int effort(int nodes){return nodes<=0?0:nodes<10?1:nodes<100?2:nodes<1000?3:4;}
void chooseWhite(){
 display::classify();
 recommended=-1;long long best=-1;
 for(int z=0;z<225;z++)if(hints[z].cap){
  auto&a=hints[z];
  long long score=a.cap*1000000000LL+effort(a.nodes)*10000000LL+
   (game().ply()==1?oldTarget[z]*10000:0)+a.nodes*32-abs(z%15-7)-abs(z/15-7);
  if(score>best){best=score;recommended=z;}
 }
}
vector<pair<int,int>> equivalents[225];
vector<panel::Request> requests(){
 vector<panel::Request> jobs;auto&s=game();
 for(auto&v:equivalents)v.clear();
 auto frames=panel::framesOf(s);
 bool seen[225]{};
 for(int z=0;z<225;z++)if(!seen[z]&&hints[z].cap>s.ply()+4){
  int worst=0;
  for(int t:frames){
   int w=transform(t,z);if(seen[w]||hints[w].cap<=s.ply()+4)continue;
   seen[w]=true;equivalents[z].push_back({t,w});worst=max(worst,hints[w].cap);
  }
  jobs.push_back({z,worst});
 }
 stable_sort(jobs.begin(),jobs.end(),[&](auto a,auto b){
  auto key=[&](int w){return (s.ply()==1&&oldTarget[w]&&hints[w].cap>oldTarget[w]?100000:0)+
   1000*hints[w].cap-abs(w%15-7)-abs(w/15-7);};
  return key(a.square)>key(b.square);
 });return jobs;
}
void simulate(State&before,int z){
  before.play(z);int m=before.expected;
  State after=before;after.play(m);
  // Save the actual trace too. Clicking a point must play the displayed line,
  // even when its second search would have a different wall-clock duration.
  if(after.parent<0&&!after.winner&&before.parent>=0){
   before.parent=-1;before.trace=after.trace;before.kind=after.kind;
   before.len=after.len;before.nodes=after.nodes;before.ms=after.ms;
  }
  before.cap=after.cap;before.moves.back().cap=after.cap;
  before.moves.back().kind=before.kind;
}
void analyze(){
 panel::stop();auto start=Clock::now();scanDone=queued=found=0;
 fill_n(hints,225,Hint{});auto&s=game();recommended=-1;
 duel::reset();
 if(s.winner)return;
 if(!s.in){if(human==2)duel::analyze(s,start);return;}
 if(s.ply()%2==0){recommended=s.expected;return;}
 for(int z=0;z<225;z++)if(!s.board[z]){
  auto&before=replies[z];before=s;simulate(before,z);int m=before.expected;auto&after=before;
  hints[z]={after.cap,after.group,after.kind,m,after.matches,after.nodes};
 }
 chooseWhite();
 if(!silent&&ai&&(human!=1||review)){
  auto jobs=requests();queued=int(jobs.size());panel::launch(window,s,move(jobs),start,millis[duel::budgetIndex()]);
 }
}
bool acceptProof(State&b,int m,int total){
 if(m<0||m>=225||b.board[m]||total>=b.cap||total>b.ply()+13||total<=b.ply()||total%2==0)return false;
 if(b.won(m,1))return false; // already handled before external search
 auto&q=*solver;
 for(int i=0;i<225;i++)if(b.board[b.frame[i]])q.update(i,b.board[b.frame[i]]);
 int lm=b.local(m);q.update(lm,1);
 auto begin=Clock::now();int len=q.solve(total-b.ply()-1,5000);
 double ms=chrono::duration<double,milli>(Clock::now()-begin).count();
 q.update(lm,-1);for(int i=0;i<225;i++)if(b.board[b.frame[i]])q.update(i,-b.board[b.frame[i]]);
 if(len<=0||ms>10||q.nodes>5000||q.out.empty()||b.ply()+1+len>total)return false;
 if(b.expected!=m)b.group=b.matches=0;
 b.parent=-1;b.expected=m;b.cap=b.ply()+1+len;b.len=len;b.ms=ms;b.nodes=q.nodes;b.kind=q.three?3:2;b.trace=q.out;
 b.moves.back().cap=b.cap;b.moves.back().kind=b.kind;b.moves.back().rank=b.group;
 return true;
}
void singleCandidate(int z,int m,int total){
 if(unsigned(z)>=225||unsigned(m)>=225||!hints[z].cap||game().board[m]||m==z)return;
 auto&a=hints[z];if(total>=a.cap||total<=game().ply()+1||total%2==0)return;
 auto&b=replies[z];
 if(acceptProof(b,m,total)){
  a={b.cap,b.group,b.kind,m,b.matches,b.nodes};chooseWhite();
 }else{a.estimate=total;a.other=m;}
}
void candidate(int z,int m,int total){
 if(unsigned(z)<225&&unsigned(m)<225)
  for(auto[t,w]:equivalents[z])singleCandidate(w,transform(t,m),total);
}
