// Use the tight bounds from shorten.cpp. Use a common value and point exceptions per field.
#define main checker_main
#include "../v121/verify.cpp"
#undef main
int main(){
 init();load();FILE*in=fopen("short.bin","rb"),*out=fopen("game.book","wb");check(in&&out);
 check(fwrite("G33PLAY2",1,8,out)==8);
 vector<U> buf;
 for(auto&p:policy){
  U cap[N];check(fread(cap,1,N,in)==N);int freq[34]={};
  for(int j=0;j<N;j++){
   check((cap[j]!=0)==(p.cap[j]!=0)&&cap[j]<=p.cap[j]);
   if(cap[j])check(cap[j]%2&&cap[j]>=p.ply+2);
   freq[cap[j]]++;
  }
  int base=max_element(freq,freq+34)-freq;
  buf.clear();buf.push_back(p.def);buf.push_back(base);
  auto pairs=[&](auto*a,int def,int bytes){
   int n=buf.size();buf.push_back(0);
   for(int w=0;w<N;w++)if(a[w]!=def){
    ++buf[n];buf.push_back(w);
    for(int k=0;k<bytes;k++)buf.push_back((a[w]>>(k*8))&255);
   }
  };
  pairs(p.move,p.def,1);pairs(cap,base,1);pairs(p.child,0,4);
  unsigned size=buf.size();
  check(fwrite(&p.id,4,1,out)&&fwrite(&size,4,1,out)&&fwrite(buf.data(),1,size,out)==size);
 }
 check(fgetc(in)==EOF);printf("parents=%zu bytes=%ld\n",policy.size(),ftell(out));check(!fclose(out));fclose(in);
}
