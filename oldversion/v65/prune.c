#include "graph.h"
#include "plan.h"
#include "check.h"
static void index_step(const char *stem,int clean){
 if(verifying)match_index(stem);else save_index(stem);
 restore(stem);export_index(stem,clean);
}
static void run_plans(void){
 Plan a={0};
 for(int i=0;i<3;i++){
  if(!verifying){
   if(!i){
    a=allocate_plan(0,LIMIT-1,LIMIT-1);
    CHECK(unfolded(&a,root,0)==0);
   }else a=reduce_plan(a);
   write_plan(a);discard(a);
  }
  a=read_plan(i);export_plan(a);
  if(verifying||i==2)discard(a);
 }
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();
#ifdef VERIFY
 verifying=1;
#endif
 CHECK(argc==1||(argc==2&&!strcmp(argv[1],"--check")));
 if(argc==2)verifying=1;
 load();audit_source();expand(root);
 report=file(ROOT,verifying?"_verify.csv":"_build.csv","wb");
 fprintf(report,"stage,stored_nodes,stored_arcs,black_leaves,white_leaves,conditional_win,under_33,expanded_leaves,W_star,over_33,reply_groups,defaults,covered\n");
 index_step(SRC,0);int before=ne;
 trim();CHECK(before-ne==removed);index_step(CLEAN,1);
 filter_speed();index_step(FAST,1);
 run_plans();done(report);
 printf("PASS: source accounting, legal moves, minimum cost and leaf count, all listed replies, stage replay. White leaf edges removed: %d\n",removed);
 return st.bad?3:0;
}


