#define main original_search
#include "search.c"
#undef main

static int head91[HSIZE],next91[COUNT],uses[COUNT];
static U complete[COUNT],blocked[3][130000],before91[3][130000];
static int edges91,identified;
static U internal[3][130000][N];
static FILE *mapping;
static void edge91(int layer,int id,int white,int blackMove,int limit){
 Parent *p=&parents[layer][id];
 if(!p->valid)return;
 edges91++;
 if(internal[layer][id][white])return;
 Board z=p->board,b;
 put(&z,1,white);put(&z,0,blackMove);
 int frame=canonical84(z,&b);
 for(int j=head91[hash84(b)];j;j=next91[j-1]){
  Target *t=targets+j-1;
  if(!same(&t->board,&b))continue;
  CHECK(t->cap<=limit);
  uses[j-1]++;identified++;
  fprintf(mapping,"%d,%d,%s,%s,%d,%d,%d\n",layer,id,coord[white],coord[blackMove],j-1,frame,limit);
  break;
 }
}
static void index91(void){
 for(int i=0;i<COUNT;i++){
  int h=hash84(targets[i].board);
  next91[i]=head91[h];head91[h]=i+1;
 }
 char link[512],*cols[24];
 FILE *links=openfile(IN "links.csv","r");CHECK(fgets(link,sizeof link,links));
 while(fgets(link,sizeof link,links)){
  CHECK(fields76(link,cols)==8);
  internal[atoi(cols[0])][atoi(cols[1])][point(cols[2])]=1;
 }
 done(links);
 mapping=openfile(OUT "third_links.csv","wb");
 fputs("layer,parent,white,black,target,transform,limit\n",mapping);
 for(int part=0;part<=13;part++){
  char name[180],line[65536],*v[24];
  int layer=part>1?2:part;
  if(part<2)sprintf(name,IN "wl_v88_reselected_v90_%s.csv",part?"first":"base");
  else sprintf(name,IN "wl_v88_reselected_v90_second_%02d.csv",part-1);
  FILE *f=openfile(name,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==(layer==0?13:layer==1?8:9));
   int id=atoi(v[0]),col=layer==0?9:layer==1?5:6,def=point(v[col]);CHECK(def<N);
   for(int ex=0;ex<2;ex++){
    const char *s=v[col+1+ex];int d=0;
    while(*s&&*s!='\r'&&*s!='\n'){
     if(*s==' '||*s=='|'){s++;continue;}
     if(!layer&&!ex&&isdigit(*s)){d=atoi(s);s=strchr(s,'=')+1;}
     int w=token76(&s),m=def;
     if(ex){CHECK(*s++==':');m=token76(&s);}
     if(layer||ex){CHECK(*s++==':');d=atoi(s);while(isdigit(*s))s++;}
     if(layer==2){CHECK(*s++==':');while(isdigit(*s))s++;}
     edge91(layer,id,w,m,d);
    }
   }
  }done(f);printf("part %d edges %d matched %d\n",part,edges91,identified);
 }
 done(mapping);
 CHECK(edges91==30683266&&identified==335047);
 for(int i=0;i<COUNT;i++)CHECK(uses[i]==targets[i].refs);
}
static void roll91(void){
 char name[180],line[65536],*v[24];int admitted=0,strict=0;
 for(int part=0;part<=16;part++){
  int start=part?20+(part-1)*20000:0;
  sprintf(name,OUT "wl_v90_reselected_wb3_%06d.csv",start);
  FILE *f=openfile(name,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==14);
   int id=atoi(v[0]);CHECK(id>=0&&id<COUNT&&!complete[id]&&!rootVerified[id]);
   CHECK(atoi(v[7])==targets[id].cap&&atoi(v[8])<=targets[id].cap);
   int ok=!strstr(v[12],":4 ")&&!strstr(v[13],":4 ");
   for(int j=12;j<=13;j++){v[j][strcspn(v[j],"\r\n")]=0;int n=strlen(v[j]);if(n>=2&&!strcmp(v[j]+n-2,":4"))ok=0;}
   complete[id]=ok?1:2;admitted++;strict+=ok;
  }done(f);
 }
 FILE *f=openfile(OUT "third_links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int a=atoi(v[0]),i=atoi(v[1]),j=atoi(v[4]);
  before91[a][i]=1;if(!rootVerified[j]&&complete[j]!=1)blocked[a][i]=1;
 }done(f);
 for(int ply=33;ply>=3;ply-=2){
  f=openfile(IN "links.csv","r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==8);int a=atoi(v[0]),i=atoi(v[1]),b=atoi(v[4]),j=atoi(v[5]);
   if(parents[b][j].ply!=ply)continue;
   CHECK(parents[a][i].ply==ply-2);
   blocked[a][i]|=blocked[b][j];before91[a][i]|=before91[b][j];
  }done(f);
 }
 f=openfile(OUT "rounds.csv","wb");fputs("layer,parents,strict_before,strict_after,strict_pending,strict_percent\n",f);
 for(int a=0;a<3;a++){
  int n=0,x=0,y=0;for(int i=0;i<130000;i++)if(parents[a][i].valid){n++;x+=!before91[a][i];y+=!blocked[a][i];}
  fprintf(f,"%d,%d,%d,%d,%d,%.5f\n",a,n,x,y,n-y,100.*y/n);
 }
 fprintf(f,"3,%d,0,%d,%d,%.5f\n",admitted,strict,admitted-strict,100.*strict/admitted);
 done(f);printf("admitted=%d strict=%d H8_strict=%d\n",admitted,strict,!blocked[0][0]);
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();init_lines();load_targets();
 if(argc==1)index91();else {load_root_results();roll91();}
 return 0;
}

