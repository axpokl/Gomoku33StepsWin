// Reorder fields for the ZIP compressor. Move codes and strategy stay unchanged.
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <array>
#include <fstream>
#include <iterator>
#include <string>
using namespace std;
using B=unsigned char;
using Buffer=vector<B>;
#define OK(v) do{if(!(v)){fprintf(stderr,"bad layout at line %d\n",__LINE__);exit(2);}}while(0)
struct Tape{
 Buffer b;size_t at=0;
 void add(int v,int len=1){for(int i=0;i<len;i++){b.push_back(v&255);v>>=8;}}
 int get(int len=1){OK(b.size()-at>=(size_t)len);int v=0;for(int i=0;i<len;i++)v|=b[at++]<<(i*8);return v;}
 void append(const Buffer&x){b.insert(b.end(),x.begin(),x.end());}
};
constexpr int F=16;
Buffer rearrange(const Buffer&data,bool encode){
 Tape row,out;array<Tape,F> c;
 if(encode)row.b=data;
 else{
  Tape src{data};OK(src.get(3)==0x39434c);
  for(int j=0;j<F;j++){
   int n=src.get(3);OK(src.at+n<=data.size());
   c[j].b.assign(data.begin()+src.at,data.begin()+src.at+n);src.at+=n;
  }OK(src.at==data.size());
 }
 auto field=[&](int j,int len=1,int delta=0){
  int v=delta;for(int i=0;i<len;i++){
   int x=encode?row.get():c[j+i].get();
   if(encode){c[j+i].add((x-(delta>>(8*i)))&255);out.add(x);}
   else out.add((x+(delta>>(8*i)))&255);
   if(i==0)v=0;
   v|=int(out.b.back())<<(8*i);
  }return v;
 };
 OK(field(0,3)==0x41474d);field(0);int n=field(0,3);OK(n>0&&n<690000);
 int id=0,prior=0;
 for(int i=0;i<n;i++){
  id=field(0,3,id);field(3);field(4);int d=field(5),links=field(6);
  while(links--){field(7);prior=field(8,3,prior);}
  int length=field(11,2);OK(length>=2&&length<=2048);field(13,1,d);field(14);
  for(int k=2;k<length;k++)field(15);
 }
 if(encode){
  OK(row.at==data.size()&&out.b==data);Tape dest;dest.add(0x39434c,3);
  for(auto&x:c){OK(x.b.size()<16777216);dest.add(int(x.b.size()),3);dest.append(x.b);}
  return dest.b;
 }
 for(auto&x:c)OK(x.at==x.b.size());
 return out.b;
}
int main(int argc,char**argv){
 OK(argc==4);string op=argv[1];OK(op=="pack"||op=="unpack");
 ifstream input(argv[2],ios::binary);OK(input);
 Buffer data(istreambuf_iterator<char>(input),{});auto result=rearrange(data,op=="pack");
 if(op=="pack")OK(rearrange(result,false)==data);
 ofstream file(argv[3],ios::binary);OK(file);file.write((char*)result.data(),result.size());file.close();OK(file);
 return 0;
}
