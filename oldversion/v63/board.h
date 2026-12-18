#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <time.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"check failed, line %d: %s\n",__LINE__,#x);exit(2);}}while(0)
#define N 225
#define NONE 255
typedef unsigned char U;
typedef uint64_t Q;
typedef struct {Q a[2][4];} Board;
static U rot[8][N],inv[8],compose[8][8];
static char coord[N+1][5];
static int has(const Board *b,int k,int m){return (int)(b->a[k][m>>6]>>(m&63))&1;}
static int free_at(const Board *b,int m){return !has(b,0,m)&&!has(b,1,m);}
static void put(Board *b,int k,int m){CHECK(m>=0&&m<N&&free_at(b,m)); b->a[k][m>>6]|=(Q)1<<(m&63);}
static Board turn(const Board *b,int t){
 Board c={0};
 for(int k=0;k<2;k++)for(int i=0;i<4;i++){
  Q a=b->a[k][i];while(a){int j=i*64+__builtin_ctzll(a);CHECK(j<N);put(&c,k,rot[t][j]);a&=a-1;}
 }return c;
}
static int same(const Board *a,const Board *b){return !memcmp(a,b,sizeof *a);}
static int five(const Board *b,int k,int m){
 int dx[]={1,0,1,1},dy[]={0,1,1,-1};
 for(int d=0;d<4;d++){int count=1;
  for(int s=-1;s<=1;s+=2)for(int i=1;i<5;i++){
   int x=m%15+dx[d]*i*s,y=m/15+dy[d]*i*s;
   if(x<0||x>=15||y<0||y>=15||!has(b,k,x+15*y))break;
   count++;
  }if(count>=5)return 1;
 }return 0;
}
static FILE *openfile(const char *name,const char *mode){FILE *f=fopen(name,mode);if(!f)perror(name);CHECK(f);return f;}
static void done(FILE *f){CHECK(!ferror(f));CHECK(!fclose(f));}
static Q seed[2][N];
static void init(void){
 Q u=17;
 for(int i=0;i<N;i++){
  sprintf(coord[i],"%c%d",'a'+i%15,1+i/15);
  for(int k=0;k<2;k++){u^=u<<13;u^=u>>7;u^=u<<17;seed[k][i]=u;}
  for(int t=0;t<8;t++){
   int x=t&1?i/15:i%15,y=t&1?i%15:i/15;
   rot[t][i]=(t&2?14-x:x)+15*(t&4?14-y:y);
  }
 }
 for(int t=0;t<8;t++)for(int r=0;r<8;r++)for(int s=0;s<8;s++)
  if(rot[s][17]==rot[t][rot[r][17]]){compose[t][r]=s;if(!s)inv[t]=r;}
}
typedef struct{Q h[8];} Hash;
static Hash add(Hash a,int k,int i){for(int t=0;t<8;t++)a.h[t]^=seed[k][rot[t][i]];return a;}
static int smallest(Hash a){int s=0;for(int t=1;t<8;t++)if(a.h[t]<a.h[s])s=t;return s;}

