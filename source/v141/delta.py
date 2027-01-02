from pathlib import Path
p=Path('source/v141')
s=(p/'result.cpp').read_text()
norm=(p/'normalize.cpp').read_text(encoding='utf-8-sig')
norm=norm[norm.index('const string normdir141'):].replace('int main(){','void norm25(){').replace('start130();','').replace('verified/audit','result/audit').replace('stoi(c[1])>=21&&c[13]=="1"','stoi(c[1])==24&&c[10]=="0"').replace('r:{21,22}','r:{24}').replace('round23','round25')
s=s.replace('int main(',norm+'\nint main(').replace('map/v141/result/','map/v141/last/')
s=s.replace('int rounds=argc',r'''const string prev="map/v141/result/";
 ifstream pa(prev+"audit.csv");require(getline(pa,line));
 while(getline(pa,line)){
  auto c=split(line);int id=stoi(c[0]);candidate[id]=stoi(c[1]);rate135[id]=stoi(c[12]);actual[id]=stoi(c[6]);strict[id]=stoi(c[10])&&stoi(c[11]);admit[id]=strict[id]&&rate135[id]==1;
  report<<line<<"\n";
 }
 auto carry=[&](string name,ofstream&f){
 ifstream old(prev+name+".csv");require(getline(old,line));while(getline(old,line))f<<line<<"\n";
 };
 carry("classes",counts);carry("orders",orders);carry("replacement",replacementsOut);
 norm25();
 ifstream normal("map/v141/round25.csv");require(getline(normal,line));
 ofstream gate25("map/v141/round25entryadmission.csv");gate25<<"source,entries,rejected,admitted\n";
 while(getline(normal,line)){auto c=split(line);int id=stoi(c[0]);require(rate135[id]==1&&actual[id]==stoi(c[5])&&stoi(c[6]));gate25<<id<<",1,0,1\n";}
 gate25.close();
 int rounds=argc''').replace('rounds<=24','rounds<=25').replace('for(int n=1;n<=rounds','for(int n=25;n<=rounds').replace('while(!ifstream((n>=19','while(n!=25&&!ifstream((n>=19')
(p/'delta.cpp').write_text(s)
Path('map/v141/last').mkdir(exist_ok=True)
