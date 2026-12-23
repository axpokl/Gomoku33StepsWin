#include "expand.h"
static void readlocal(int check){
 FILE *f=openfile(D "extra.csv","r");char line[256];CHECK(fgets(line,sizeof line,f));int left=0;
 for(int k=1;k<=nn;k++){
  Task *r=tasks88+k;int id,m,d,h,y;
  CHECK(fgets(line,sizeof line,f)&&sscanf(line,"%d,%d,%d,%d,%d",&id,&m,&d,&h,&y)==5&&id==k);
  if(r->lock)CHECK(r->m==m);
  CHECK(h>=0&&h<=5&&!!h==!!d&&(!d||(d%2&&d>r->ply&&d<=r->cap&&m<N&&free_at(&r->b,m))));
  if(r->how||h==1)CHECK(h==r->how&&d==r->d);
  CHECK(y==NONE||(y<N&&free_at(&r->b,y)));
  r->m=m;r->d=d;r->how=h;r->prior=y;left+=!d;
 }
 CHECK(!fgets(line,sizeof line,f));done(f);printf("unresolved=%d\n",left);if(!check)return;
 f=openfile(D "extra.proof","rb");U *seen=calloc(nn+1,1);Trace *q=calloc(np+1,sizeof(Trace));CHECK(seen&&q);int k;
 for(;;){
  CHECK(fread(&k,4,1,f)==1);if(!k)break;CHECK(k>=-np&&k<=nn);
  Trace *z=q+(k<0?-k:0);CHECK(k>0||!z->active);z->active=1;z->n=0;z->last=decode83(f,z,34,1);
  if(k>0){Task *r=tasks88+k;CHECK(!seen[k]++&&r->how>=4&&after88(r,r->m,r->d,r->how-4,z,0));}
 }
 CHECK(fgetc(f)==EOF&&!ferror(f));done(f);
 for(k=1;k<=nn;k++){
  Task *r=tasks88+k;
  if(r->how>=4)CHECK(seen[k]);else if(r->how>=2)CHECK(q[r->i].active&&after88(r,r->m,r->d,r->how-2,q+r->i,r->t));
 }
 for(int i=0;i<=np;i++)free(q[i].v);free(q);free(seen);puts("extra replay ok");
}
static int snapshot;static Set *bad88;
static void loadlog(void){
 bad88=calloc(nn+1,sizeof(Set));CHECK(bad88);FILE *f=fopen(D "rapfi.csv","r");if(!f)return;char line[240];CHECK(fgets(line,sizeof line,f));int nbad=0,ngood=0,ix=0;
 while(fgets(line,sizeof line,f)){
  int k,m,p,c,b,d,play,first,ms,dep;char ev[32];if(snapshot&&!strchr(line,10))break;ix++;
  CHECK(strchr(line,10)&&sscanf(line,"%d,%d,%d,%d,%d,%31[^,],%d,%d,%d,%d,%d",&k,&m,&p,&c,&b,ev,&d,&play,&first,&ms,&dep)==11);
  CHECK(k>=1&&k<=nn);Task *r=tasks88+k;
  CHECK((m==NONE||(m>=0&&m<N&&free_at(&r->b,m)))&&p==r->ply+(m!=NONE)&&c==r->cap&&play>=0&&play<N&&play!=m&&free_at(&r->b,play));
  if(m!=NONE){CHECK(!r->lock||m==r->m);r->prior=m;}
  if(d){
   CHECK(d<=c&&d>p&&d%2&&first==play&&ev[0]==(m==NONE?'+':'-')&&ev[1]=='M'&&number76(ev+2,33)+p==d);
   if(m==NONE&&d==p+1){Board z=r->b;put(&z,0,play);CHECK(five(&z,0,play));m=play;}
   if(m!=NONE){CHECK(!r->d);if((bad88[k].bits[m/64]>>(m%64))&1)continue;r->m=m;r->d=d;r->how=6;r->prev=ix;ngood++;}
  }
  if(m!=NONE){if(r->spent<b)r->spent=b;if(ev[0]=='+'&&ev[1]=='M'&&first==play&&p%2){nbad++;mark(bad88+k,m);if(r->prior==m&&!r->lock)r->prior=NONE;}}
 }
 done(f);printf("log=%d confirmed=%d rejectedWhite=%d\n",ix,ngood,nbad);
}
