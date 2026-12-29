#define TEMPLATE_LIB
#include "default.cpp"
#undef TEMPLATE_LIB
struct Choice{int total=0,frame=-2,m=-1;};
struct Plan{int m=-1;array<Choice,225> c{};int count=0,templ=0,worst=0;};
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();loadTrial();
 for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 auto root=book.page(0);int start=root.link[0]/8,t=root.link[0]%8;
 collect(ix.at(start));auto r=read("v87.csv")[0];int m=root.move[0];
 vector<TemplateStats> jobs(225);
 for(int w=0;w<225;w++)if(r.cap[w]&&!r.link[w])jobs[w]={w,inv[t][w],r.cap[w]};
 atomic<int> cursor{0},finished{0};
 auto run=[&](){
  auto ptr=make_unique<tactics::Engine>();
  for(;;){int i=cursor++;if(i>=225)break;auto&s=jobs[i];if(!s.goal)continue;
   s.high=dfs(s,*ptr,start,s.entry==0?-1:inv[t][0],s.entry==0?-1:s.trial,true);
   if(++finished%10==0)printf("template_jobs=%d\n",int(finished));
  }
 };
 vector<thread> ts;for(int i=0;i<16;i++)ts.emplace_back(run);
 for(auto&th:ts)th.join();require(finished==172);
 ofstream report(dest+"outer.csv"),spec(dest+"outer_plan.csv"),missing(dest+"outer_pending.csv");
 report<<"white2,goal,original_black3,old_white4_ok,template_only_best,selected_black3,template_used,retained,white4_missing,proved_total\n";
 spec<<"white2,black3,white4,black5,total,frame,source\n";
 missing<<"white2,black3,white4,goal\n";
 int ok=0,was=0,now=0,only=0,uses=0,changed=0;
 for(int w=0;w<225;w++)if(jobs[w].goal){
  map<int,Plan> plans;
  int orig=root.move[w],lim=r.cap[w],l=root.link[w],j=ix.at(l/8);
  auto&old=plans[orig];old.m=orig;int n=0;
  auto q=book.page(l/8);
  for(int a=0;a<225;a++)if(values[j][a]&&values[j][a]<=lim){
   int z=transform(l%8,a),b=delta[j][a]?delta[j][a]-1:q.move[a];n++;
   old.c[z]={values[j][a],-1,transform(l%8,b)};
  }
  was+=222-n;int peak=0;
  for(int a=0;a<8;a++){
   auto&s=jobs[inv[a][w]];require(s.goal==lim);peak=max(peak,s.good);
   auto&plan=plans[transform(a,m)];plan.m=transform(a,m);
   for(int v=0;v<225;v++)if(s.result[v]){
    int z=transform(a,transform(t,v));auto&c=plan.c[z];
    require(z!=w&&z!=112&&z!=plan.m);
    if(!c.total||s.result[v]<c.total){
     int source=v==inv[t][0]?s.trial:v;
     c={s.result[v],a,transform(a,transform(t,lines.at(start).move[source]))};
    }
   }
  }
  only+=peak;
  Plan*best=&old;
  for(auto&[b,p]:plans){
   for(auto&c:p.c)if(c.total){p.count++;p.templ+=c.frame>=0;p.worst=max(p.worst,c.total);}
   if(p.count>best->count||(p.count==best->count&&b==orig))best=&p;
  }
  auto&p=*best;require(p.count>=n&&p.worst<=lim);
  now+=222-p.count;ok+=p.count==222;uses+=p.templ;changed+=p.m!=orig;
  report<<pt(w)<<","<<lim<<","<<pt(orig)<<","<<n<<","<<peak<<","<<pt(p.m)<<","<<p.templ<<","<<p.count-p.templ<<","<<222-p.count<<","<<(p.count==222?p.worst:0)<<"\n";
  for(int z=0;z<225;z++)if(z!=w&&z!=112&&z!=p.m){
   auto&c=p.c[z];
   if(!c.total)missing<<pt(w)<<","<<pt(p.m)<<","<<pt(z)<<","<<lim<<"\n";
   else{require(c.m!=w&&c.m!=112&&c.m!=z&&c.m!=p.m);
   spec<<pt(w)<<","<<pt(p.m)<<","<<pt(z)<<","<<pt(c.m)<<","<<c.total<<","<<c.frame<<","<<(c.frame>=0?"A1":"previous")<<"\n";}
  }
 }
 printf("outer=172 reached=%d changed_black3=%d best_single_template_coverage=%d/38184 used=%d old_missing=%d new_missing=%d\n",ok,changed,only,uses,was,now);
}
