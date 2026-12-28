/* Negative tests change memory only.  No production file is overwritten. */
static int tests77(const char *name){
 Board b={0};Trace tr={0};
 if(!strcmp(name,"fork")){
  for(int i=0;i<4;i++)put(&b,0,31+i);
  CHECK(replay_win(&tr,&b,1,1,2));
  CHECK(!replay_win(&tr,&b,1,1,1));
  for(int i=0;i<4;i++)put(&b,1,60+i);
  CHECK(!replay_win(&tr,&b,1,1,2));
  puts("fork, insufficient depth and white counterwin checked");return 0;
 }
 load77(V77 ".proof");State77 *s=state[0];Answer *a=s->edge;
 if(!strcmp(name,"missing"))s->used--;
 else if(!strcmp(name,"duplicate"))a[1].w=a[0].w;
 else if(!strcmp(name,"occupied"))a->b=a->w;
 else if(!strcmp(name,"limit"))a->limit=3;
 else if(!strcmp(name,"rotation"))a->tr^=2;
 else if(!strcmp(name,"witness")){
  int found=0;
  for(int i=0;i<MAXID&&!found;i++)if(state[i]){
   for(int j=0;j<state[i]->nt;j++){
    Bytes *p=state[i]->pkt+j;
    if(p->n>1&&p->mode==0){p->n=1;p->p[0]=0;found=1;break;}
   }
  }
  if(!found)return 3;
 }else return 3;
 put(&b,0,112);inspect(0,b,1,33,0,"h8");verify_all();
 fprintf(stderr,"Unexpected acceptance: %s\n",name);return 3;
}
