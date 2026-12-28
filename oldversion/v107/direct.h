 int cut=0;FILE *dc=openfile(D7 "direct.csv","wb");fputs("task,part,parent,white,reply,total,kind,us,tree,offset\n",dc);
 for(int h=0;h<20;h++){
  char name[128],row[512];sprintf(name,D7 "cut_%02d.csv",h);FILE *ff=openfile(name,"rb");sprintf(name,D7 "cut_%02d.proof",h);FILE *pf=openfile(name,"rb");
  while(fgets(row,sizeof row,ff)){
   int i,w,m,d,k,us,tree;CHECK(sscanf(row,"%d,%d,%d,%d,%d,%d,%d",&i,&w,&m,&d,&k,&us,&tree)==7);
   CHECK(i>=0&&i<NG&&g[i].active&&w>=0&&w<N&&g[i].to[w]>0&&d<=g[i].d[w]);
   Board b=g[i].b;put(&b,1,w);CHECK(m>=0&&m<N&&free_at(&b,m)&&!five(&b,1,w));int ply=g[i].ply+2;long at=ftell(pf);
   replay4(pf,&tr,i,w,b,ply,m,d,k,us,tree);
   CHECK(nums4<JOB4);int t=nums4++;jobs4[t]=(Trial){b,i,w,g[i].to[w],g[i].m[w],ply,1,0,1};direct4[t]=(Answer){m,d,k,0,tree,us,0};cut++;
   fprintf(dc,"%d,%d,%d,%s,%s,%d,%d,%d,%d,%ld\n",t,h,i,coord[w],coord[m],d,k,us,tree,at);
  }CHECK(fgetc(pf)==EOF);done(pf);done(ff);
 }
 done(dc);printf("direct candidates=%d\n",cut);

