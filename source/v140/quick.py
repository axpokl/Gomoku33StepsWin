from pathlib import Path
import csv
p=Path('map/v140')
s=Path('source/v140/expand.cpp').read_text()
s=s.replace('calls135<350','calls135<32').replace('calls135>=350','calls135>=32').replace('limit,420000,2','limit,72000,1').replace('limit,1400000,frame','limit,165000,frame').replace('for(int frame:{6})','if(!depth||moves.empty())for(int frame:{7})').replace('rootLimit?380:58','42').replace('next.size()<3','next.size()<2').replace('  if(calls135<32)','''  int common=max_element(freq,freq+225)-freq;
  if(freq[common]>10)add(common);
  if(calls135<32)''')
s=s.replace('if(depth&&page.missing.size()>60)return false;','if(depth&&page.missing.size()>45)return false;')
s=s.replace('if(!depth||moves.empty())for','if(!depth||moves.empty())for')
s=s.replace('  int j=todo.at(index);','''  int j=todo.at(index);
  ifstream completed("map/v140/round17.csv");string item;
  while(getline(completed,item))if(item.find(to_string(j+1)+",")==0)return;
  ''')
s=s.replace('if(++n%10==0||n==todo.size())','if(++n%10==0||n==todo.size())')
Path('source/v140/quick.cpp').write_text(s)
jobs=list(csv.reader(open(p/'round17jobs.csv')))
with open(p/'quickjobs.csv','w',newline='') as f:csv.writer(f).writerows([jobs[0]]+jobs[:0:-1])
