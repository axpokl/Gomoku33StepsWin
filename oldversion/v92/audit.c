#define main search_entry
#include "search.c"
#undef main
/* Independent reduction: collect Rapfi boards first, then test strict collisions. */
typedef struct {Board b; int rap,local,listed;} Cell;
static Cell *table;
static Cell *audit_lookup(Board b,int create){
 unsigned h=17;
 for(int c=0;c<2;c++)for(int i=0;i<4;i++){Q a=b.a[c][i];h=(h^(unsigned)a)*16777619u;h=(h^(unsigned)(a>>32))*16777619u;}
 for(;;h++){
  Cell *p=table+(h&4194303);
  if(!p->rap){if(!create)return NULL;p->b=b;p->rap=p->local=99;return p;}
  if(!memcmp(&p->b,&b,sizeof b))return p;
 }
}
static Board parse_board(char **v){
 Board b={0};
 for(int c=0;c<2;c++){const char *s=v[c];while(*s){int m=token76(&s);CHECK(m<N&&free_at(&b,m));put(&b,c,m);}}
 return b;
}
static void audit(int ver){
 char file[256],line[65536],*v[24];int hist[6][4]={0},depth[34][4]={0},relative[34][4]={0},seenIDs[COUNT]={0};
 int groups[]={0,1,5,20,99,225};
 FILE *hard=openfile(ver==92?OUT "audit_hard.csv":OUT "audit_hard3.csv","wb");
 fputs("parent,ply,cap,rapfi_paths,default_rapfi,default,black,white\n",hard);
 table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int pass=0;pass<=(ver==92);pass++){
 for(int part=0;part<(ver==92?18:17);part++){
  sprintf(file,ver==92?OUT "wl_v91_wb4_%06d.csv":IN "wl_v90_reselected_wb3_%06d.csv",part?20+20000*(part-1):0);
  FILE *f=openfile(file,"rb");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==14);int id=atoi(v[0]),ply=atoi(v[6]),cap=atoi(v[7]),def=point(v[11]),mx=0,n=0,r=0,rd=0;
   Board b=parse_board(v+9),views[8];U used[N]={0};
   CHECK(stones(b)==ply&&cap<=33&&id>=0&&id<COUNT&&def<N&&free_at(&b,def));
   if(!pass)CHECK(!seenIDs[id]++);
   if(ver==92){
    CHECK(!rootVerified[id]&&same(&b,&targets[id].board)&&cap==targets[id].cap&&atoi(v[2])==id);
    for(int j=0;j<8;j++)views[j]=turn(&b,j);
   }
   for(int ex=0;ex<2;ex++){
    const char *s=v[12+ex];
    while(*s&&*s!='\r'&&*s!='\n'){
     int w=token76(&s),m=def,d=0;CHECK(*s++==':');
     if(ex){m=token76(&s);CHECK(*s++==':'&&m!=def);}
     while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
     CHECK(w<N&&m<N&&m!=w&&!used[w]++&&free_at(&b,w)&&free_at(&b,m)&&k>=1&&k<=4&&d%2&&d<=cap&&d>=ply+2);
     n++;if(mx<d)mx=d;if(k==4){r++;rd+=!ex;}
     if(ver==92&&((k==4)==!pass)){
      Board best;for(int j=0;j<8;j++){
       Board z=views[j];int x=rot[j][m],y=rot[j][w];
       z.a[0][x/64]|=(Q)1<<(x%64);z.a[1][y/64]|=(Q)1<<(y%64);
       if(!j||memcmp(&z,&best,sizeof z)<0)best=z;
      }
      Cell *p=audit_lookup(best,!pass);
      if(!pass){if(d<p->rap)p->rap=d;}
      else if(p&&p->local>d)p->local=d;
     }
    }
   }
   CHECK(mx==atoi(v[8])&&n==N-ply);
   if(!pass){
    int g=0;while(r>groups[g])g++;
    int *a[]={hist[g],depth[ply],relative[cap-ply]};
    for(int i=0;i<3;i++){a[i][0]++;a[i][1]+=n;a[i][2]+=r;a[i][3]+=rd;}
    if(r>=100)fprintf(hard,"%d,%d,%d,%d,%d,%s,%s,%s\n",id,ply,cap,r,rd,v[11],v[9],v[10]);
   }
  }CHECK(!ferror(f));done(f);
 }
 printf("v%d pass %d done\n",ver,pass);
 }
 done(hard);
 for(int j=0;j<3;j++)for(int i=0;i<(j?34:6);i++){
  int *a=j==0?hist[i]:j==1?depth[i]:relative[i];if(a[0])printf("%d,%s,%d,%d,%d,%d,%d\n",ver,j==0?"up_to":j==1?"ply":"remaining",j?i:groups[i],a[0],a[1],a[2],a[3]);
 }
 if(ver==92){
  for(int i=0;i<COUNT;i++)CHECK(seenIDs[i]+rootVerified[i]==1);
  FILE *f=openfile(OUT "pending_unique.csv","r");CHECK(fgets(line,sizeof line,f));int listed=0,covered=0,longer=0;
  while(fgets(line,sizeof line,f)){
   line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3);Cell *p=audit_lookup(parse_board(v+1),0);
   CHECK(p&&p->rap==atoi(v[0])&&!p->listed++&&p->local>p->rap);listed++;
  }done(f);
  for(int i=0;i<4194304;i++){Cell *p=table+i;if(!p->rap)continue;
   if(p->local<=p->rap)covered++;else{CHECK(p->listed);longer+=p->local<99;}
  }
  printf("exact_pending=%d local_covered=%d longer_local=%d\n",listed,covered,longer);
 }
 free(table);
}
#ifndef AUDIT_LIBRARY
int main(void){setbuf(stdout,NULL);init();init_lines();load_targets();load_root_results();audit(91);audit(92);return 0;}


#endif
