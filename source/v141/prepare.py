from pathlib import Path
import csv
p=Path('map/v141')
def read(n):
 with open('map/'+n+'.csv',encoding='utf-8-sig') as f:return {int(r[0]):r for r in list(csv.reader(f))[1:]}
a=read('v140/剩余全部');j=read('v140/round17jobs');g=read('v140/round17')
todo=sorted(a.keys()&j.keys(),key=lambda k:(int(g[k][6]),int(j[k][1]),k))
assert len(todo)==1204
with open(p/'round19jobs.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow('task deadline path ply parent found block reason'.split())
 for k in todo:w.writerow(j[k])
def src(n):return Path('source/v140/'+n+'.cpp').read_text(encoding='utf-8-sig')
def save(n,s):Path('source/v141/'+n+'.cpp').write_text(s,encoding='utf8')
s=src('expand').replace('v140','v141').replace('if(depth&&page.missing.size()>60)return false;','').replace('depth<9&&','').replace('if(ply+2>cap||--budget<0)return false;','deepest=max(deepest,ply); if(ply+2>cap)return false; --budget;').replace('if(budget<=0)break;','')
s=s.replace('thread_local int rootLimit;', 'thread_local int rootLimit,finishCount,probeFail,active;')
s=s.replace(' for(int w:page.missing){',''' if(!depth)active=page.missing.size();
 for(int w:page.missing){''')
s=s[:s.index('    // Ask Rapfi')]+'''  int confirmed=-1;
  fill(q,white,1);
  if(q.set[4].n)add(q.gaps(q.set[4].ids[0])[0]);
  else if(q.set[32].n)add(q.gaps(q.set[32].ids[0])[0]);
  fill(q,white,-1);
  if(moves.empty()){
    for(int n:{36000,240000,1200000}){
     calls135++;
     auto hint=mate(engines[slot135],white,d-1,limit,n,n==36000?3:n==240000?7:0);
     add(hint.m);
     if(hint.total){confirmed=hint.m;break;}
    }
    if(confirmed>=0){moves.clear();add(confirmed);}
    else probeFail++;
  }else confirmed=moves.front();
'''+s[s.index('  if(limit<cap||target'):]
s=s.replace('if(d+2<=allowed&&next.size()<3)','if(d+2<=allowed&&(confirmed==m||(confirmed<0&&next.size()<2)))')
s=s.replace('if(!solved)for(int m:next){','''if(!solved)for(int m:next){
   if(confirmed<0&&probeFail>5)break;''')
s=s.replace('if(!solved){if(!depth)','if(solved&&!depth)finishCount++; if(!solved){if(!depth)')
s=s.replace('rootLimit=index<78;','rootLimit=0;finishCount=probeFail=active=0;').replace('failed_white,depth','failed_white,max_ply,closed_gaps,probes,no_mate').replace('<<deepest<<"\\n"','<<deepest<<","<<finishCount<<","<<calls135<<","<<probeFail<<"\\n"').replace('++n%10','++n%1')
s=s.replace('save130(out,j+1,proof);','require(proof.size()<300000);save130(out,j+1,proof);')
save('expand',s)
save('entry',src('entry').replace('v140','v141'))
s=src('final').replace('map/v140/final/','map/v141/').replace('rounds<=18','rounds<=24').replace('n>=17?string','n>=19?dest138:n>=17?string').replace('string("map/v140/")+"ready"','(n>=19?dest138:string("map/v140/"))+"ready"')
save('audit',s)
