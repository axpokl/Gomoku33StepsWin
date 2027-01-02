from pathlib import Path
p=Path("source/v140/audit.cpp")
s=p.read_text().replace(' int page=0',' int kinds[4]{};\n int page=0').replace('if(!h.total)local=false;','if(!h.total)local=false; kinds[h.kind]++;')
s=s.replace('ofstream report(','''ofstream counts(dest138+"classes.csv");counts<<"task,round,five,vcf,vct,no_hit\\n";
 ofstream report(''').replace('report<<id<<','''counts<<id<<","<<n<<","<<test.kinds[1]<<","<<test.kinds[2]<<","<<test.kinds[3]<<","<<test.kinds[0]<<"\\n";
   report<<id<<''')
s=s.replace('start130();','setbuf(stdout,nullptr);start130();').replace('  string name="round"', '''  if(n>=17){
   while(!ifstream(dest138+"ready"+to_string(n)))Sleep(1000);
  }
  string name="round"''')
assert s.count('test.kinds')==4
p.write_text(s)
