#ifndef MAXB4
#define LIBCOVER
#include "../v104/cover.c"
#endif
#define D7 "map/v107/extended/"
static void tasks7(void){
 setbuf(stdout,NULL);timeBeginPeriod(1);init();init_lines();
 FILE *f=openfile(D7 "tasks.csv","rb");char row[1024],*v[16];jobs4=calloc(JOB4,sizeof(Trial));CHECK(jobs4&&fgets(row,sizeof row,f));
 while(fgets(row,sizeof row,f)){row[strcspn(row,"\r\n")]=0;CHECK(fields76(row,v)==6&&nums4<JOB4);
 Trial *a=jobs4+nums4++;a->weight=atoi(v[0]);a->ply=atoi(v[1]);a->old=point(v[2]);a->b=parse_board(v+3);a->refs=atoi(v[5]);CHECK(stones(a->b)==a->ply-1&&free_at(&a->b,a->old));}
 done(f);
}

