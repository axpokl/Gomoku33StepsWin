static int *to8;
static Trace tr8;
static int readlocal8(FILE*f,int t,int w,Board y,int ply,int m,int k){
 int us,tree,d=get83(f);CHECK(fread(&us,4,1,f)==1&&fread(&tree,4,1,f)==1);
 replay4(f,&tr8,t,w,y,ply,m,d,k,us,tree);return d;
}
static int subtree8(FILE*f,int h,int t,Board b,int m,int ply){
 CHECK(ply<=31&&m<N&&free_at(&b,m));put(&b,0,m);CHECK(!five(&b,0,m));
 int j=++top4;CHECK(j<MAXB4);Vertex*p=raw4+j;p->b=b;p->active=1;p->ply=ply;p->to=to8+j*N;
 src4[j]=(Source4){t,t,0,m,h,0,1,ftell(f),0};
 for(int x=0;x<N-ply;x++){
 int w=get83(f),v=get83(f),k=get83(f);CHECK(w<N&&v<N&&!p->d[w]&&free_at(&b,w));
 Board y=b;put(&y,1,w);CHECK(!five(&y,1,w)&&free_at(&y,v));
 int d=0;if(k==8){int c=subtree8(f,h,t,y,v,ply+2);p->to[w]=c;d=raw4[c].mx;}
 else d=readlocal8(f,t,w,y,ply+2,v,k);
 p->d[w]=d;p->kind[w]=k;p->m[w]=v;if(d>p->mx)p->mx=d;
 }
 src4[j].end=ftell(f);return j;
}
static void copy8(void){
 for(int j=1;j<=top4;j++){
 int i=NG+j;g[i]=raw4[j];g[i].to=arena4+j*N;
 for(int w=0;w<N;w++)g[i].to[w]=raw4[j].to[w]?NG+raw4[j].to[w]:0;
 }
}
static void load8(int passes){
 start8();g=calloc(LIM4,sizeof(Vertex));dest5=calloc(685000*N,4);CHECK(g&&dest5);
 base8();
 int np=0;
 for(int i=0;i<NG;i++)if(g[i].active){before4[i]=g[i].mx;np++;}
 CHECK(np==252520);
 jobs4=calloc(JOB4,sizeof(Trial));nums4=n8;initial4=0;
 raw4=calloc(MAXB4,sizeof(Vertex));to8=calloc(MAXB4*N,4);arena4=calloc(MAXB4*N,4);CHECK(raw4&&to8&&arena4&&jobs4);
 tr8.active=1;int found=0,focus=0;U prev[18000]={0};
 FILE*out=openfile(D4 "trials.csv","wb");fputs("task,parent,white,focus,old,reply,total,kind,part,offset,end,subtree\n",out);
 for(int r=0;r<=passes;r++){
 for(int z=0;z<20;z++){
 char name[150],row[300];int h=20*r+z;
 if(!r)sprintf(name,D4 "result_%02d.csv",z);else sprintf(name,D4 "deep%d_%02d.csv",r,z);
 FILE*in=openfile(name,"rb");
 if(!r)sprintf(name,D4 "local_%02d.proof",z);else sprintf(name,D4 "deep%d_%02d.proof",r,z);
 FILE*pf=openfile(name,"rb");
 while(fgets(row,sizeof row,in)){
 int t,m,d,k;long off,end;CHECK(sscanf(row,"%d,%d,%d,%d,%ld,%ld",&t,&m,&d,&k,&off,&end)==6);
 CHECK(t>=0&&t<n8&&prev[t]++==r&&ftell(pf)==off&&!direct4[t].total&&!one4[t]);
 Work8 a=jobs8[t];Vertex*p=g+a.id;Board b=p->b;put(&b,1,a.w);
 CHECK(p->active&&p->m[a.w]==a.m&&p->kind[a.w]==4&&!p->to[a.w]&&p->d[a.w]==a.cap&&same(&b,&a.b));
 if(!k){CHECK(!d&&off==end);continue;}
 CHECK(m>=0&&m<N&&free_at(&b,m));jobs4[t]=(Trial){b,a.id,a.w,0,a.m,a.ply,1,0,1};
 if(k==8){int j=subtree8(pf,h,t,b,m,a.ply);one4[t]=j;CHECK(raw4[j].mx==d);mark4(j);}
 else{
 CHECK(get83(pf)==a.w&&get83(pf)==m&&get83(pf)==k);
 CHECK(readlocal8(pf,t,a.w,b,a.ply,m,k)==d);direct4[t]=(Answer){m,d,k};
 }
 CHECK(ftell(pf)==end);found++;focus+=a.focus;
 fprintf(out,"%d,%d,%s,%d,%s,%s,%d,%d,%d,%ld,%ld,%d\n",t,a.id,coord[a.w],a.focus,coord[a.m],coord[m],d,k,h,off,end,one4[t]?NG+one4[t]:0);
 }CHECK(fgetc(pf)==EOF);done(pf);done(in);
 }
 for(int t=0;t<n8;t++)CHECK(prev[t]==r+1||one4[t]||direct4[t].total);
 printf("pass=%d candidates=%d focus=%d nodes=%d checked=%ld peak=%ld\n",r,found,focus,top4,proof4,peak4);
 }
 done(out);copy8();
}
