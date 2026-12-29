#pragma once
// Coordinates in the physical H8 frame, independent of the loader's page orientations.
namespace sym124 {
struct Pair {int page; const char *path,*high,*low,*move;int cap,child;};
constexpr Pair samples[]{
 {607,"H8 H5 G9 H12 I9","G10","I10","H10",19,2101490},
 {130133,"H8 H4 G9 H1 I9 H5 H7","E10","K10","H3",21,2115110},
 {130133,"H8 H4 G9 H1 I9 H5 H7","G8","I8","H3",21,2115111},
 {131086,"H8 E5 I9 G7 I8 C3 H9","I6","F9","D4",21,2115158},
 {131086,"H8 E5 I9 G7 I8 C3 H9","K9","I11","D4",21,1645204},
 {131086,"H8 E5 I9 G7 I8 C3 H9","K10","J11","D4",19,1652439}
};
inline unsigned signature(const Page&p){
 unsigned sum=2166136261u;
 for(int z=0;z<225;++z)for(unsigned value:{unsigned(p.move[z]),unsigned(p.link[z]),unsigned(p.cap[z])})sum=(sum^value)*16777619u;
 return sum;
}
}
