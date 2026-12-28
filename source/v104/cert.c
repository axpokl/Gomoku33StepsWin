#include "candidates.h"
int main(void){
 prime4();candidates4();
 FILE *f=openfile(D4 "scratch_choices.bin","wb");
 CHECK(fwrite(direct4,sizeof(Answer),nums4,f)==nums4&&fwrite(tailfile4,4,nums4,f)==nums4&&fwrite(one4,4,nums4,f)==nums4&&fwrite(&top4,4,1,f)==1&&fwrite(src4,sizeof(Source4),top4+1,f)==top4+1);
 for(int j=1;j<=top4;j++)CHECK(fwrite(&raw4[j],sizeof(Vertex),1,f)==1&&fwrite(raw4[j].to,4,N,f)==N);
 done(f);return 0;
}
