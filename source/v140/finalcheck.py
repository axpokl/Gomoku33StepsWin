from pathlib import Path
p=Path('source/v140/final.cpp')
s=p.read_text().replace(' int rounds=argc',''' map<int,vector<string>> replacements;
 ifstream job18("map/v140/round18jobs.csv");require(getline(job18,line));
 while(getline(job18,line)){auto c=split(line);replacements[stoi(c[0])]=c;}
 ofstream replacementsOut(dest138+"replacement.csv");
 replacementsOut<<"task,old,actual,local,cap,path\\n";
 int rounds=argc''').replace('   Check135 test;', '''   if(n==18){
    auto c=replacements.at(id);auto seq=split(c[2],' ');
    auto bb=a.pos;bb[w]=8;bb[a.move[w]]=1;
    int t=orientation(decode130(c[2]),bb);
    int actual=rot[inv129[t]][top.m];auto opts=split(c[6],' ');
    require(rot[t][z(seq.back())]==a.move[w]&&find(opts.begin(),opts.end(),pt(actual))!=opts.end());
    replacementsOut<<id<<","<<seq.back()<<","<<pt(actual)<<","<<pt(top.m)<<","<<top.cap<<","<<c[2].substr(0,c[2].find_last_of(' ')+1)<<pt(actual)<<"\\n";
   }
   Check135 test;''')
p.write_text(s)
