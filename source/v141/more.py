from pathlib import Path
p=Path('source/v141')
s=(p/'expand.cpp').read_text()
t=Path('source/v140/swap.cpp').read_text().replace('v140','v141')
s=s[:s.index(' vector<int> todo;')]+t[t.index(' vector<int> todo;'):t.index('  auto [i,w,cap]=gaps135[j];')]+s[s.index('  auto [i,w,cap]=gaps135[j];'):]
(p/'swap.cpp').write_text(s)
s=(p/'audit.cpp').read_text().replace('n==18||top','n==18||n==20||top').replace('if(n==18){','''if(n==18||n==20){
    if(n==20&&!replacements.count(id)){
     ifstream job20(dest138+"round20jobs.csv");require(getline(job20,line));
     while(getline(job20,line)){auto c=split(line);require(!replacements.count(stoi(c[0])));replacements[stoi(c[0])]=c;}
    }''').replace('candidate[id]!=18)','candidate[id]!=18&&candidate[id]!=20)')
(p/'audit.cpp').write_text(s)
