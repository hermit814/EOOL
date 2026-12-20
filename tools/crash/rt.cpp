// Minimal freestanding runtime and cPlatform for the 32-bit Crash/GOOL tests (no libc needed)
#include "types.h"
#include "crash/cPlatform.h"
typedef unsigned int size_t_;
extern "C" {
void* memcpy(void* d, const void* s, unsigned int n){U8*a=(U8*)d;const U8*b=(const U8*)s;while(n--)*a++=*b++;return d;}
void* memset(void* d, int v, unsigned int n){U8*a=(U8*)d;while(n--)*a++=(U8)v;return d;}
void* memmove(void* d, const void* s, unsigned int n){U8*a=(U8*)d;const U8*b=(const U8*)s;if(a<b){while(n--)*a++=*b++;}else{a+=n;b+=n;while(n--)*--a=*--b;}return d;}
int sys_write(int fd,const void*b,int n){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(4),"b"(fd),"c"(b),"d"(n):"memory");return r;}
void sys_exit(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c));for(;;);}
unsigned long long __udivdi3(unsigned long long a, unsigned long long b);
}
static U8 heap[64<<20] __attribute__((aligned(32)));
static U32 heapTop;
int rt_strlen(const char*s){int n=0;while(s[n])n++;return n;}
void rt_puts(const char*s){sys_write(1,s,rt_strlen(s));}
void rt_hex(U32 v){char b[11];b[0]='0';b[1]='x';for(int i=0;i<8;i++){U32 d=(v>>(28-4*i))&15;b[2+i]=d<10?'0'+d:'a'+d-10;}b[10]=0;rt_puts(b);}
void rt_dec(S32 v){char b[16];int n=0;U32 u=v<0?-v:v;do{b[n++]='0'+u%10;u/=10;}while(u);if(v<0)b[n++]='-';char o[16];for(int i=0;i<n;i++)o[i]=b[n-1-i];o[n]=0;rt_puts(o);}
void* cPlatformAlloc(U32 size, U32 align){if(align<4)align=4;heapTop=(heapTop+align-1)&~(align-1);void*p=heap+heapTop;heapTop+=size;if(heapTop>sizeof(heap)){rt_puts("OOM\n");sys_exit(3);}memset(p,0,size);return p;}
void cPlatformFree(void*){}
S32 cPlatformFileOpen(const char*, cFile*){return 0;}
S32 cPlatformFileRead(cFile*, U32, U32, void*){return 0;}
void cPlatformFileClose(cFile*){}
void cPlatformLog(const char* m){rt_puts(m);rt_puts("\n");}
void cPlatformLogHex(const char* m, U32 v){rt_puts(m);rt_puts(" ");rt_hex(v);rt_puts("\n");}
void cPlatformMemSet(void* d, S32 v, U32 n){memset(d,v,n);}
void cPlatformMemCopy(void* d, const void* s, U32 n){memcpy(d,s,n);}
extern "C" void __cxa_pure_virtual(){}
