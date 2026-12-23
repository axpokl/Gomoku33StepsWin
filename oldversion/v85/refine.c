/* Reopen only unresolved tasks after the independent validation. */
#define REFINE85
#include "fill.c"

int main(int argc,char **argv){
 setbuf(stdout,NULL);CHECK(argc==4||argc==6);
 enumerate84();load84();plan85();
 memset(reuse85,1,sizeof reuse85);
 FILE *f=openfile(DIR84 "requests.csv","r");char s[256];CHECK(fgets(s,sizeof s,f));int rows=0;
 while(fgets(s,sizeof s,f)){
  int k,i,w,t,c,d,m,used,queries;
  CHECK(sscanf(s,"%d,%d,%d,%d,%d,%d,%d,%d,%d",&k,&i,&w,&t,&c,&d,&m,&used,&queries)==9);
  CHECK(k>0&&k<=count84&&reuse85[k]&&queries>0);
  Slot84 *a=slots84+k;
  CHECK(a->id==i&&a->w==w&&a->t==t&&c==a->cap&&(!d||d>c));
  if(d){CHECK(m<N&&free_at(&a->b,m)&&!invalid85(k,m));accept84(k,m,d);}
  if(argc==6){
   if(k!=number76(argv[4],count84))continue;
   int m=number76(argv[5],224);
   CHECK(free_at(&a->b,m)&&!invalid85(k,m)&&!five(&a->b,0,m)&&!fixed85[k]);
   fixed85[k]=m+1;
  }
  reuse85[k]=0;rows++;
 }
 CHECK(feof(f));done(f);
 mode84=!strcmp(argv[1],"cap")?1:!strcmp(argv[1],"33")?2:!strcmp(argv[1],"post33")?3:-1;
 CHECK(mode84>0);budget=number76(argv[2],2000000000);int nt=number76(argv[3],40);CHECK(nt&&budget);
 return stage84(nt,rows);
}
