from pathlib import Path
import csv
p=Path('map/v141');s=Path('source/v141')
def rows(f):return list(csv.reader(open(p/f)))
prior={r[0] for r in rows('round19.csv')[1:]}
jobs=[r for r in rows('round19jobs.csv') if r[0] not in prior]
assert len(jobs)==1139
with open(p/'round21jobs.csv','w',newline='') as f:csv.writer(f).writerows(jobs)
h=r'''
void save141(ofstream&out,int id,const vector<Proposal>&v){
 int n=-int(v.size());require(n<0);out.write((char*)&id,4);out.write((char*)&n,4);
 const Board* b=nullptr;
 for(auto&e:v){
  if(!b||*b!=e.b){out.put(char(255));out.write((char*)e.b.data(),225);b=&e.b;}
  out.put(char(e.w));out.put(char(e.m));out.put(char(e.cap));out.put(char(e.d+64*e.inner));
 }
 require(out);
}
bool get141(ifstream&in,int&id,vector<Proposal>&v){
 if(in.peek()==EOF)return false;int n;require(in.read((char*)&id,4)&&in.read((char*)&n,4)&&n);
 v.resize(abs(n));if(n>0){require(in.read((char*)v.data(),sizeof(Proposal)*n));return true;}
 Board b{};
 for(auto&e:v){
  int w=in.get();if(w==255){require(in.read((char*)b.data(),225));w=in.get();}
  int m=in.get(),c=in.get(),d=in.get();require(in&&w<225&&m<225&&c<=33&&d<100);
  e={b,w,m,c,d%64,d>=64};
 }
 return true;
}
'''
(s/'large.hpp').write_text(h)
def change(n):
 z=(s/(n+'.cpp')).read_text(encoding='utf-8-sig')
 z=z.replace('int main(', '#include "large.hpp"\nint main(',1).replace('get130(','get141(').replace('require(proof.size()<300000);save130','save141')
 return z
z=change('expand')
z=z.replace('for(int n:{36000,240000,1200000})','for(int n:{6000,65000,650000})').replace('n==36000?3:n==240000?7:0','n==6000?1:n==65000?4:6')
z=z.replace('  if(moves.empty()){','''  int popularMove=max_element(freq,freq+225)-freq;
  bool copied=false;
  if(moves.empty()&&page.missing.size()>15&&freq[popularMove]>=3&&!white[popularMove]){
    add(popularMove);confirmed=popularMove;copied=true;
  }
  again141:
  if(moves.empty()){''')
z=z.replace('if(solved&&!depth)finishCount++;','''if(!solved&&copied){moves.clear();copied=false;confirmed=-1;goto again141;}
  if(solved&&!depth)finishCount++;''')
z=z.replace('if(depth&&proof.size()-initial<8000)','if(depth&&proof.size()-initial<8000&&memo.size()<256)')
z=z.replace('  if(limit<cap||target','  if(!copied){if(limit<cap||target').replace('  vector<int> next;', '  }\n  vector<int> next;')
(s/'wide.cpp').write_text(z)
(s/'wideentry.cpp').write_text(change('entry'))
(s/'wideaudit.cpp').write_text(change('audit').replace('const string dest138="map/v141/";','const string dest138="map/v141/final/";').replace('n>=19?dest138','n>=19?string("map/v141/")').replace('job20(dest138+','job20(string("map/v141/")+'))
(p/'final').mkdir(exist_ok=True)
