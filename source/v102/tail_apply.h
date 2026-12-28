
/* Verify one witness and apply to every live equivalent white position, or none. */
typedef struct{int i,w,m,d,k,tid,old,oldlim;Cell *key;} Final101;
static Final101 *verified101[20]; static int have101[20];
static unsigned __stdcall readtail101(void *arg){
 int h=(int)(intptr_t)arg,verified=0,cap=2048;Trace tr={0};tr.active=1;
 Final101 *items=malloc(cap*sizeof *items);CHECK(items);
 for(int pass=0;pass<4;pass++){
  const char *tag=pass==3?"retry":pass==2?"extra":"tail";
  char fn[128],line[512],*v[24];sprintf(fn,"%s%s_%02d.csv",pass?"map/v101/":DIR,tag,h);FILE *f=openfile(fn,"r");
  sprintf(fn,"%s%s_%02d.proof",pass?"map/v101/":DIR,tag,h);FILE *pf=openfile(fn,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==9);int i=atoi(v[0]),w=atoi(v[1]),old=atoi(v[2]),lim=atoi(v[3]),m=atoi(v[4]),d=atoi(v[5]),k=atoi(v[6]);
   CHECK(i>=0&&i<EXTRA&&w>=0&&w<N&&m>=0&&m<N&&m!=w&&(pass||g[i].active)&&free_at(&g[i].b,w)&&free_at(&g[i].b,m));
   Board b=after(i,w,m);CHECK(!five(&b,1,w)&&!!five(&b,0,m)==(k==1));
   proof96(pf,&tr,b,i,w,d,k,atoi(v[7]),atoi(v[8]));
   if(verified==cap){cap*=2;items=realloc(items,cap*sizeof *items);CHECK(items);}
   items[verified++]=(Final101){i,w,m,d,k,h+pass*20,old,lim,NULL};
  }
  CHECK(fgetc(pf)==EOF);done(f);done(pf);
 }

 free(tr.v);verified101[h]=items;have101[h]=verified;printf("replayed tail %d: %d\n",h,verified);return 0;
}
static void applytail101(void){
 Final101 *wins=calloc(600000,sizeof *wins);CHECK(wins);
 int total=0,verified=0,count=0;memset(probe,0,sizeof probe);
 workers96(readtail101);
 for(int h=0;h<20;h++){
  verified+=have101[h];
  for(int l=0;l<have101[h];l++){
   Final101 row=verified101[h][l];int i=row.i,w=row.w,m=row.m,d=row.d,k=row.k,old=row.old,lim=row.oldlim;
   if(!live[i]||g[i].to[w]>=0)continue;
   CHECK(old==g[i].m[w]&&lim==g[i].d[w]);
   Board y=g[i].b,z;put(&y,1,w);canonical84(y,&z);Cell *key=audit_lookup(z,1);
   for(int t=0;t<8;t++)probe[sig(turn(&y,t))]=1;
   CHECK(total<600000);wins[total++]=(Final101){i,w,m,d,k,row.tid,old,lim,key};

  }
  free(verified101[h]);
 }

 #include "shared.h"

