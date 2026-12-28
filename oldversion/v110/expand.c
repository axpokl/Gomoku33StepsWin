#include "plan.h"
static U **sub, *frame,zero;
static U*skip10(U*s){int n=*s++;while(n--)s=skip10(s+2);return s;}
static void emit10(Pack9*z,U*s,int t){
 int n=*s++;add9(z,n);while(n--){add9(z,*s==255?255:rot[t][*s]);add9(z,rot[t][s[1]]);emit10(z,s+2,t);s=skip10(s+2);}
}
static void read10(){
 sub=calloc(nr9*N,sizeof(U*));frame=calloc(nr9*N,1);CHECK(sub&&frame);
 for(int h=0;h<20;h++){char file[128];sprintf(file,OUT9 "proof108_%02d.dat",h);FILE*f=openfile(file,"rb");int i,n;
 while(fread(&i,4,1,f)){CHECK(fread(&n,4,1,f));U*s=malloc(n+1),*end=s+n;CHECK(fread(s,1,n,f)==n);
 for(int w=0;w<N;w++)if(R[i].d[w]&&R[i].link[w]<12800000){
 if(R[i].link[w])continue;
 U c=R[i].code[w]=*s++;CHECK(c);if(c>=64){sub[i*N+w]=s;s=skip10(s);}
 }else if(R[i].link[w]>=12800000){U c=R[i].code[w]=*s++;CHECK(c>=64);sub[i*N+w]=s;s=skip10(s);}
 CHECK(s==end);}done(f);}
}
static void extend10(){
 Search*q=workspace();int terminal=0,implicit=0;
 for(int i=oldn;i<nr9;i++){
 P*p=R+i;memset(p->d,0,N);int k=src10[i],t=compose[inv[R[k/N].link[k%N]%8]][frame[k]],c=R[k/N].code[k%N];CHECK((c&63)<=p->lim);
 U*s=sub[k],*match[256]={0};int n=*s++;while(n--){match[*s==255?255:rot[t][*s]]=s+1;s=skip10(s+2);}
 for(int w=0;w<N;w++)if(free_at(&p->b,w)){
 int e=i*N+w;U*a=match[w]?match[w]:match[255];Board b=p->b;put(&b,1,w);int m,d;
 if(a){m=rot[t][*a];sub[e]=a+1;frame[e]=t;d=c;}
 else{setup(q,&b);if(q->len[4]){m=gap(q,4,0)[0];d=p->ply+2;}
 else{CHECK(!q->len[24]);U mate[N];m=fork_now(q,-1,mate);CHECK(m>=0);d=64+p->ply+4;sub[e]=&zero;implicit++;}}
 CHECK(free_at(&b,m));put(&b,0,m);if(five(&b,0,m)){d=p->ply+2;terminal++;}
 p->m[w]=m;p->code[w]=d;p->d[w]=d&63;CHECK(p->d[w]<=p->lim);
 }
 }release(q);printf("new terminal=%d implicit=%d\n",terminal,implicit);
}
static int *ix;static U *tag;
#define MASK10 ((1u<<27)-1)
static int lookup10(int i,int w,Hash h,int leaf,int *t){
 P*p=R+i;h=add(h,1,w);if(leaf)h=add(h,0,p->m[w]);Q k=h.h[smallest(h)];
 unsigned x=(k^(k>>32))&MASK10;
 for(;;x=(x+1)&MASK10){
 if(!ix[x]){if(!leaf&&i<oldn)return -1;ix[x]=i*N+w+1;tag[x]=k>>56;return -1;}
 if(tag[x]!=(k>>56))continue;int rec=ix[x]-1,j=rec/N,y=rec%N;P*r=R+j;if(r->ply!=p->ply)continue;
 Board raw=r->b,b=p->b;put(&raw,1,y);put(&b,1,w);if(leaf){put(&raw,0,r->m[y]);put(&b,0,p->m[w]);}
 *t=orient(&raw,&b);if(*t>=0)return rec;
 }}

