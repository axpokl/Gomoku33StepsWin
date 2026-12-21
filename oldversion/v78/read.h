static int u8(FILE *f){int x=fgetc(f);CHECK(x!=EOF);return x;}
static int read32(FILE *f){
 unsigned v=0;for(int k=0;k<4;k++)v|=(unsigned)u8(f)<<(k*8);CHECK(v<=INT_MAX);return (int)v;
}
static int load77(const char *file77){
 FILE *f=openfile(file77,"rb");int tag=read32(f);CHECK(tag==MAGIC||tag==0x38374847);int count=read32(f);CHECK(count>0&&count<=MAXID);
 for(int k=0;k<count;k++){
  int i=read32(f);CHECK(i<MAXID&&!state[i]);State77 *s=state[i]=calloc(1,sizeof *s);CHECK(s);
  s->depth=u8(f);s->limit=u8(f);s->def=u8(f);s->used=u8(f);s->nt=u8(f);
  CHECK((s->depth&1)&&s->depth+2<=s->limit&&s->limit<=33&&(s->limit&1));
  CHECK(s->used==N-s->depth&&s->nt<=s->used&&(s->def<N||s->def==NONE));
  s->edge=calloc(s->used,sizeof *s->edge);s->pkt=calloc(N,sizeof *s->pkt);CHECK(s->edge&&s->pkt);
  for(int j=0;j<s->nt;j++){
   Bytes *p=s->pkt+j;p->mode=u8(f);p->d=u8(f);p->n=read32(f);
   CHECK(p->mode<=1&&p->d<=s->limit&&(p->d&1)&&p->d>=s->depth+4&&p->n>0&&p->n<(1<<26));
   p->p=malloc(p->n);CHECK(p->p&&fread(p->p,1,p->n,f)==(size_t)p->n);
  }
  for(int j=0;j<s->used;j++){
   int span=tag==MAGIC?1:u8(f);CHECK(span>=1&&j+span<=s->used);
   Answer *a=s->edge+j;a->w=u8(f);a->b=u8(f);a->limit=u8(f);a->type=u8(f);a->tr=u8(f);a->ref=read32(f);
   CHECK(a->w<N&&(a->b<N||a->type==LOST)&&a->limit<=s->limit&&a->limit>=s->depth+2&&(a->limit&1));
   CHECK(a->type<=LOST&&a->tr<8&&(!a->tr||a->type==CHILD));
   if(a->type==CHILD)CHECK(a->ref<MAXID);
   else if(a->type==CERT)CHECK(a->ref<s->nt);
   else CHECK(!a->ref);
   CHECK(a->w+span<=N);
   for(int h=1;h<span;h++){a[h]=*a;a[h].w+=h;}
   j+=span-1;
  }
 }
 CHECK(fgetc(f)==EOF&&state[0]);done(f);return count;
}
