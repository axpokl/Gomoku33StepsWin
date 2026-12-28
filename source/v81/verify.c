/* Only the proof and board geometry are needed. No solver or AI. */
#define main verify78_main
#include "../v78/verify.c"
#undef main
static void exact79(void){
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];int high=0;
  for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];int need;
   if(a.type==CHILD)need=state[a.ref]->limit;
   else if(a.type==CERT)need=s->pkt[a.ref].d;
   else if(a.type==DONE5)need=s->depth+2;
   else{CHECK(a.type==GAP);need=a.limit;}
   CHECK(need==a.limit&&need<=s->limit&&s->limit<=33);
   if(need>high)high=need;
  }
  if(report77[i].bound)CHECK(report77[i].bound==s->limit&&s->limit==high);
 }
}
int main(int argc,char **argv){
 CHECK(argc==2);DWORD start=GetTickCount();init();geometry();
 int report=!strcmp(argv[1],"close")||!strcmp(argv[1],"proof")||!strcmp(argv[1],"cross")||!strcmp(argv[1],"best")||!strcmp(argv[1],"reuse")||!strcmp(argv[1],"guided")||!strcmp(argv[1],"final")||!strcmp(argv[1],"wide")||!strcmp(argv[1],"direct")||!strcmp(argv[1],"few")||!strcmp(argv[1],"compact")||!strcmp(argv[1],"merged");
 char path[180];
 if(report){
  snprintf(prefix78,sizeof prefix78,"map/h8_v81_relaxed33_few%s",!strcmp(argv[1],"close")?"_close":!strcmp(argv[1],"proof")?"_proof":!strcmp(argv[1],"cross")?"_cross":!strcmp(argv[1],"best")?"_best":!strcmp(argv[1],"reuse")?"_reuse":!strcmp(argv[1],"guided")?"_guided":!strcmp(argv[1],"final")?"_final":!strcmp(argv[1],"wide")?"_wide":!strcmp(argv[1],"direct")?"_direct":!strcmp(argv[1],"compact")?"_compact":!strcmp(argv[1],"merged")?"_merged":"");
  snprintf(path,sizeof path,"%s.proof",prefix78);
 }
 int n=load77(report?path:argv[1]);Board b={0};put(&b,0,112);
 int d=inspect(0,b,1,33,0,"h8");CHECK(visits==n);
 exact79();verify_all();DWORD elapsed=GetTickCount()-start;
 if(report){
  write_reports(d);FILE *m=report78("_summary.txt","ab");
  fprintf(m,"variant=RELAXED33_FEW_V81\nreplay_ms=%lu\nleaves=%d\nverified_leaves=%d\nparent_limits_synchronized=1\n",elapsed,arcs77-links77,proofs77+won77);done(m);
 }
 printf("RELAXED33_FEW_V80 replay=%.3f groups=%d pending=%d exact_limits=1 proof_root_ok=%d total=%d\n",elapsed/1000.,visits,pending77,!!d,d);
 return d?0:1;
}