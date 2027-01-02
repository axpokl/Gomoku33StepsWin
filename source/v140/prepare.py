from pathlib import Path
import csv
def read(f):
 with open('map/'+f+'.csv',encoding='utf-8-sig') as file:return {int(r[0]):r for r in list(csv.reader(file))[1:]}
a=read('v139/本轮逐节点结果');p=read('v139/pending');j=read('v137/round14jobs');g=read('v137/round14')
ids=sorted(set(j)&set(p),key=lambda k:(a[k][1].endswith('未补齐'),int(g[k][6]),k))
assert len(ids)==1544
with open('map/v140/round17jobs.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow('task deadline path ply parent found block reason'.split())
 for k in ids:
  assert 0<int(j[k][5])<=int(p[k][4])
  w.writerow(j[k])
def src(n):return Path('source/'+n).read_text(encoding='utf-8-sig')
def save(n,s):Path('source/v140/'+n+'.cpp').write_text(s,encoding='utf8')
s=src('v137/checked16.cpp').replace('map/v137/','map/v140/').replace('start130();','setbuf(stdout,nullptr);start130();readWl();')
s=s.replace('// A failed',src('v135/original_lines.hpp').split('\n',1)[1]+'''
int narrow(const Board&b,int cap){int v=target(b).cap;return v?min(v,cap):cap;}
thread_local int block, deepest;
thread_local map<Board,vector<Proposal>> memo;
thread_local int rootLimit;
 // A failed''')
s=s.replace(' CheckedRef ref(b);',''' cap=narrow(b,cap);
 if(ply+2>cap)return false;
 auto cached=memo.find(b);
 if(cached!=memo.end()&&cached->second.back().cap<=cap){
  high=cached->second.back().cap;
  proof.insert(proof.end(),cached->second.begin(),cached->second.end()-1);return true;
 }
 auto initial=proof.size();
 CheckedRef ref(b);''')
s=s.replace(' int d=ply+2;', ''' vector<Proposal> good;
 for(auto&e:page.edges){
  Board a=b;a[e.w]=8;int c=narrow(a,cap);a[e.m]=1;c=narrow(a,c);
  if(e.cap<=c)good.push_back(e);else page.missing.push_back(e.w);
 }
 page.edges.swap(good);
 int d=ply+2;''').replace('if(page.missing.size()>40)return false;','if(depth&&page.missing.size()>60)return false;')
s=s.replace('  bool solved=false;', '''  int limit=narrow(white,cap);
  if(limit<d)return false;
  bool solved=false;''')
s=s.replace('if(calls135<64)','if(calls135<350)').replace('cap,650000,4','limit,420000,2').replace('for(int frame:{0,5})','for(int frame:{6})').replace('calls135>=64','calls135>=350').replace('cap,frame?950000:160000,frame','limit,1400000,frame')
s=s.replace('  int popular=', '''  if(limit<cap||target(white).cap)for(auto item:wlMoves(white,limit))add(item.second);
  int popular=''')
s=s.replace('auto h=direct130(q,after,d,cap);','int allowed=narrow(after,limit);if(allowed<d)continue;auto h=direct130(q,after,d,allowed);').replace('all[child.i].upper<=cap','all[child.i].upper<=allowed').replace('depth<6&&d+2<=cap&&next.size()<12','depth<9&&d+2<=allowed&&next.size()<3').replace('extend135(after,d,cap','extend135(after,d,limit')
s=s.replace('if(!solved)return false;', '''if(!solved){if(!depth)block=w;deepest=max(deepest,depth);return false;}''')
s=s.replace(' return true;\n}\nvoid expand',''' if(depth&&proof.size()-initial<8000){
  auto&saved=memo[b];saved.assign(proof.begin()+initial,proof.end());saved.push_back({b,0,0,high,d,true});
 }
 return true;
}
void expand''').replace('budget=160','budget=(rootLimit?380:58)').replace('if(extend135(b,d,cap','Board wh=a.pos;wh[w]=8;cap=narrow(wh,cap);if(extend135(b,d,cap')
s=s.replace('int j=todo.at(index);','int j=todo.at(index);memo.clear();block=-1;deepest=0;rootLimit=index<78;').replace('entries,total','entries,total,failed_white,depth').replace('proof.back().cap)<<"\\n"','proof.back().cap)<<","<<(block<0?"":pt(block))<<","<<deepest<<"\\n"').replace('++n%100','++n%10')
save('expand',s)
save('entry',src('v137/entry139.cpp').replace('map/v137/','map/v140/').replace('map/v139/','map/v140/'))
s=src('v137/audit139.cpp').replace('map/v139/','map/v140/').replace(':16;require',':17;require').replace('rounds<=16','rounds<=18').replace('n<=7?dest136:dest137','n<=7?dest136:n>=17?dest138:dest137')
save('audit',s)
