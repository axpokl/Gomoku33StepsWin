from pathlib import Path
s=Path('source/v140/alt.cpp').read_text()
s=s.replace('ofstream out("map/v140/exact.csv"),trace("map/v140/responses.csv");','''map<pair<int,int>,vector<string>> prior;
 ifstream pre("map/v140/responses.csv");require(getline(pre,line));while(getline(pre,line)){auto v=split(line);prior[{stoi(v[0]),z(v[1])}]=v;}
 require(prior.size()==48538);
 ofstream out("map/v140/exact2.csv"),trace("map/v140/responses2.csv");''')
s=s.replace('n++;core.nodes=0;', '''n++;
    auto row=prior.at({stoi(c[0]),x});
    if(row[3]=="-1"){
     denied++;count+=stoi(row[4]);tr<<row[0]<<","<<row[1]<<","<<row[2]<<",-1,"<<row[4]<<"\\n";continue;
    }
    core.nodes=0;''').replace('8000:12000','240000:400000').replace('depth?10:24','depth?18:80')
Path('source/v140/refine.cpp').write_text(s)
