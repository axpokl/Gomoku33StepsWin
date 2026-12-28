/* Assign source IDs before parallel verification so every replay has the same order. */
static int offset7[61];static long trace7[JOB4];static volatile LONG part7=-1;
static unsigned __stdcall thread7(void *arg){
 Trace tr={0};tr.active=1;
 for(;;){
  int h=InterlockedIncrement(&part7);if(h>=60)break;if(offset7[h]==offset7[h+1])continue;
  char name[128],row[512];sprintf(name,"map/v107/refine/%s_%02d.csv",h<20?"cut":h<40?"long":"wide",h%20);FILE *ff=openfile(name,"rb");sprintf(name,"map/v107/refine/%s_%02d.proof",h<20?"cut":h<40?"long":"wide",h%20);FILE *pf=openfile(name,"rb");
  int ix=offset7[h];
  while(fgets(row,sizeof row,ff)){
   int i,w,m,d,k,us,tree;CHECK(sscanf(row,"%d,%d,%d,%d,%d,%d,%d",&i,&w,&m,&d,&k,&us,&tree)==7);
   CHECK(i>=0&&i<NG&&g[i].active&&w>=0&&w<N&&g[i].to[w]>0&&d<=(h<20?g[i].d[w]:33));
   Board b=g[i].b;put(&b,1,w);CHECK(m>=0&&m<N&&free_at(&b,m)&&!five(&b,1,w));int ply=g[i].ply+2;long at=ftell(pf);
   replay4(pf,&tr,i,w,b,ply,m,d,k,us,tree);
   CHECK(ix<offset7[h+1]);int t=ix++;jobs4[t]=(Trial){b,i,w,g[i].to[w],g[i].m[w],ply,1,0,1};direct4[t]=(Answer){m,d,k,0,tree,us,0};trace7[t]=at;
  }CHECK(ix==offset7[h+1]&&fgetc(pf)==EOF);done(pf);done(ff);
 }
 free(tr.v);return 0;
}
static void parallel7(int parts){
 CHECK(parts==20||parts==60);
 for(int h=0;h<60;h++){
  offset7[h]=nums4;if(h>=parts)continue;
  char name[128],row[512];sprintf(name,"map/v107/refine/%s_%02d.csv",h<20?"cut":h<40?"long":"wide",h%20);FILE *f=openfile(name,"rb");
  while(fgets(row,sizeof row,f)){nums4++;CHECK(nums4<JOB4);}done(f);
 }
 offset7[60]=nums4;
 HANDLE threads[16];
 for(int i=0;i<16;i++){threads[i]=(HANDLE)_beginthreadex(NULL,0,thread7,NULL,0,NULL);CHECK(threads[i]);}
 CHECK(WaitForMultipleObjects(16,threads,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int i=0;i<16;i++)CloseHandle(threads[i]);
 FILE *dc=openfile(D4 "direct.csv","wb");fputs("task,part,parent,white,reply,total,kind,us,tree,offset\n",dc);
 for(int h=0;h<parts;h++)for(int t=offset7[h];t<offset7[h+1];t++){
  Trial a=jobs4[t];Answer x=direct4[t];fprintf(dc,"%d,%d,%d,%s,%s,%d,%d,%d,%d,%ld\n",t,h,a.i,coord[a.w],coord[x.move],x.total,x.kind,x.us,x.tree,trace7[t]);
 }
 done(dc);printf("direct candidates=%d\n",nums4-offset7[0]);
}
