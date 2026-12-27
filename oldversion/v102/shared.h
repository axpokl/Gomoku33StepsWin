
 int *multiplicity=calloc(total+1,sizeof(int));U *blocked=calloc(total+1,1);
 CHECK(multiplicity&&blocked);
 for(int l=0;l<total;l++){
  Final101 x=wins[l];Cell *p=x.key;
  CHECK(p->listed<=0);
  if(!p->listed||wins[-p->listed-1].d>x.d)p->listed=-l-1;
 }
 if(total)for(int i=0;i<G;i++)if(live[i])for(int w=0;w<N;w++)if(g[i].d[w]){
  Board b=g[i].b,z;put(&b,1,w);if(!probe[sig(b)])continue;canonical84(b,&z);Cell *k=audit_lookup(z,0);
  if(k&&k->listed<0){
   int c=-k->listed-1;multiplicity[c]++;if(g[i].to[w]>=0)blocked[c]=1;
  }
 }
 FILE *f=openfile(DIR "tail_replace.csv","wb");
 fputs("node,white,old_black,old_limit,black,total,kind,part,source,source_white,source_black,transform,entries\n",f);
 int groups=0;
 for(int l=0;l<total;l++)if(!blocked[l]&&multiplicity[l])groups++;
 for(int i=0;i<G;i++)if(live[i]&&g[i].cost)for(int w=0;w<N;w++)if(g[i].to[w]<0){
  Board b=g[i].b,z;put(&b,1,w);int t=canonical84(b,&z);Cell *p=audit_lookup(z,0);
  if(!p||p->listed>=0)continue;
  int l=-p->listed-1;if(blocked[l])continue;Final101 x=wins[l];
  Board q=g[x.i].b,y;put(&q,1,x.w);int u=canonical84(q,&y);CHECK(same(&y,&z));
  int tr=compose[inv[u]][t];int m=rot[inv[tr]][x.m];
  Board old=after(i,w,m),proof=after(x.i,x.w,x.m);old=turn(&old,tr);CHECK(same(&old,&proof));
  CHECK(m!=w&&free_at(&g[i].b,m)&&++joined<250000);
  int oldm=g[i].m[w],oldd=g[i].d[w];
  join96[joined]=(Join96){i,w,oldm,oldd,g[i].to[w],g[i].kind[w],-1,0,0};
  jnext[joined]=jhead[i];jhead[i]=joined;
  g[i].to[w]=0;g[i].m[w]=m;g[i].d[w]=x.d;g[i].kind[w]=x.k;
  fprintf(f,"%d,%s,%s,%d,%s,%d,%d,%d,%d,%s,%s,%d,%d\n",i,coord[w],coord[oldm],oldd,coord[m],x.d,x.k,x.tid,x.i,coord[x.w],coord[x.m],tr,multiplicity[l]);count++;
 }
 int expected=0;for(int l=0;l<total;l++)if(!blocked[l])expected+=multiplicity[l];
 CHECK(expected==count);free(blocked);free(multiplicity);done(f);free(wins);
 printf("tail verified %d still live %d groups %d used %d\n",verified,total,groups,count);
}

