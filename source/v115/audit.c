#include "../v104/core.h"
#define P8 "map/v115/"
#define LEN8 2600000
typedef struct{Board b;U seen,d,ply,listed,m[N];} Row8;
static Row8 *row8;
static int *ix8;static U tag8[1u<<27];
static Hash key8(Board b){
 Hash h={0};for(int c=0;c<2;c++)for(int j=0;j<4;j++){
 Q x=b.a[c][j];while(x){h=add(h,c,64*j+__builtin_ctzll(x));x&=x-1;}
 }return h;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();row8=calloc(LEN8,sizeof(Row8));ix8=calloc(1u<<27,4);CHECK(row8&&ix8);
 char s[32768],*v[20];int n=0,links=0,white=0,all=0,terminal=0,dup=0,bad=0,dm8=0;
 FILE*f=openfile(P8 "play_00.csv","rb"),*out=openfile(P8 "conflicts.csv","wb");fputs("id,white,move,prior,prior_white,prior_move\n",out);
 for(int pass=0;pass<2;pass++){
 rewind(f);CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
 s[strcspn(s,"\r\n")]=0;CHECK(fields76(s,v)==8);
 int i=atoi(v[0]);CHECK(i>=0&&i<LEN8);Row8*p=row8+i;
 if(!pass){
 CHECK(!p->listed++);p->b=parse_board(v+3);p->d=atoi(v[2]);p->ply=atoi(v[1]);
 CHECK(stones(p->b)==p->ply&&p->ply%2&&p->ply<33&&p->d>=p->ply+2&&p->d<=33&&p->d%2);
 if(!i){CHECK(has(&p->b,0,112)&&p->ply==1&&p->d==33);p->seen=1;}n++;continue;
 }
 int def=point(v[5]);CHECK(def<N&&free_at(&p->b,def));memset(p->m,def,N);const char*u=v[6];
 while(*u){int w=token76(&u);CHECK(w<N&&free_at(&p->b,w)&&p->m[w]==def&&*u++==':');int m=token76(&u);CHECK(m<N&&m!=def);p->m[w]=m;if(*u)CHECK(*u++==' ');}
 Hash h=key8(p->b);int freq[N]={0};U haslink[N]={0};u=v[7];
 while(*u){
 int w=token76(&u),j=0;CHECK(w<N&&free_at(&p->b,w)&&!haslink[w]++&&*u++==':');
 while(isdigit(*u))j=j*10+*u++-'0';CHECK(j>0&&j<LEN8&&*u++==':');int t=*u++-'0';CHECK(t>=0&&t<8);
 Row8*child=row8+j;CHECK(child->listed&&child->ply==p->ply+2&&child->d<=p->d);
 Board b=p->b;put(&b,1,w);put(&b,0,p->m[w]);Board a=turn(&child->b,t);CHECK(same(&a,&b)&&!five(&b,0,p->m[w]));child->seen=1;links++;if(*u)CHECK(*u++==' ');
 }
 for(int w=0;w<N;w++)if(free_at(&p->b,w)){
 int m=p->m[w];CHECK(m<N&&m!=w&&free_at(&p->b,m));freq[m]++;white++;
 Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w));Board z=b;put(&z,0,m);terminal+=!!five(&z,0,m);
 Hash a=add(h,1,w);int t=smallest(a);Q k=a.h[t];unsigned x=(k^(k>>32))&((1u<<27)-1);
 for(;;x=(x+1)&((1u<<27)-1)){
 if(!ix8[x]){ix8[x]=i*N+w+1;tag8[x]=k>>56;all++;break;}
 if(tag8[x]!=(k>>56))continue;int rec=ix8[x]-1,j=rec/N,y=rec%N;Row8*r=row8+j;if(r->ply!=p->ply)continue;
 Board raw=r->b;put(&raw,1,y);int match=0,ok=0;
 for(int e=0;e<8;e++){Board other=turn(&raw,e);if(same(&b,&other)){match=1;if(rot[e][r->m[y]]==m){ok=1;break;}}}
 if(!match)continue;dup++;if(!ok){bad++;fprintf(out,"%d,%s,%s,%d,%s,%s\n",i,coord[w],coord[m],j,coord[y],coord[r->m[y]]);}break;
 }
 }
 for(int m=0;m<N;m++)CHECK(freq[def]>=freq[m]);dm8+=freq[def];
 }
 }
 done(f);done(out);CHECK(row8[0].listed);
 for(int i=0;i<LEN8;i++)CHECK(row8[i].listed==row8[i].seen);
 printf("parents=%d defenses=%d links=%d default=%d terminal=%d distinct_after_white=%d repeated=%d conflict=%d\n",n,white,links,dm8,terminal,all,dup,bad);
 CHECK(white==all+dup&&!bad);puts("table_ok=1");
}






