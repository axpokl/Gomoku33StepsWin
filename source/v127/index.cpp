#include "positions.hpp"
#include <bitset>
#include "../game/defaults127.hpp"
using Mask127=bitset<225>;
Mask127 readBits(ifstream&in){
 Mask127 b;for(int j=0;j<225;j+=8){
  int x=in.get();require(x>=0&&(j<224||x<2));b|=Mask127(x)<<j;
 }
 return b;
}
int getId(ifstream&in){int id;require(in.read((char*)&id,4));return id;}
int main(){
 loadPositions();string dir="map/v127/";
 vector<Mask127> picked(all.size()),hide(all.size());
 vector<bool> touched(all.size());
 int ct[3]{},uncovered=0,existing=0;char h[8];
 for(int t=0;t<3;t++){
  string name=t==0?"routes":t==1?"long":"mix";
  ifstream f(dir+name+".dat",ios::binary);
  require(f.read(h,8)&&!memcmp(h,t==0?"G33PASS1":t==1?"G33LONG1":"G33MIX01",8));
  if(!t)require(getId(f)==int(all.size()));
  fill(touched.begin(),touched.end(),false);
  while(f.peek()!=EOF){
   int id=getId(f),i=seen.at(id),n=f.get();
   require(i>=0&&!touched[i]&&n>=0&&n<=225);touched[i]=true;
   auto page=book.page(id);
   for(int j=0;j<n;j++){
    int x=f.get(),m=f.get(),lim=f.get();Mask127 mask;
    if(t==0){require(lim>=1&&lim<=3);lim=m;m=x;mask=readBits(f);}
    else{
     require(x>=0&&x<225);mask.set(x);
     if(t==1){require(m>=0&&m<225&&page.cap[m]>=lim&&f.get()>=0);m=page.move[m];}
    }
    require(m>=0&&m<225&&!all[i].b[m]&&lim>=all[i].ply+2&&lim%2&&lim<=all[i].upper);
    require(mask.any()&&!mask[m]&&(picked[i]&mask).none());
    for(int w=0;w<225;w++)if(mask[w])require(page.cap[w]>=lim);
    picked[i]|=mask;ct[t]+=mask.count();
   }
  }
  if(!t)require(count(touched.begin(),touched.end(),true)==int(all.size()));
 }
 ifstream ui(dir+"ui.dat",ios::binary);
 fill(touched.begin(),touched.end(),false);
 for(int k=0;k<all.size();k++){
  int id=getId(ui),i=seen.at(id);require(i>=0&&!touched[i]);touched[i]=true;
  hide[i]=readBits(ui);require((hide[i]&~picked[i]).none());existing+=hide[i].count();
 }
 require(ui.peek()==EOF);
 ifstream missing(dir+"remaining.csv");string row;require(getline(missing,row));
 fill(touched.begin(),touched.end(),false);
 while(getline(missing,row)){
  auto a=split(row);require(a.size()==3);
  int i=seen.at(stoi(a[0]));require(i>=0&&!touched[i]&&stoi(a[1])==all[i].ply+1);touched[i]=true;
  string points;
  for(int x=0;x<225;x++)if(!all[i].b[x]&&!picked[i][x]){points+=pt(x);uncovered++;}
  require(!points.empty()&&points==a[2]);
 }
 require(ct[0]+ct[1]+ct[2]+uncovered==109406886);
 vector<Byte> raw;int prev=-1;
 for(int id=0;id<seen.size();id++)if(seen[id]>=0){
  int i=seen[id],delta=id-prev;prev=id;
  while(delta>=128){raw.push_back((delta&127)|128);delta>>=7;}raw.push_back(delta);
  Mask127 main;
  for(int w=0;w<225;w++)if(!all[i].b[w]&&!hide[i][w])main.set(w);
  if(main.count()<29){
   raw.push_back(main.count());for(int x=0;x<225;x++)if(main[x])raw.push_back(x);
  }else{
   raw.push_back(255);
   for(int x=0;x<225;x+=8)raw.push_back(((main>>x)&Mask127(255)).to_ulong());
  }
 }
 vector<Byte> zip(raw.size()+4096);SIZE_T len;COMPRESSOR_HANDLE enc;
 require(CreateCompressor(5,nullptr,&enc));DWORD block=32<<20;
 require(SetCompressorInformation(enc,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&block,4));
 require(Compress(enc,raw.data(),raw.size(),zip.data(),zip.size(),&len));CloseCompressor(enc);
 unsigned words[]={defaults127::digest(book.data),unsigned(raw.size()),defaults127::digest(raw)};
 ofstream out(dir+"view.g33f",ios::binary);out.write("G33VIEW1",8);out.write((char*)words,12);out.write((char*)zip.data(),len);out.close();require(out.good());
 defaults127::view.load();require(defaults127::view.ready);
 for(int i=0;i<all.size();i++)for(int x=0;x<225;x++)if(!all[i].b[x])
  require(defaults127::view.covered(all[i].id,x)==hide[i][x]);
 // Project all 35 stored white-four pages into all 224 actual openings.
 ofstream white4(dir+"white4.csv");
 white4<<"white2,black3,page,orientation,same,changed_only,ordinary,ordinary_white4,changed_white4\n";
 auto root=book.page(0);
 for(int w=0;w<225;w++)if(w!=112){
  int m=root.move[w],l=root.link[w],id=l/8,i=seen.at(id);require(l&&i>0&&all[i].ply==3);
  int same=0,diff=0,other=0;string pts,diffs;
  for(int y=0;y<225;y++)if(!all[i].b[y]){
   int z=transform(l%8,y);require(z!=112&&z!=m&&z!=w);
   if(hide[i][y])same++;
   else if(picked[i][y]){diffs+=pt(z);diff++;}
   else{pts+=pt(z);other++;}
  }
  require(same+diff+other==222);
  white4<<pt(w)<<","<<pt(m)<<","<<id<<","<<l%8<<","<<same<<","<<diff<<","<<other<<","<<pts<<","<<diffs<<"\n";
 }
 require(white4.good());
 printf("quick=%d virtual=%d mixed=%d remaining=%d same_move=%d different_only=%d view_bytes=%zu verified=109406886\n",ct[0],ct[1],ct[2],uncovered,existing,109406886-existing-uncovered,len+20);
}
