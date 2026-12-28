#include "../v104/candidates.h"
#define D8 "map/v108/"
#define PRE "map/v107/extended/"
typedef struct{Board b;int id,w,m,ply,cap,focus;} Work8;
static Work8 jobs8[18000];static int n8;
static void start8(void){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);
 int focus=0;
 for(int h=1;h>=0;h--){
 FILE*f=openfile(PRE "ranked.csv","rb");char s[4096],*v[20];CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
 s[strcspn(s,"\r\n")]=0;CHECK(fields76(s,v)==11);
 int ply=atoi(v[3]),count=atoi(v[5]),id=atoi(v[0]);if((ply==13&&count==2)!=h)continue;focus+=h;
 Board b=parse_board(v+8);CHECK(stones(b)==ply);const char*p=v[10];
 for(int i=0;i<count;i++){
 int w=token76(&p);CHECK(w<N&&*p++==':');int m=token76(&p);CHECK(m<N&&*p++==':');int d=0;while(isdigit(*p))d=d*10+*p++-'0';if(*p)CHECK(*p++==' ');
 Board y=b;CHECK(free_at(&y,w));put(&y,1,w);CHECK(!five(&y,1,w)&&free_at(&y,m)&&d<=33&&d>ply+2);
 jobs8[n8++]=(Work8){y,id,w,m,ply+2,d,h};
 }
 }done(f);
 }
 printf("tasks=%d focus=%d\n",n8,focus);CHECK(n8==16872&&focus==6954);
}
