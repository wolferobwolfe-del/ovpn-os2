/* TEST ONLY: implements the OS/2 imports of the OpenVPN objects on Windows. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned short us; typedef unsigned int ui;
#define SYS __syscall
#define SHIM_IFT 111
#define API __stdcall
typedef struct { ui n; ui a[512]; } wset;
typedef struct { us n; int a[512]; } oset;
static HMODULE w; static FARPROC P(const char*n){ FARPROC p=GetProcAddress(w,n); if(!p){printf("no %s\n",n);exit(99);} return p; }
#define F(r,n,args) ((r (API*)args)P(n))
int SYS sock_init(void){ static char d[1024]; if(!getenv("SystemRoot")) SetEnvironmentVariableA("SystemRoot","C:\\Windows"); /* the port only passes on what OS/2 programs need */ w=LoadLibraryA("ws2_32.dll"); return F(int,"WSAStartup",(us,void*))(0x202,d); }
static int conn; int SYS sock_errno(void){ int e=F(int,"WSAGetLastError",(void))(); if(conn&&e==10035)return 10036; return F(int,"WSAGetLastError",(void))(); }
char* SYS sock_strerror(int e){ static char b[40]; sprintf(b,"socket error %d",e); return b; }
static void in(char*d,const void*s,int l){ memcpy(d,s,l>64?64:l); *(us*)d=((unsigned char*)s)[1]; }
static void out(void*s){ us f; if(s){ f=*(us*)s; ((unsigned char*)s)[0]=16; ((unsigned char*)s)[1]=(unsigned char)f; } }
/* ---- OS/2 socket numbers are the same in every process.  Kept in shared memory. ---- */
#define NS 2048
typedef struct { volatile long pid; int real; } ent;
static ent* tb(void){ static ent*t; if(!t){ HANDLE h=CreateFileMappingA((HANDLE)-1,0,PAGE_READWRITE,0,NS*sizeof(ent),"Local\\ovpn_os2_shim"); t=MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,0); } return t; }
static int nw(int real){ int i; if(real<0) return real; for(i=100;i<NS;i++) if(!InterlockedCompareExchange((long*)&tb()[i].pid,(long)GetCurrentProcessId(),0)){ tb()[i].real=real; return i; } return -1; }
static int take(int s,int closesrc){ HANDLE p,h=0; ent*e=tb()+s; if(!(p=OpenProcess(PROCESS_DUP_HANDLE,0,e->pid))) return -1; if(!DuplicateHandle(p,(HANDLE)e->real,GetCurrentProcess(),&h,0,0,DUPLICATE_SAME_ACCESS|(closesrc?DUPLICATE_CLOSE_SOURCE:0))) h=(HANDLE)-1; CloseHandle(p); return (int)h; }
static int V(int s){ if(s<100||s>=NS) return -1; if(tb()[s].pid==(long)GetCurrentProcessId()) return tb()[s].real; return -1; }
void SYS addsockettolist(int s){ int h; if(s<100||s>=NS||V(s)>=0) return; h=take(s,1); tb()[s].real=h; tb()[s].pid=GetCurrentProcessId(); }
int SYS removesocketfromlist(int s){ return 0; } /* the other process takes it with addsockettolist */
int SYS soclose(int s){ int r=V(s); if(r<0) return -1; tb()[s].pid=0; return F(int,"closesocket",(int))(r); }
/* AF_OS2 (1) sockets become TCP on 127.0.0.1 */
static struct { char n[108]; us port; } un[16]; static int nun;
static int uport(const char*n){ int i; for(i=nun-1;i>=0;i--) if(!strcmp(un[i%16].n,n)) return un[i%16].port; return 0; }
static void lo(char*b,int port){ memset(b,0,16); *(us*)b=2; *(us*)(b+2)=(us)((port<<8)|((port>>8)&255)); b[4]=127; b[7]=1; }
int SYS socket(int d,int t,int p){ return nw(F(int,"socket",(int,int,int))(d==1?2:d,t,p)); }
int SYS bind(int s,const void*a,int l){ char b[64]; int r,n=16; if(((char*)a)[1]==1){ lo(b,0); r=F(int,"bind",(int,void*,int))(V(s),b,16); F(int,"getsockname",(int,void*,int*))(V(s),b,&n); strcpy(un[nun%16].n,(char*)a+2); un[nun%16].port=(us)(((unsigned char)b[2]<<8)|(unsigned char)b[3]); nun++; return r; } in(b,a,l); return F(int,"bind",(int,void*,int))(V(s),b,l); }
int SYS connect(int s,const void*a,int l){ char b[64]; if(((char*)a)[1]==1){ lo(b,uport((char*)a+2)); return F(int,"connect",(int,void*,int))(V(s),b,16); } in(b,a,l); conn=1; return F(int,"connect",(int,void*,int))(V(s),b,l); }
int SYS accept(int s,void*a,int*l){ int r=F(int,"accept",(int,void*,int*))(V(s),a,l); if(r>=0)out(a); return nw(r); }
int SYS ioctl(int s,unsigned long c,char*p){ (void)c; return F(int,"ioctlsocket",(int,long,void*))(V(s),0x8004667E,p); }
static unsigned char me_mac[6]={2,0x4f,0x56,0,0,1};
int SYS os2_ioctl(int s,unsigned long c,char*p,int l){
 if((c&0xffff)==0x6e31){ char*q=p+2; memset(p,0,64); *(short*)p=3; *(ui*)q=0x0100007f; *(ui*)(q+14)=0x0200007f; *(short*)(q+18)=1; *(ui*)(q+28)=0x0100007f; return 0; } /* SIOSTATAT: 127.0.0.1, .2, .1 */
 if((c&0xffff)==0x6e30){ char*q=p+2; int e=119-0; (void)e; *(short*)p=2; *(short*)q=0; q+=SHIM_IFT; *(short*)q=1; memcpy(q+51,me_mac,6); return 0; } /* SIOSTATIF: lan0, lan1 = ours */
 return -1; }
