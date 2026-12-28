// Tiny fixtures. Run one per process. Invalid inputs must exit with code 2.
#define main check_archive
#include "verify.cpp"
#undef main
int main(int argc,char**argv){
 check(argc==2);init();int k=atoi(argv[1]);
 U b[N]={};for(int i=1;i<=4;i++)b[i]=1;
 U proof[]={0,0,0,0};int len=1,depth=2;
 if(k==1)b[0]=8;                    // only one winning end, defense missing
 if(k==2)for(int j=15;j<19;j++)b[j]=8; // white can win first
 if(k==3)depth=0;
 if(k==4)len=0;
 if(k==5){b[4]=0;depth=4;proof[0]=1;proof[1]=255;proof[2]=0;len=4;} // occupied default
 if(k==6){b[4]=0;depth=4;} // no proof for response at 4
 if(k==7){b[0]=8;b[5]=1;} // game already over
 Reader r{};r.three=true;r.end=proof+len;
 int d=r.replay(b,proof,depth,true);printf("ok %d\n",d);return 0;
}
