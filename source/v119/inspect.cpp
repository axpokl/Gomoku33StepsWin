// Use the independent verifier to get the actual worst case in this certificate.
#define main official
#include "../v117/verify.cpp"
#undef main
int main(int argc,char**argv){
 if(argc!=2)return 2;
 int parent=integer(S(argv[1]));check(parent>=0&&parent<(int)idx.size());
 init();load();check(idx[parent]>=0);graph();verify("map/v117/final/proof%02d.dat");
 auto&p=policy[idx[parent]];
 int f[N]={},rank[N]={},limit[N]={},sum[N]={};
 vector<int> order;
 for(int w=0;w<N;w++)if(p.cap[w]){
  int m=p.move[w];if(!f[m]++)order.push_back(m);
  limit[w]=p.child[w]?policy[idx[p.child[w]/8]].proved:p.bound[w];
  sum[m]+=limit[w]-p.ply;
 }
 sort(order.begin(),order.end(),[&](int a,int b){
  if(f[a]!=f[b])return f[a]>f[b];
  if((a==p.def)!=(b==p.def))return a==p.def;
  return a<b;
 });
 for(int i=0;i<int(order.size());i++)rank[order[i]]=i+1;
 printf("parent,white,black,group_rank,matches,coverage_pct,group_mean_remaining,win_by_ply,remaining,gap_to_parent_max,child\n");
 for(int m:order)for(int d=p.proved;d>p.ply;d-=2)for(int w=0;w<N;w++)if(limit[w]==d&&p.move[w]==m)
  printf("%d,%c%d,%c%d,%d,%d,%.5f,%.4f,%d,%d,%d,%d\n",parent,65+w%15,1+w/15,65+m%15,1+m/15,rank[m],f[m],100.*f[m]/(N-p.ply),double(sum[m])/f[m],d,d-p.ply,p.proved-d,p.child[w]/8);
 return 0;
}
