/* Standalone checker: standard C plus Windows threading, no project or search headers.
   17x17 padded board, 1=black, 8=white, 64=border. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>
#include <process.h>
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"FAIL line %d %s\n",__LINE__,#x);fflush(stderr);exit(2);}}while(0)
#define SIZE 2600000
#define D "map/v115/"
typedef unsigned char Byte;
typedef struct{int id,ply,limit;Byte board[289],move[225],deadline[225],result[225];int child[225];int reached,ok,bound;} Row;
static Row *r;static int pos[225],cell[289],ids[SIZE],n,version;
static int dirs[4]={1,17,16,18};
typedef struct{int i,step;} Window;
static Window lines[572];static int linecount;
static int parse(char**s){
 int x=*(*s)++-'a';REQUIRE(x>=0&&x<15&&**s>='1'&&**s<='9');
 int y=strtol(*s,s,10);REQUIRE(y>=1&&y<=15);return (y-1)*15+x;
}
static int rotate9(int m,int t){
 int x=m%15,y=m/15;if(t&1){int tmp=x;x=y;y=tmp;}
 if(t&2)x=14-x;if(t&4)y=14-y;return y*15+x;
}
static int made(const Byte*b,int m,int k){
 for(int j=0;j<4;j++){int a=1,d=dirs[j];for(int i=m+d;b[i]==k;i+=d)a++;for(int i=m-d;b[i]==k;i-=d)a++;if(a>=5)return 1;}
 return 0;
}
static void readgame(void){
 int seen[289]={0};
 for(int i=0;i<225;i++){int m=i%15+1+17*(i/15+1);cell[m]=i;pos[i]=m;seen[m]=1;}
 for(int i=0;i<225;i++)for(int j=0;j<4;j++){int m=pos[i],d=dirs[j],k=1;for(;k<5&&seen[m+d*k];k++);if(k==5){REQUIRE(linecount<572);lines[linecount++]=(Window){m,d};}}
 REQUIRE(linecount==572);
 r=calloc(690000,sizeof(Row));REQUIRE(r);char path[200],s[32768];
 sprintf(path,D "cap%d.bin",version);FILE*c=fopen(path,"rb"),*f=fopen(version==115?"map/v115/play_00.csv":"map/v107/extended/play_00.csv","r");REQUIRE(c&&f&&fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
 char *v[8]={s};s[strcspn(s,"\r\n")]=0;
 for(int j=1;j<8;j++){char*q=strchr(v[j-1],',');REQUIRE(q);*q=0;v[j]=q+1;}
 REQUIRE(n<690000);Row*p=r+n;int id=p->id=atoi(v[0]);REQUIRE(id>=0&&id<SIZE&&!ids[id]);ids[id]=++n;
 p->ply=atoi(v[1]);p->limit=atoi(v[2]);REQUIRE(p->ply>0&&p->ply%2&&p->ply<=31&&p->limit<=33);
 memset(p->board,64,289);for(int i=0;i<225;i++)p->board[pos[i]]=0;
 for(int j=0;j<2;j++){char*u=v[j+3];int cnt=0;while(*u){int m=pos[parse(&u)];REQUIRE(!p->board[m]);p->board[m]=j?8:1;cnt++;REQUIRE(!made(p->board,m,p->board[m]));}REQUIRE(cnt==p->ply/2+1-j);}
 REQUIRE(p->board[pos[112]]==1);if(!id){REQUIRE(p->ply==1);p->reached=1;}
 char*u=v[5];int def=parse(&u);REQUIRE(!*u);memset(p->move,def,225);
 u=v[6];while(*u){int w=parse(&u);REQUIRE(!p->board[pos[w]]&&p->move[w]==def&&*u++==':');p->move[w]=parse(&u);REQUIRE(p->move[w]!=def);if(*u)REQUIRE(*u++==' ');}
 u=v[7];while(*u){int w=parse(&u);REQUIRE(!p->board[pos[w]]&&!p->child[w]&&*u++==':');int child=strtol(u,&u,10);REQUIRE(child>0&&child<SIZE&&*u++==':');int t=*u++-'0';REQUIRE(t>=0&&t<8);p->child[w]=child*8+t;if(*u)REQUIRE(*u++==' ');}
 REQUIRE(fread(p->deadline,1,225,c)==225);
 }
 REQUIRE(feof(f)&&fgetc(c)==EOF&&ids[0]);fclose(f);fclose(c);
 int edges=0,links=0;
 for(int i=0;i<n;i++){Row*p=r+i;int high=0;
 for(int w=0;w<225;w++){int d=p->deadline[w];REQUIRE(!!d==!p->board[pos[w]]);if(!d)continue;
 REQUIRE(d>=p->ply+2&&d%2&&d<=p->limit);if(d>high)high=d;
 int m=p->move[w];REQUIRE(w!=m&&!p->board[pos[m]]);p->board[pos[w]]=8;REQUIRE(!made(p->board,pos[w],8));p->board[pos[m]]=1;edges++;
 int j=p->child[w];if(j){REQUIRE(ids[j/8]);Row*q=r+ids[j/8]-1;REQUIRE(q->ply==p->ply+2&&q->limit==d);
 for(int z=0;z<225;z++)REQUIRE(q->board[pos[z]]==p->board[pos[rotate9(z,j%8)]]);
 q->reached=1;links++;}
 p->board[pos[w]]=p->board[pos[m]]=0;
 }REQUIRE(high==p->limit);}
 for(int i=0;i<n;i++)REQUIRE(r[i].reached);
 printf("parents=%d edges=%d links=%d\n",n,edges,links);
}
typedef struct{int next,child,w,b;} Entry9;
typedef struct{Entry9*a;int used,cap;Byte*src,*end;int mode;long long nodes,defaults,implicit;} Proof;
static int decode(Proof*t,int left,int root){
 REQUIRE(t->src<t->end);int count=*t->src++,head=0;Byte seen[256]={0};
 while(count--){REQUIRE(t->end-t->src>=2&&left>=2);int w=*t->src++,b=*t->src++;
 REQUIRE((w<225||(root&&w==255))&&!seen[w]++&&b<225);
 int h=++t->used;if(h>=t->cap){t->cap=t->cap?2*t->cap:512;t->a=realloc(t->a,sizeof(Entry9)*t->cap);REQUIRE(t->a);}
 int c=decode(t,left-2,0);t->a[h]=(Entry9){head,c,w,b};head=h;
 }return head;
}
static int attack(Byte*b,int m,int vct){
 for(int j=0;j<4;j++){int d=dirs[j];for(int offset=0;offset<5;offset++){
 int start=m-d*offset,score=0;for(int h=0;h<5;h++){int z=start+h*d;if(z<0||z>=289||b[z]>=8){score=99;break;}score+=b[z];}
 if(score==4||score==5)return 1;
 if(vct&&score==3&&start+5*d<289&&!b[start]&&!b[start+5*d])return 1;
 }}return 0;
}
/* A missing white edge is allowed only with a checked immediate black win
   or an explicit black double threat safe against that exact white stone. */
