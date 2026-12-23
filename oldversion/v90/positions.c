#define main oldCount90
#include "variant_count.c"
#undef main
static void writeStones(FILE *f,const Board *b){
 for(int c=0;c<2;c++){for(int m=0;m<N;m++)if(has(b,c,m))fputs(coord[m],f);if(!c)fputc(',',f);}
}
int main(void){
 setbuf(stdout,NULL);graph89();getPrevious();apply90();loadBook90();reachable90();
 char line[65536],*v[24];
 FILE *base=openfile(OUT90 "wl_v88_reselected_v90_base.csv","r");CHECK(fgets(line,sizeof line,base));
 while(fgets(line,sizeof line,base)){CHECK(split89(line,v)==13);int i=atoi(v[0]);CHECK(i>=0&&i<BASE_COUNT);oldDef[i]=point(v[9]);}done(base);
 base=openfile(OUT90 "wl_v88_reselected_v90_first.csv","r");CHECK(fgets(line,sizeof line,base));
 while(fgets(line,sizeof line,base)){CHECK(split89(line,v)==8);int i=extMap[atoi(v[0])]-1;CHECK(i>=BASE_COUNT&&i<p89);oldDef[i]=point(v[5]);}done(base);
 FILE *f=openfile(OUT90 "positions.csv","wb");fputs("layer,parent,ply,cap,max,black,white,default\n",f);int old=0,new=0;
 for(int i=0;i<p89;i++)if(activeOld[i]&&!bookByNode[parents89[i].node]){
  GraphParent *p=parents89+i;fprintf(f,"%d,%d,%d,%d,%d,",i>=BASE_COUNT,p->number,p->ply,p->cap,p->worst);writeStones(f,&p->board);fprintf(f,",%s\n",coord[oldDef[i]]);old++;
 }
 for(int i=1;i<TARGET_MAX;i++)if(books90[i].node){
  Book90 *p=books90+i;fprintf(f,"2,%d,%d,%d,%d,",i,p->ply,p->cap,p->max);writeStones(f,&nodes89[p->node].board);fprintf(f,",%s\n",coord[p->def]);new++;
 }
 done(f);printf("positions old=%d second=%d total=%d\n",old,new,old+new);return 0;
}