int SYS listen(int s,int n){ return F(int,"listen",(int,int))(V(s),n); }
int SYS shutdown(int s,int h){ return F(int,"shutdown",(int,int))(V(s),h); }
int SYS getsockname(int s,void*a,int*l){ int r=F(int,"getsockname",(int,void*,int*))(V(s),a,l); if(!r)out(a); return r; }
int SYS getpeername(int s,void*a,int*l){ int r=F(int,"getpeername",(int,void*,int*))(V(s),a,l); if(!r)out(a); return r; }
int SYS getsockopt(int s,int l,int o,void*v,int*n){ return F(int,"getsockopt",(int,int,int,void*,int*))(V(s),l,o,v,n); }
int SYS setsockopt(int s,int l,int o,const void*v,int n){ return F(int,"setsockopt",(int,int,int,const void*,int))(V(s),l,o,v,n); }
int SYS recv(int s,void*b,ui n,int f){ return F(int,"recv",(int,void*,ui,int))(V(s),b,n,f); }
int SYS send(int s,const void*b,ui n,int f){ return F(int,"send",(int,const void*,ui,int))(V(s),b,n,f); }
int SYS recvfrom(int s,void*b,ui n,int f,void*a,int*l){ int r=F(int,"recvfrom",(int,void*,ui,int,void*,int*))(V(s),b,n,f,a,l); if(r>=0)out(a); return r; }
int SYS sendto(int s,const void*b,ui n,int f,const void*a,int l){ char c[64]; in(c,a,l); return F(int,"sendto",(int,const void*,ui,int,void*,int))(V(s),b,n,f,c,l); }
static wset* cv(wset*d,oset*s){ ui i; if(!s||!s->n) return 0; d->n=s->n; for(i=0;i<d->n;i++)d->a[i]=V(s->a[i]); return d; }
static void bk(oset*d,wset*s){ ui i,j; int o[512],n=0; if(!d)return; if(!s){d->n=0;return;} for(i=0;i<d->n;i++) for(j=0;j<s->n;j++) if(V(d->a[i])==(int)s->a[j]) { o[n++]=d->a[i]; break; } d->n=(us)n; for(i=0;i<(ui)n;i++) d->a[i]=o[i]; }
int SYS select(int n,oset*r,oset*wr,oset*x,void*tv){ int z=(conn=0); wset a,b,c,*pa=cv(&a,r),*pb=cv(&b,wr),*pc=cv(&c,x); int k=F(int,"select",(int,void*,void*,void*,void*))(n,pa,pb,pc,tv); bk(r,pa);bk(wr,pb);bk(x,pc); return k; }
int SYS __TCPFDIsSet(int s,oset*f){ ui i; for(i=0;i<f->n;i++) if(f->a[i]==s) return 1; return 0; }
unsigned long SYS inet_addr(const char*s){ return F(unsigned long,"inet_addr",(const char*))(s); }
char* SYS inet_ntoa(unsigned long a){ return F(char*,"inet_ntoa",(unsigned long))(a); }
int SYS gethostname(char*b,int n){ return F(int,"gethostname",(char*,int))(b,n); }
void* SYS getservbyname(const char*a,const char*b){ return F(void*,"getservbyname",(const char*,const char*))(a,b); }
/* hostent differs (shorts on Windows, ints on OS/2) */
void* SYS gethostbyname(const char*n){ static struct{char*nm;char**al;int t,l;char**ad;}h; struct{char*nm;char**al;short t,l;char**ad;}*p=F(void*,"gethostbyname",(const char*))(n); if(!p)return 0; h.nm=p->nm;h.al=p->al;h.t=p->t;h.l=p->l;h.ad=p->ad; return &h; }
int* SYS tcp_h_errno1(void){ static int e=1; return &e; }
us SYS htons(us v){ return (us)((v<<8)|(v>>8)); } us SYS ntohs(us v){ return htons(v); }
unsigned long SYS htonl(unsigned long v){ return (v<<24)|((v&0xff00)<<8)|((v>>8)&0xff00)|(v>>24); }
unsigned long SYS ntohl(unsigned long v){ return htonl(v); }
unsigned long SYS lswap(unsigned long v){ return htonl(v); } us SYS bswap(us v){ return htons(v); }
#define S0(n) unsigned long SYS n(void){ return 0; }
unsigned long SYS DosSleep(unsigned long ms){ Sleep(ms); return 0; }
unsigned long SYS DosTmrQueryTime(void*q){ QueryPerformanceCounter(q); return 0; }
unsigned long SYS DosQuerySysInfo(unsigned long a,unsigned long b,unsigned long*p,unsigned long n){ unsigned long i; for(i=0;i<=b-a&&i*4<n;i++)p[i]=a+i==11?20:a+i==12?45:GetTickCount(); return 0; }
unsigned long SYS DosGetInfoBlocks(void**t,void**p){ static unsigned long z[16]; *t=z;*p=z; return 0; }
/* ---- processes and DLLs ---- */
unsigned long SYS DosExecPgm(char*f,long n,unsigned long flags,char*args,char*env,unsigned long*rc,char*exe){ static char c[8192]; STARTUPINFOA si; PROCESS_INFORMATION pi; memset(&si,0,sizeof si); si.cb=sizeof si; si.dwFlags=STARTF_USESTDHANDLES; si.hStdInput=GetStdHandle((DWORD)-10); si.hStdOutput=GetStdHandle((DWORD)-11); si.hStdError=GetStdHandle((DWORD)-12); sprintf(c,"\"%s\" %s",args,args+strlen(args)+1); if(flags!=4) return 1; if(!CreateProcessA(exe,c,0,0,1,DETACHED_PROCESS,env,0,&si,&pi)) return 2; rc[0]=pi.dwProcessId; return 0; }
unsigned long SYS DosLoadModule(char*f,unsigned long n,char*name,unsigned long*h){ *h=(unsigned long)LoadLibraryA(name); if(!*h){ strncpy(f,name,n); return 126; } return 0; }
unsigned long SYS DosQueryProcAddr(unsigned long h,unsigned long o,char*n,void**f){ *f=(void*)GetProcAddress((HMODULE)h,n); return *f?0:127; }
unsigned long SYS DosFreeModule(unsigned long h){ return !FreeLibrary((HMODULE)h); }
unsigned long SYS DosWaitChild(){ return 0; }
unsigned long SYS DosSetPriority(){ return 0; }
unsigned long SYS DosAllocMem(void**p,unsigned long n,unsigned long f){ *p=VirtualAlloc(0,n,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE); return *p?0:8; }
unsigned long SYS DosFreeMem(void*p){ VirtualFree(p,0,MEM_RELEASE); return 0; }
unsigned long SYS DosCreateMutexSem(char*n,HANDLE*h,unsigned long a,unsigned long s){ *h=CreateMutexA(0,0,0); return 0; }
unsigned long SYS DosCloseMutexSem(HANDLE h){ CloseHandle(h); return 0; }
unsigned long SYS DosRequestMutexSem(HANDLE h,unsigned long t){ return WaitForSingleObject(h,t)?640:0; }
unsigned long SYS DosReleaseMutexSem(HANDLE h){ ReleaseMutex(h); return 0; }
unsigned long SYS DosWaitThread(unsigned long*t,unsigned long o){ return WaitForSingleObject((HANDLE)*t,0)?294:0; }