static void inspect(Proof*t,Byte*b,int head,int left,int root){
 int forced=-1,doublewin=0;int openings[572],no=0;Byte counter[289]={0};t->nodes++;
 for(int j=0;j<572;j++){
 int a=lines[j].i,d=lines[j].step;
 int v=b[a]+b[a+d]+b[a+2*d]+b[a+3*d]+b[a+4*d];
 REQUIRE(v!=40&&v!=32&&v!=5);
 if(v==4){int e=a;while(b[e])e+=d;if(forced>=0&&e!=forced)doublewin=1;forced=e;}
 else if(v==3)openings[no++]=j;
 else if(v==24)for(int k=0;k<5;k++)if(!b[a+k*d])counter[a+k*d]=1;
 }
 REQUIRE(left>=2);if(doublewin){REQUIRE(!head);return;}
 int map[256]={0};for(int h=head;h;h=t->a[h].next){int w=t->a[h].w;REQUIRE(w==255||!b[pos[w]]);map[w]=h;}
 int pairs[289][3],nf[289]={0},forks[225],nfo=0;
 if(forced<0){
 REQUIRE(t->mode&&left>=4);
 for(int j=0;j<no;j++){
 int z=openings[j],a=lines[z].i,d=lines[z].step,e=-1;
 for(int k=0;k<5;k++)if(!b[a+k*d]){
 int m=a+k*d;if(e<0){e=m;continue;}
 for(int side=0;side<2;side++){
 int x=side?m:e,y=side?e:m,c=nf[x];if(c==3)continue;int l=0;while(l<c&&pairs[x][l]!=y)l++;
 if(l==c){pairs[x][nf[x]++]=y;if(c==1)forks[nfo++]=x;}
 }}}
 REQUIRE(root||nfo);
 }else REQUIRE(map[cell[forced]]&&!map[255]);
 for(int w=0;w<225;w++){
 int z=pos[w];if(b[z]||(forced>=0&&z!=forced))continue;
 int h=map[w];if(!h&&map[255]){t->defaults++;h=map[255];}
 if(!h){
 REQUIRE(!counter[z]&&left>=4);int ok=0;
 for(int j=0;j<nfo;j++){int x=forks[j];if(x==z)continue;
 if(nf[x]>=3||(pairs[x][0]!=z&&pairs[x][1]!=z)){ok=1;break;}}
 REQUIRE(ok);t->implicit++;continue;
 }
 Entry9 a=t->a[h];int m=pos[a.b];b[z]=8;REQUIRE(!b[m]);b[m]=1;REQUIRE(attack(b,m,t->mode));
 if(made(b,m,1))REQUIRE(!a.child);else inspect(t,b,a.child,left-2,0);
 b[m]=b[z]=0;
 }
}
static Byte **proof_at;static int *proof_len;
static volatile LONG seen9[690000],part9=-1,rowsdone;
static long long stats[20][6];
static unsigned __stdcall worker(void*arg){
 int id=(int)(intptr_t)arg;Proof t={0};
 for(;;){
 int h=InterlockedIncrement(&part9);if(h>=20)break;
 char file[128];sprintf(file,D "proof%d_%02d.dat",version,h);FILE*f=fopen(file,"rb");REQUIRE(f);
 int k,len;size_t bytes;while((bytes=fread(&k,1,4,f))!=0){REQUIRE(bytes==4);
 REQUIRE(k>=0&&k<n&&!InterlockedExchange(seen9+k,1)&&fread(&len,4,1,f)==1&&len>=0&&len<200000000);
 Byte*data=malloc(len+1);REQUIRE(data&&fread(data,1,len,f)==len);t.src=data;t.end=data+len;
 Row*p=r+k;Byte b[289];memcpy(b,p->board,289);
 for(int w=0;w<225;w++)if(p->deadline[w]&&!p->child[w]){
 int z=pos[w],m=pos[p->move[w]];b[z]=8;b[m]=1;REQUIRE(t.src<t.end);
 proof_at[k*225+w]=t.src;int code=*t.src++,d=code&63;REQUIRE(d-p->ply-2<=12&&p->deadline[w]-p->ply-2<=12);p->result[w]=d;
 if(!code)stats[id][0]++;
 else{
 REQUIRE(d>=p->ply+2&&d<=p->deadline[w]&&d%2&&code<192);
 if(made(b,m,1)){REQUIRE(code==p->ply+2);stats[id][1]++;}
 else{REQUIRE(code>=64);t.used=0;t.mode=code>=128;int head=decode(&t,d-p->ply-2,1);
 inspect(&t,b,head,d-p->ply-2,1);stats[id][2]++;}
 }proof_len[k*225+w]=t.src-proof_at[k*225+w];b[z]=b[m]=0;
 }REQUIRE(t.src==t.end);InterlockedIncrement(&rowsdone);
 }REQUIRE(feof(f)&&!ferror(f));fclose(f);
 }stats[id][3]=t.nodes;stats[id][4]=t.defaults;stats[id][5]=t.implicit;free(t.a);return 0;
}
int main(int argc,char**argv){
 setbuf(stdout,NULL);version=115;readgame();proof_at=calloc(n*225,sizeof(Byte*));proof_len=calloc(n*225,4);REQUIRE(proof_at&&proof_len);HANDLE pool[20];
 for(int i=0;i<20;i++){pool[i]=(HANDLE)_beginthreadex(NULL,0,worker,(void*)(intptr_t)i,CREATE_SUSPENDED,NULL);REQUIRE(pool[i]);DWORD_PTR allow=0,system=0;if(GetProcessAffinityMask(GetCurrentProcess(),&allow,&system)&&(allow&((DWORD_PTR)1<<i)))SetThreadAffinityMask(pool[i],(DWORD_PTR)1<<i);REQUIRE(ResumeThread(pool[i])!=0xffffffff);}
 for(;;){DWORD val=WaitForMultipleObjects(20,pool,TRUE,30000);if(val==WAIT_OBJECT_0)break;REQUIRE(val==WAIT_TIMEOUT);printf("rows=%ld\n",rowsdone);}
 REQUIRE(rowsdone==n);long long totals[6]={0};for(int i=0;i<20;i++)for(int j=0;j<6;j++)totals[j]+=stats[i][j];
 int full=0;
 for(int ply=31;ply>0;ply-=2)for(int i=0;i<n;i++)if(r[i].ply==ply){
 Row*p=r+i;p->ok=1;for(int w=0;w<225;w++)if(p->deadline[w]){
 int d=p->result[w];if(p->child[w]){Row*q=r+ids[p->child[w]/8]-1;d=q->ok?q->bound:0;}
 REQUIRE(d<=p->deadline[w]);if(!d)p->ok=0;if(d>p->bound)p->bound=d;
 }full+=p->ok;}
 Row*root=r+ids[0]-1;
 printf("unproved=%lld terminal=%lld replayed=%lld white_nodes=%lld default_replays=%lld checked_forks=%lld full=%d root_ok=%d upper=%d\n",totals[0],totals[1],totals[2],totals[3],totals[4],totals[5],full,root->ok,root->ok?root->bound:0);
 REQUIRE(root->ok&&root->bound<=33&&full==n);
 LARGE_INTEGER freq,st,stop;QueryPerformanceFrequency(&freq);

 int maxlen=0;for(int k=0;k<n*225;k++)if(proof_len[k]>maxlen)maxlen=proof_len[k];
 Byte*buf=malloc(maxlen);REQUIRE(buf);char line[128];int batch=argc==2&&!strcmp(argv[1],"--all"),ix=0,raw=0,w=0,peak=0,over=0,count=0;long long ussum=0;
 if(!batch)puts("READY parent white, e.g. 11 l1. Optional third token 'tree' prints the verified certificate.");
 for(;;){int dump=0;
 if(batch){while(ix<n*225&&!proof_at[ix])ix++;if(ix==n*225)break;raw=r[ix/225].id;w=ix%225;ix++;}
 else {if(!fgets(line,sizeof line,stdin))break;char x,option[16]={0};int y;
 if(sscanf(line,"%d %c%d %15s",&raw,&x,&y,option)<3||raw<0||raw>=SIZE||!ids[raw]||x<'a'||x>'o'||y<1||y>15){puts("bad input");continue;}
 w=(y-1)*15+x-'a';dump=!strcmp(option,"tree");}
 QueryPerformanceCounter(&st);int k=ids[raw]-1,e=k*225+w;Row*p=r+k;
 if(!p->deadline[w]){puts("occupied");continue;}
 int m=p->move[w];if(p->child[w]){printf("black=%c%d next=%d transform=%d\n",'a'+m%15,1+m/15,p->child[w]/8,p->child[w]%8);continue;}
 int bytes=proof_len[e];REQUIRE(bytes>0&&bytes<=maxlen&&proof_at[e]);
 memcpy(buf,proof_at[e],bytes);int code=*buf,d=code&63;
 REQUIRE(d==p->result[w]&&d<=p->deadline[w]&&d<=p->ply+14);
 QueryPerformanceCounter(&stop);int us=(stop.QuadPart-st.QuadPart)*1000000/freq.QuadPart;ussum+=us;count++;if(us>peak)peak=us;over+=us>10000;
 if(!batch){printf("black=%c%d proof=%s remaining=%d total=%d bytes=%d lookup_us=%d\n",'a'+m%15,1+m/15,code>=128?"VCT":code>=64?"VCF":"five",d-p->ply-2,d,bytes,us);
 if(dump){for(int i=0;i<bytes;i++)printf("%02x",buf[i]);puts("");}}
 }
 printf("verified_index entries=%d peak_us=%d over10=%d total_us=%lld\n",count,peak,over,ussum);if(batch)REQUIRE(count==totals[1]+totals[2]);return 0;
}
