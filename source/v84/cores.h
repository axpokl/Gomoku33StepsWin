/* Win32 hybrid CPU selection for the local Rapfi children only.
   Do not override job masks, touch other processes, or assume CPU numbering. */
#ifndef GOMOKU_PERFORMANCE_CORES
#define GOMOKU_PERFORMANCE_CORES
typedef BOOL (WINAPI *CpuInfo84)(PVOID,ULONG,PULONG,HANDLE,ULONG);
static DWORD_PTR preferred84(HANDLE child){
 CpuInfo84 fn=(CpuInfo84)(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetSystemCpuSetInformation");
 DWORD_PTR allowed=0,system=0,keep=0;ULONG size=0;int high=-1,low=256;
 if(!fn||!GetProcessAffinityMask(child,&allowed,&system))return 0;
 fn(NULL,0,&size,child,0);if(!size||size>16*1024*1024)return 0;
 unsigned char *buf=(unsigned char*)malloc(size);if(!buf)return 0;
 if(!fn(buf,size,&size,child,0)){free(buf);return 0;}
 for(ULONG k=0;k<size;){
  DWORD len,type;
  if(size-k<8){keep=0;break;}
  memcpy(&len,buf+k,4);memcpy(&type,buf+k+4,4);
  if(len<8||len>size-k){keep=0;break;}
  if(type==0){
   if(len<20){keep=0;break;}
   WORD groupId;memcpy(&groupId,buf+k+12,2);
   unsigned idx=buf[k+14],quality=buf[k+18],flags=buf[k+19];
   if(groupId||idx>=8*sizeof(DWORD_PTR)){keep=0;break;}
   DWORD_PTR bit=(DWORD_PTR)1<<idx;
   if((bit&allowed)&&(!(flags&2)||(flags&4))){
    if((int)quality<low)low=(int)quality;
    if((int)quality>high){high=(int)quality;keep=0;}
    if((int)quality==high)keep|=bit;
   }
  }
  k+=len;
 }
 free(buf);return high>low?keep:0;
}
static void prefer_rapfi84(HANDLE child,int worker,int workers){
 const char *env=getenv("GOMOKU_CPU");
 if(env&&!strcmp(env,"system"))return;
 DWORD_PTR fast=preferred84(child),all=0,sys=0;
 if(!fast||!GetProcessAffinityMask(child,&all,&sys)){
  if(!worker)puts("CPU: system scheduling (uniform, restricted or unsupported topology)");
  return;
 }
 int p=__builtin_popcountll(fast),n=__builtin_popcountll(all);
 int count=(workers<=p||(env&&!strcmp(env,"performance")))?workers:(workers*p+n-1)/n;
 if(!worker)printf("CPU: performance mask 0x%llx (%d/%d logical CPUs), workers on performance cores %d/%d\n",(unsigned long long)fast,p,n,count,workers);
 DWORD_PTR use=worker<count?fast:(all&~fast);
 if(!use||!SetProcessAffinityMask(child,use)||!GetProcessAffinityMask(child,&all,&sys)||all!=use)
  printf("CPU: affinity not applied to worker %d, error %lu\n",worker,GetLastError());
}
#endif
