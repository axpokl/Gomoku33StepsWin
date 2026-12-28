#define main old_v90_main
#include "../v90/variant_count.c"
#undef main
int main(void){
 setbuf(stdout,NULL);graph89();apply90();
 FILE *in=openfile("map/v90/variant/fresh_pending.csv","r"),*out=openfile("map/v91/old_targets.csv","wb");
 char line[512],*v[24];CHECK(fgets(line,sizeof line,in));int count=0;
 while(fgets(line,sizeof line,in)){
  CHECK(split89(line,v)==14);if(atoi(v[8])!=4||atoi(v[0])==2)continue;
  int k=atoi(v[1]),layer=atoi(v[0]);CHECK(k>0&&k<=n89);GraphNode *n=nodes89+k;CHECK(n->ply&&n->ply%2&&!n->terminal&&n->ply<atoi(v[4]));
  fprintf(out,"%d,%d,%d,",layer,k,n->ply);
  for(int color=0;color<2;color++){for(int m=0;m<N;m++)if(has(&n->board,color,m))fputs(coord[m],out);if(!color)fputc(',',out);}fputc('\n',out);count++;
 }done(in);done(out);printf("old targets=%d\n",count);return 0;
}
