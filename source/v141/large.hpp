
void save141(ofstream&out,int id,const vector<Proposal>&v){
 int n=-int(v.size());require(n<0);out.write((char*)&id,4);out.write((char*)&n,4);
 const Board* b=nullptr;
 for(auto&e:v){
  if(!b||*b!=e.b){out.put(char(255));out.write((char*)e.b.data(),225);b=&e.b;}
  out.put(char(e.w));out.put(char(e.m));out.put(char(e.cap));out.put(char(e.d+64*e.inner));
 }
 require(out);
}
bool get141(ifstream&in,int&id,vector<Proposal>&v){
 if(in.peek()==EOF)return false;int n;require(in.read((char*)&id,4)&&in.read((char*)&n,4)&&n);
 v.resize(abs(n));if(n>0){require(in.read((char*)v.data(),sizeof(Proposal)*n));return true;}
 Board b{};
 for(auto&e:v){
  int w=in.get();if(w==255){require(in.read((char*)b.data(),225));w=in.get();}
  int m=in.get(),c=in.get(),d=in.get();require(in&&w<225&&m<225&&c<=33&&d<100);
  e={b,w,m,c,d%64,d>=64};
 }
 return true;
}
