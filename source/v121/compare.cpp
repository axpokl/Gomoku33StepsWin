// Separate old all-VCF subgraphs from cuts through mixed subgraphs.
#define FOLD_LIBRARY
#include "fold.cpp"
int main(){
 init();load();info.resize(policy.size());readProof();
 vector<int> difficulty(policy.size());
 for(int d=31;d>=1;d-=2)for(int j=0;j<(int)policy.size();j++){
  auto&p=policy[j];if(p.ply!=d)continue;
  auto&a=info[j];int&v=difficulty[j];v=a.counts[2]?2:a.counts[1]?1:0;
  for(int c:p.child)if(c)v=max(v,difficulty[idx[c/8]]);
 }
 ifstream in("map/v121/folds.csv");string s;check(getline(in,s));
 ofstream out("map/v121/simple_to_vct.csv");out<<s<<'\n';
 int types[3]={},direct=0;long long leaves=0;
 while(getline(in,s)){
  if(s.find(",VCT,")==string::npos)continue;
  int id;check(sscanf(s.c_str(),"%*d,%*[^,],%*[^,],%d",&id)==1);
  int i=idx.at(id);check(i>=0);int t=difficulty.at(i);types[t]++;
  if(t==1){
   out<<s<<'\n';auto&c=info[i].counts;
   if(c[0]+c[1]==225-policy[i].ply){direct++;leaves+=c[1];}
  }
 }
 check(in.eof()&&out.good());printf("previous_five_only=%d previous_five_or_vcf=%d previous_had_vct=%d one_layer=%d one_layer_VCF_entries=%lld\n",types[0],types[1],types[2],direct,leaves);return 0;
}
