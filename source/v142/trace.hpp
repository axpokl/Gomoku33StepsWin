Choice probe142(Engine&e,const Board&b,int ply,int cap,int budget,int frame,int sorted,vector<string> seq){
 bool white=ply%2;
 int k=int(&e-engines);Sleep(1);
 char sync[8192];fputs("ABOUT\n",e.in);fflush(e.in);waiting[k]=1;
 do{if(!fgets(sync,sizeof(sync),e.out)){DWORD status;GetExitCodeProcess(e.process,&status);fprintf(stderr,"engine %d exit=%lu errno=%d\n",k,status,errno);exit(4);}}while(!strstr(sync,"name="));waiting[k]=0;
 fprintf(e.in,"INFO max_moves %d\nINFO max_node %d\nINFO time_left 50000000\nBOARD\n",cap,budget);
 int next[2]{};
 for(int n=0;n<ply;n++){
  int&x=next[n%2];while(x<225&&b[x]!=(n%2?8:1))x++;
  require(x<225);int y=transform(frame,sorted?x:z(seq[n]));fprintf(e.in,"%d,%d,%d\n",y%15,y/15,(n+white)%2+1);x++;
 }
 fputs("DONE\n",e.in);require(!fflush(e.in));int pv=-1,length=0,depth=0;char line[8192];
 for(;;){
  require(fgets(line,sizeof(line),e.out));raw142<<line;if(!strncmp(line,"ERROR",5)||!strncmp(line,"UNKNOWN",7)){printf("error ply=%d cap=%d %s",ply,cap,line);return {};}
  int x,y;if(sscanf(line,"%d,%d",&x,&y)==2){
   require(0<=x&&x<15&&0<=y&&y<15);
   int m=x+y*15,z=0;while(z<225&&transform(frame,z)!=m)++z;require(z<225&&!b[z]);
   return {z,(pv==m&&length>0&&length%2!=white&&length+ply<=cap)?length+ply:0,depth,(pv==m&&length>0&&length%2!=white)?length+ply:0};
  }
  if(sscanf(line,"MESSAGE depth %d",&depth)!=1)continue;
  char*ev=strstr(line," ev "),*p=strstr(line," pv ");pv=-1;length=0;
  if(ev&&p&&isalpha(p[4])&&isdigit(p[5])){
   pv=tolower(p[4])-'a'+15*(atoi(p+5)-1);
   char s[32],trail;require(sscanf(ev+4,"%31s",s)==1);
   if(sscanf(s,white?"-M%d%c":"+M%d%c",&length,&trail)!=1){
    length=0;if(!white&&sscanf(s,"M%d%c",&length,&trail)!=1)length=0;
   }
  }
 }
}