static void copy10(int e,int k,int t){
 P*p=R+e/N,*r=R+k/N;int w=e%N,y=k%N;
 CHECK(!p->link[w]);p->m[w]=rot[t][r->m[y]];p->d[w]=r->link[y]?r->d[y]:r->code[y]&63;p->code[w]=r->code[y];sub[e]=sub[k];frame[e]=compose[t][frame[k]];
 if(r->link[y])p->link[w]=r->link[y]/8*8+compose[t][r->link[y]%8];
}
static int unify10(){
 ix=calloc(MASK10+1,4);tag=calloc(MASK10+1,1);CHECK(ix&&tag);
 int diff=0,bad=0,dup=0,links=0,old=0;
 LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);hz=freq.QuadPart;vcf_limit=30000;Search*q=workspace();int fail=0;
 int *pick=calloc((nr9-oldn)*N,4);CHECK(pick);
 for(int lim=1;lim<=33;lim+=2)for(int i=oldn;i<nr9;i++){P*p=R+i;if(lim!=p->lim)continue;Hash h=hh(p->b);
 for(int w=0;w<N;w++)if(p->d[w]){int t;lookup10(i,w,h,0,&t);}}
 for(int i=0;i<oldn;i++){P*p=R+i;Hash h=hh(p->b);
 for(int w=0;w<N;w++)if(p->d[w]){
 int t,k=lookup10(i,w,h,0,&t);if(k<0)continue;
 int *u=pick+k-oldn*N;int d=p->link[w]?p->d[w]:p->code[w]&63;
 if(d<=R[k/N].lim){*u=i*N+w+1;}
 else if(rot[t][R[k/N].m[k%N]]!=p->m[w]){bad++;if(p->link[w]){links++;
 Board b=p->b;put(&b,1,w);put(&b,0,p->m[w]);q->deadline=ticks()+hz/2;q->quick=0;int cap=R[k/N].lim;
 int v=prove(q,&b,p->ply+2,cap,100000000,NULL);if(!v&&q->deadline>ticks())v=explicit_vct(q,&b,p->ply+2,cap);
 if(v){Pack9 z={0};pack9(&z,&q->tr,q->tr.last,0);sub[i*N+w]=z.a;p->code[w]=v+(q->vct?128:64);*u=i*N+w+1;}
 else {int z=oldn+p->link[w]/8-1600000;CHECK(z>=oldn&&z<nr9);printf("aliases=%d ",num10[z]);CHECK(num10[z]==1);int prev=p->link[w];p->link[w]=0;copy10(i*N+w,k,t);p->link[w]=prev/8*8;P*r=R+z;r->b=p->b;put(&r->b,1,w);put(&r->b,0,p->m[w]);r->lim=p->d[w];CHECK(r->lim>r->ply);printf("failed %d link=%d row=%d w=%d cap=%d d=%d\n",++fail,p->link[w],i,w,cap,d);}}}
 }}
 release(q);if(fail){free(ix);free(tag);free(pick);return 1;}printf("old bad=%d links=%d\n",bad,links);
 for(int i=0;i<nr9;i++){P*p=R+i;Hash h=hh(p->b);
 for(int w=0;w<N;w++)if(p->d[w]){
 int t,k=lookup10(i,w,h,0,&t);if(k<0)continue;
 int u=pick[k-oldn*N]-1;
 if(u>=0){Board a=R[u/N].b,b=p->b;put(&a,1,u%N);put(&b,1,w);t=orient(&a,&b);CHECK(t>=0);k=u;}
 if(i<oldn&&u>=0)continue;
 if(rot[t][R[k/N].m[k%N]]==p->m[w])continue;
 if(i<oldn){if(p->link[w])continue;old++;}
 copy10(i*N+w,k,t);if(u>=0&&p->link[w]&&p->d[w]>p->lim){p->link[w]=0;p->d[w]=p->code[w]&63;CHECK(p->d[w]<=p->lim);}diff++;
 }}
 printf("changed=%d old=%d\n",diff,old);return 0;
}
static int row10(int id){return id>=1600000?oldn+id-1600000:at9[id]-1;}
static void save10(){
 for(int d=31;d>=1;d-=2)for(int i=0;i<nr9;i++)if(R[i].ply==d){P*p=R+i;int hi=0;for(int w=0;w<N;w++){
 if(p->link[w]){int v=R[row10(p->link[w]/8)].lim;CHECK(v<=p->d[w]);p->d[w]=v;}if(hi<p->d[w])hi=p->d[w];}CHECK(hi<=p->lim);p->lim=hi;}
 FILE*f=openfile(DEST "play_00.csv","wb"),*c=openfile(DEST "cap110.bin","wb"),*pr[20];Pack9 z={0};
 for(int j=0;j<20;j++){char name[128];sprintf(name,DEST "proof110_%02d.dat",j);pr[j]=openfile(name,"wb");}
 fputs("parent,ply,limit,black,white,default,exceptions,links\n",f);
 memset(ix,0,4ull*(MASK10+1));int all=0,uniq=0,links=0,term=0;
 for(int i=0;i<nr9;i++){P*p=R+i;Hash h=hh(p->b);z.n=0;fprintf(f,"%d,%d,%d,",p->id,p->ply,p->lim);
 for(int j=0;j<2;j++){for(int w=0;w<N;w++)if(has(&p->b,j,w))fputs(coord[w],f);fputc(',',f);}
 int cnt[N]={0},dm=0;for(int w=0;w<N;w++)if(p->d[w]){int m=p->m[w];cnt[m]++;if(cnt[m]>cnt[dm])dm=m;}
 fprintf(f,"%s,",coord[dm]);int sp=0;
 for(int w=0;w<N;w++)if(p->d[w]){
 if(p->m[w]!=dm)fprintf(f,"%s%s:%s",sp++?" ":"",coord[w],coord[p->m[w]]);
 if(p->link[w]){links++;continue;}int t;all++;uniq+=lookup10(i,w,h,1,&t)<0;
 U v=p->code[w];CHECK(v);add9(&z,v);if(v>=64)emit10(&z,sub[i*N+w],frame[i*N+w]);else term++;
 }
 sp=0;fputc(',',f);for(int w=0;w<N;w++)if(p->link[w])fprintf(f,"%s%s:%d:%d",sp++?" ":"",coord[w],p->link[w]/8,p->link[w]%8);fputc('\n',f);
 CHECK(fwrite(p->d,1,N,c)==N);FILE*g=pr[i%20];fwrite(&i,4,1,g);fwrite(&z.n,4,1,g);CHECK(fwrite(z.a,1,z.n,g)==z.n);
 if(i+1==nr9||fast[i]!=fast[i+1])printf("stage=%d parents=%d leaves=%d distinct=%d terminal=%d links=%d\n",fast[i],i+1,all,uniq,term,links);
 }done(f);done(c);for(int j=0;j<20;j++)done(pr[j]);
}
int main(){plan10();read10();for(int j=0;;j++){CHECK(j<5);extend10();if(!unify10())break;}save10();}

