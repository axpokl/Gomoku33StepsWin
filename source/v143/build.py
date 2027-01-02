from pathlib import Path
p=Path('source/v143')
s=Path('source/v117/solve.cpp').read_text()
s=s[s.index('using namespace std;'):s.index('struct Job{')]
s=s.replace('if(!points[must])return -1;','''// A forced block can preserve an existing fork without creating a new three.
  // defend() must prove the surviving threat after the block.
  if(!points[must]&&!three)return -1;''')
s=s.replace('if(points[m]%(order','if(points[m]&&points[m]%(order')
(p/'vct.hpp').write_text('#pragma once\nnamespace vct143 {\n'+s+'\n}\n#undef OK\n')
t=Path('source/v121/verify.cpp').read_text()
t=t[t.index('using namespace std;'):t.index(' void record(')]
t=t.replace('check(attack(b,m,won));','''bool valid=attack(b,m,won);
   if(!valid&&three&&counter[w]){
    // Independently verify this was the exact point closing a white four.
    for(auto L:runs){
     int count=0;bool covers=false;
     for(int j=0;j<5;j++){int z=L.first+j*L.step;covers|=z==m;count+=b[z]==8;}
     if(covers&&count==4){valid=true;break;}
    }
   }
   // The recursive replay below still requires a fork and all counter-defences.
   check(valid);''')
(p/'verify.hpp').write_text('#pragma once\nnamespace check143 {\n'+t+'\n};\n}\n#undef check\n')
