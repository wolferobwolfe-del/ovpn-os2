/* TEST ONLY: implements the OS/2 imports of the OpenVPN objects on Windows. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned short us; typedef unsigned int ui;
#define SYS __syscall
#define API __stdcall
typedef struct { ui n; ui a[512]; } wset;
typedef struct { us n; int a[512]; } oset;
static HMODULE w; static FARPROC P(const char*n){ FARPROC p=GetProcAddress(w,n); if(!p){printf("no %s\n",n);exit(99);} return p; }
#define F(r,n,args) ((r (API*)args)P(n))
int SYS sock_init(void){ static char d[1024]; w=LoadLibraryA("ws2_32.dll"); return F(int,"WSAStartup",(us,void*))(0x202,d); }
static int conn; int SYS sock_errno(void){ int e=F(int,"WSAGetLastError",(void))(); if(conn&&e==10035)return 10036; return F(int,"WSAGetLastError",(void))(); }
char* SYS sock_strerror(int e){ static char b[40]; sprintf(b,"socket error %d",e); return b; }
static void in(char*d,const void*s,int l){ memcpy(d,s,l>64?64:l); *(us*)d=((unsigned char*)s)[1]; }
static void out(void*s){ us f; if(s){ f=*(us*)s; ((unsigned char*)s)[0]=16; ((unsigned char*)s)[1]=(unsigned char)f; } }
int SYS socket(int d,int t,int p){ return F(int,"socket",(int,int,int))(d,t,p); }
int SYS bind(int s,const void*a,int l){ char b[64]; in(b,a,l); return F(int,"bind",(int,void*,int))(s,b,l); }
int SYS connect(int s,const void*a,int l){ char b[64]; in(b,a,l); conn=1; return F(int,"connect",(int,void*,int))(s,b,l); }
int SYS listen(int s,int n){ return F(int,"listen",(int,int))(s,n); }
int SYS accept(int s,void*a,int*l){ int r=F(int,"accept",(int,void*,int*))(s,a,l); if(r>=0)out(a); return r; }
int SYS shutdown(int s,int h){ return F(int,"shutdown",(int,int))(s,h); }
int SYS soclose(int s){ return F(int,"closesocket",(int))(s); }
int SYS getsockname(int s,void*a,int*l){ int r=F(int,"getsockname",(int,void*,int*))(s,a,l); if(!r)out(a); return r; }
int SYS getpeername(int s,void*a,int*l){ int r=F(int,"getpeername",(int,void*,int*))(s,a,l); if(!r)out(a); return r; }
int SYS getsockopt(int s,int l,int o,void*v,int*n){ return F(int,"getsockopt",(int,int,int,void*,int*))(s,l,o,v,n); }
int SYS setsockopt(int s,int l,int o,const void*v,int n){ return F(int,"setsockopt",(int,int,int,const void*,int))(s,l,o,v,n); }
int SYS recv(int s,void*b,ui n,int f){ return F(int,"recv",(int,void*,ui,int))(s,b,n,f); }
int SYS send(int s,const void*b,ui n,int f){ return F(int,"send",(int,const void*,ui,int))(s,b,n,f); }
int SYS recvfrom(int s,void*b,ui n,int f,void*a,int*l){ int r=F(int,"recvfrom",(int,void*,ui,int,void*,int*))(s,b,n,f,a,l); if(r>=0)out(a); return r; }
int SYS sendto(int s,const void*b,ui n,int f,const void*a,int l){ char c[64]; in(c,a,l); return F(int,"sendto",(int,const void*,ui,int,void*,int))(s,b,n,f,c,l); }
int SYS ioctl(int s,unsigned long c,char*p){ (void)c; return F(int,"ioctlsocket",(int,long,void*))(s,0x8004667E,p); }
int SYS os2_ioctl(int s,unsigned long c,char*p,int l){ return -1; }
static wset* cv(wset*d,oset*s){ ui i; if(!s||!s->n) return 0; d->n=s->n; for(i=0;i<d->n;i++)d->a[i]=s->a[i]; return d; }
static void bk(oset*d,wset*s){ ui i; if(!d)return; if(!s){d->n=0;return;} d->n=(us)s->n; for(i=0;i<s->n;i++)d->a[i]=s->a[i]; }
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
unsigned long SYS DosOpen(){ return 110; }
S0(DosRead) S0(DosWrite) S0(DosClose) S0(DosDevIOCtl) S0(DosAllocMem) S0(DosFreeMem) S0(DosCreateMutexSem) S0(DosCloseMutexSem) S0(DosRequestMutexSem) S0(DosReleaseMutexSem) S0(DosSetPriority) S0(DosWaitThread) S0(DosWaitChild)