/* ---- OVPNET$ with a tiny TCP/IP stack behind it, when SHIM_TAP=my-ip,peer-ip is set.
 * It resolves the peer by ARP, sends it numbered packets, and reports what arrives.
 * SHIM_OLDDRV: no "get address" IOCTL, like the 2006 driver. ---- */
typedef unsigned char ub; static ub ip_me[4],ip_peer[4],mac_peer[6]; static int resolved,sent,recvd,bad,arpq; static HANDLE cancel; static ub reply[60]; static volatile int have_reply;
static void quad(const char*s,ub*o){ int a[4]; sscanf(s,"%d.%d.%d.%d",a,a+1,a+2,a+3); o[0]=(ub)a[0];o[1]=(ub)a[1];o[2]=(ub)a[2];o[3]=(ub)a[3]; }
unsigned long SYS DosOpen(char*n,unsigned long*h,unsigned long*act){ char*e=getenv("SHIM_TAP"); if(!e||strcmp(n,"OVPNET$")) return 110; quad(e,ip_me); quad(strchr(e,',')+1,ip_peer); me_mac[5]=ip_me[3]; cancel=CreateEventA(0,1,0,0); *h=77; return 0; }
unsigned long SYS DosDevIOCtl(unsigned long h,unsigned long cat,unsigned long fn,void*p,unsigned long pl,unsigned long*pn,void*d,unsigned long dl,unsigned long*dn){ if(cat!=0x88) return 1; if(fn==0x14) return 0; if(fn==0x5c){ SetEvent(cancel); return 0; } if(fn==0x60&&!getenv("SHIM_OLDDRV")){ memcpy(d,me_mac,6); return 0; } return 31; }
unsigned long SYS DosRead(unsigned long h,ub*b,unsigned long n,unsigned long*got){ int i; *got=0; if(((unsigned long)b&4095)||n>4096) printf("SHIM: BAD read buffer\n");
 for(i=0;i<25;i++){ if(!WaitForSingleObject(cancel,10)) return 0; if(have_reply) break; }
 if(have_reply){ memcpy(b,reply,60); have_reply=0; *got=60; return 0; }
 memset(b,0,1514); memcpy(b+6,me_mac,6);
 if(!resolved){ memset(b,255,6); b[12]=8;b[13]=6; memcpy(b+14,"\0\1\10\0\6\4\0\1",8); memcpy(b+22,me_mac,6); memcpy(b+28,ip_me,4); if(++arpq%3==0) memcpy(b+38,ip_me,4); else memcpy(b+38,ip_peer,4); *got=60; return 0; }
 memcpy(b,mac_peer,6); b[12]=8; { int len=20+(sent*97)%1481; b[14]=0x45; b[16]=(ub)(len>>8); b[17]=(ub)len; b[22]=64; b[23]=253; memcpy(b+26,ip_me,4); memcpy(b+30,ip_peer,4); for(i=20;i<len;i++) b[14+i]=(ub)(i*7+len); *got=len+14<60?60:len+14; sent++; } return 0; }
