#define LIB96
#include "search.c"
static U mask96[1<<26],flag[COUNT];static int origin[COUNT],defense[COUNT],mod96[R+COUNT],mods[30000][2],num;
static unsigned code96(Board b){Q h=17;for(int c=0;c<2;c++)for(int j=0;j<4;j++)h=(h^b.a[c][j])*1099511628211ULL;return (h^(h>>32))&67108863;}
int main(void){
 load96();load_targets();table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int i=0;i<COUNT;i++){
  audit_lookup(targets[i].board,1)->listed=i+1;
  for(int t=0;t<8;t++)mask96[code96(turn(&targets[i].board,t))]=1;
 }
 char line[512],*v[24];FILE *f=openfile(DEL "replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==14);int i=R+atoi(v[1]);mods[++num][0]=mod96[i];mods[num][1]=point(v[2]);mod96[i]=num;}done(f);
 for(int i=0;i<G;i++)if(g[i].active){
  Vertex *p=g+i;
  for(int w=0;w<N;w++)if(p->d[w]&&p->to[w]<=0){
   Board b=after(i,w,p->m[w]),key;if(!mask96[code96(b)])continue;
   canonical84(b,&key);Cell *c=audit_lookup(key,0);if(!c)continue;int j=c->listed-1;
   int old=i<S;
   if(old)for(int q=mod96[i];q;q=mods[q][0])if(mods[q][1]==w)old=0;
   if(old){
    flag[j]|=1;origin[j]=i;defense[j]=w;
   }else flag[j]|=2;
  }
 }
 f=openfile(DIR "legacy_overlap.csv","wb");fputs("v92_id,node,white,black,ply,total,kind,black_stones,white_stones\n",f);int n=0;
 for(int j=0;j<COUNT;j++)if(flag[j]==1&&g[S+j].active){
  int i=origin[j],w=defense[j];Vertex *p=g+i;
  fprintf(f,"%d,%d,%s,%s,%d,%d,%d,",j,i,coord[w],coord[p->m[w]],targets[j].ply,p->d[w],p->kind[w]);board96(f,targets[j].board);fputc(10,f);n++;
 }done(f);printf("overlap filtered from old totals %d\n",n);return 0;
}
