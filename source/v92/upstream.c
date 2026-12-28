#define AUDIT_LIBRARY
#include "audit.c"
static int contribution[COUNT],assigned[COUNT],links[COUNT],allocated[COUNT],hardCount[COUNT];
int main(void){
 init();init_lines();load_targets();
 table=calloc(4194304,sizeof(Cell));CHECK(table);
 char line[65536],*v[24],file[128];FILE *f=openfile(OUT "pending_unique.csv","r");CHECK(fgets(line,sizeof line,f));
 int total=0;
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3);
  Cell *p=audit_lookup(parse_board(v+1),1);p->local=0;p->rap=atoi(v[0]);total++;
 }done(f);
 for(int i=0;i<COUNT;i++)audit_lookup(targets[i].board,1)->local=i+1;
 FILE *out=openfile(OUT "upstream.csv","wb");
 fputs("v91_parent,ply,cap,affected_v92,hard_v92,assigned_pending,black,white,default\n",out);
 int left=total;
 for(int ver=92;ver>=91;ver--){
  for(int part=0;part<(ver==92?18:17);part++){
   sprintf(file,ver==92?OUT "wl_v91_wb4_%06d.csv":IN "wl_v90_reselected_wb3_%06d.csv",part?20+20000*(part-1):0);
   f=openfile(file,"rb");CHECK(fgets(line,sizeof line,f));
   while(fgets(line,sizeof line,f)){
    if(!strstr(line,":4 ")&&!strstr(line,":4,")&&!strstr(line,":4\n")&&!strstr(line,":4\r"))continue;
    CHECK(fields76(line,v)==14);int id=atoi(v[0]),def=point(v[11]);Board b=parse_board(v+9);
    for(int ex=0;ex<2;ex++){
     const char *s=v[12+ex];
     while(*s&&*s!='\r'&&*s!='\n'){
      int w=token76(&s),m=def,d=0;CHECK(*s++==':');
      if(ex){m=token76(&s);CHECK(*s++==':');}
      while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
      if(k!=4)continue;
      Board z=b,key;put(&z,1,w);put(&z,0,m);canonical84(z,&key);Cell *p=audit_lookup(key,0);if(ver==91&&(!p||!p->local))continue;CHECK(p);
      if(ver==92){
       assigned[id]++;
       if(d==p->rap&&!p->listed){p->listed=1;contribution[id]++;}
      }else{
       int j=p->local-1;CHECK(j>=0&&j<COUNT&&same(&targets[j].board,&key));
       if(d!=targets[j].cap||!contribution[j])continue;
       links[id]++;hardCount[id]+=assigned[j]>=100;allocated[id]+=contribution[j];left-=contribution[j];contribution[j]=0;
      }
     }
    }
    if(ver==91&&allocated[id])fprintf(out,"%d,%s,%s,%d,%d,%d,%s,%s,%s\n",id,v[6],v[7],links[id],hardCount[id],allocated[id],v[9],v[10],v[11]);
   }done(f);
  }
 }
 done(out);printf("pending=%d unassigned=%d\n",total,left);CHECK(!left);return 0;
}

