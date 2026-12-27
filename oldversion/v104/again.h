#ifndef EXTRA104
#define EXTRA104
static int initial4;
static void remaining4(void){
 initial4=nums4;jobs4=realloc(jobs4,JOB4*sizeof(Trial));CHECK(jobs4);char line[8192],*v[24];FILE *f=openfile(D4 "second_pass.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==9);int i=atoi(v[0]),ply=atoi(v[1])+2;Board b=parse_board(v+6);const char *s=v[8];
  while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');while(isdigit(*s))s++;if(*s==' ')s++;
   Board y=b;put(&y,1,w);CHECK(free_at(&y,m)&&nums4<JOB4);jobs4[nums4++]=(Trial){y,i,w,0,m,ply,1,0,1};
  }
 }done(f);printf("second pass=%d\n",nums4-initial4);
}
#endif
