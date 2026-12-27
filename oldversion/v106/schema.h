#define F5 "map/v106/"
#define K5 14178
#define JOBS (K5*N)
typedef struct {int rep;U frame,old,limit,conflict;} Route;
static Route *route;
static void routes5(void){
 FILE *f=openfile(F5 "scratch_index.bin","rb");route=calloc(JOBS,sizeof(Route));
 CHECK(route&&fread(route,sizeof(Route),JOBS,f)==JOBS&&fgetc(f)==EOF);done(f);
}
typedef struct {int id,us,work,tree; U m,d,k,frame;} Hit;
static int append5(FILE *f,Hit a){CHECK(fwrite(&a,sizeof a,1,f)==1);return 1;}
static void logname5(char *buf,const char *tag,int worker,const char *type){sprintf(buf,F5 "%s_%02d.%s",tag,worker,type);}