unsigned long SYS DosWrite(unsigned long h,ub*b,unsigned long n,unsigned long*put){ int len,i; *put=n; if((unsigned long)b&4095) printf("SHIM: BAD write buffer\n");
 if(b[12]==8&&b[13]==6){ if(b[21]==2&&!memcmp(b+38,ip_me,4)){ if(!memcmp(b+28,ip_me,4)) printf("SHIM: BAD arp reply for my own address\n"); memcpy(mac_peer,b+22,6); if(!resolved) printf("SHIM: ARP resolved peer to %02x:%02x:%02x:%02x:%02x:%02x\n",b[22],b[23],b[24],b[25],b[26],b[27]); resolved=1; }
  if(b[21]==1&&!memcmp(b+38,ip_me,4)&&memcmp(b+28,ip_me,4)&&!have_reply){ memcpy(reply,b,60); memcpy(reply,b+6,6); memcpy(reply+6,me_mac,6); reply[21]=2; memcpy(reply+22,me_mac,6); memcpy(reply+28,ip_me,4); memcpy(reply+32,b+22,10); have_reply=1; } return 0; }
 if(b[12]!=8||b[13]||(memcmp(b,me_mac,6)&&b[0]!=255)) { bad++; printf("SHIM: BAD frame\n"); return 0; }
 len=(b[16]<<8)|b[17]; if((int)n<len+14||memcmp(b+30,ip_me,4)||memcmp(b+26,ip_peer,4)) bad++; for(i=20;i<len;i++) if(b[14+i]!=(ub)(i*7+len)){ bad++; break; }
 if(++recvd%10==0){ printf("SHIM: %d packets from peer, %d bad\n",recvd,bad); fflush(stdout); } return 0; }
unsigned long SYS DosClose(unsigned long h){ printf("SHIM: closed, sent %d received %d bad %d\n",sent,recvd,bad); fflush(stdout); return 0; }
