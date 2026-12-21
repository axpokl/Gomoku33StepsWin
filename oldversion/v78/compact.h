/* 0x38374847 stores one byte of run length before each edge.
   Only consecutive real white coordinates with identical responses may share a run. */
static void compact78(const char *dest){
 FILE *f=openfile(dest,"wb");int count=0;
 for(int i=0;i<MAXID;i++)count+=!!state[i];
 put32(f,0x38374847);put32(f,count);
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *v=state[i];put32(f,i);
  fputc(v->depth,f);fputc(v->limit,f);fputc(v->def,f);fputc(v->used,f);fputc(v->nt,f);
  for(int j=0;j<v->nt;j++){
   Bytes *p=v->pkt+j;fputc(p->mode,f);fputc(p->d,f);put32(f,p->n);
   CHECK(fwrite(p->p,1,p->n,f)==(size_t)p->n);
  }
  for(int j=0;j<v->used;j++){
   Answer a=v->edge[j];int span=1;
   while(j+span<v->used){
    Answer b=v->edge[j+span];
    if(b.w!=a.w+span||b.b!=a.b||b.limit!=a.limit||b.type!=a.type||b.ref!=a.ref||b.tr!=a.tr)break;
    span++;
   }
   j+=span-1;fputc(span,f);fputc(a.w,f);fputc(a.b,f);fputc(a.limit,f);fputc(a.type,f);fputc(a.tr,f);put32(f,a.ref);
  }
 }
 done(f);
}
