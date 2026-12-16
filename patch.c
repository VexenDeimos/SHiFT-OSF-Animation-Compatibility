/* Independent, version-locked runtime compatibility shim. No upstream code bundled. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64; typedef long long i64; typedef void *handle; typedef unsigned short wchar;
#define API __declspec(dllimport)
#define EX __declspec(dllexport)
#define NULL ((void*)0)
#define RUNTIME 0x01100F40u
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define INVALID ((handle)(i64)-1)
API handle GetModuleHandleW(const wchar*); API u32 GetModuleFileNameW(handle,wchar*,u32); API handle GetCurrentProcess(void); API int ReadProcessMemory(handle,const void*,void*,u64,u64*); API void* VirtualAlloc(void*,u64,u32,u32); API int VirtualFree(void*,u64,u32); API int VirtualProtect(void*,u64,u32,u32*); API int FlushInstructionCache(handle,const void*,u64); API handle CreateFileW(const wchar*,u32,u32,void*,u32,u32,handle); API int ReadFile(handle,void*,u32,u32*,void*); API int WriteFile(handle,const void*,u32,u32*,void*); API int FlushFileBuffers(handle); API int CloseHandle(handle); API int CreateDirectoryW(const wchar*,void*); API void OutputDebugStringA(const char*); API int SHGetFolderPathW(handle,int,handle,u32,wchar*);
struct Version {u32 data,version;char name[256],author[256];u32 address,structure,versions[16],se,res1,res2;};
EX struct Version SFSEPlugin_Version={1,0x01000000,"SHiFTOSFCompatibility","VexenDeimos",0,1,{RUNTIME},0,0,0};
struct Interface {u32 sfse,runtime,version;void*(*query)(u32);u32(*handle)(void);void*(*info)(const char*);};
struct Message {const char* sender;u32 type,len;void* data;};
struct Messaging {u32 version;_Bool(*listen)(u32,const char*,void(*)(struct Message*));};
static handle logf=INVALID, process;static wchar path[2048]; static int attempted;
static const u8 signature[]={0x4d,0x63,0xc7,0x48,0x8d,0x15,0xc5,0x24,0,0,0x48,0x8b,0xcf,0xe8,0x1d,0x11,0,0,0x45,0x33,0xff,0x4c,0x89,0x7d,0xb0,0x48,0x85,0xc0,0x0f,0x84,0x9d,0x01,0,0,0x48,0x89,0x7c,0x24,0x20,0x4c,0x8d,0x4d,0xb0,0x4c,0x8b,0xc0,0xba,0x0c,0,0,0,0x48,0x8b,0xce,0xe8,0x44,0x4d,0,0};
static void logline(const char*s){u32 n=0,w;while(s[n])n++;if(logf!=INVALID){WriteFile(logf,s,n,&w,NULL);WriteFile(logf,"\r\n",2,&w,NULL);FlushFileBuffers(logf);}OutputDebugStringA(s);}
static int appendw(const char*s){u32 n=0;while(n<COUNT(path)&&path[n])n++;while(*s&&n+1<COUNT(path))path[n++]=(wchar)*s++;if(*s||n>=COUNT(path))return 0;path[n]=0;return 1;}
static void openlog(void){if(SHGetFolderPathW(NULL,5,NULL,0,path)!=0)return;const char*dirs[]={"\\My Games","\\Starfield","\\SFSE","\\Logs"};for(u32 i=0;i<COUNT(dirs);i++){if(!appendw(dirs[i]))return;CreateDirectoryW(path,NULL);}if(!appendw("\\SHiFTOSFCompatibility.log"))return;logf=CreateFileW(path,0x40000000,3,NULL,2,0x80,NULL);}
static int rd(u64 a,void*out,u64 n){u64 got=0;return a&&ReadProcessMemory(process,(void*)a,out,n,&got)&&got==n;}
static int eq(const u8*a,const u8*b,u32 n){for(u32 i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static u32 get32(const u8*p){return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);}
static void put32(u8*p,u32 x){for(u32 i=0;i<4;i++)p[i]=(u8)(x>>(i*8));}
static void put64(u8*p,u64 x){for(u32 i=0;i<8;i++)p[i]=(u8)(x>>(i*8));}
static int file_match(handle mod,u64 expectedSize,u64 expectedHash){static wchar name[32768];static u8 buf[65536];u32 n=GetModuleFileNameW(mod,name,COUNT(name));if(!n||n>=COUNT(name))return 0;handle f=CreateFileW(name,0x80000000,7,NULL,3,0x80,NULL);if(f==INVALID)return 0;u64 size=0,h=14695981039346656037ull;int ok=1;for(;;){u32 k=0;if(!ReadFile(f,buf,sizeof(buf),&k,NULL)){ok=0;break;}if(!k)break;size+=k;if(size>expectedSize){ok=0;break;}for(u32 j=0;j<k;j++){h^=buf[j];h*=1099511628211ull;}}CloseHandle(f);return ok&&size==expectedSize&&h==expectedHash;}
static int pe_match(u64 base,u32 stamp,u32 size){u8 d[64],h[88];if(!rd(base,d,sizeof(d))||d[0]!='M'||d[1]!='Z')return 0;u32 pe=get32(d+60);return pe<0x100000&&rd(base+pe,h,sizeof(h))&&get32(h)==0x4550&&h[4]==0x64&&h[5]==0x86&&get32(h+8)==stamp&&h[24]==0x0b&&h[25]==2&&get32(h+24+56)==size;}
static int rel32(u64 from,u64 to,u32*out){i64 d=(i64)to-(i64)from;if(d<-2147483648ll||d>2147483647ll)return 0;*out=(u32)d;return 1;}
static u8* allocate_near(u64 site){u64 a=site&~0xffffull;for(u64 delta=0x10000;delta<=0x7ffe0000;delta+=0x10000){u64 choices[2]={a+delta,a>delta?a-delta:0};for(u32 i=0;i<2;i++){u32 unused;if(choices[i]<0x10000||!rel32(site+5,choices[i],&unused))continue;u8*p=VirtualAlloc((void*)choices[i],0x1000,0x3000,4);if(p)return p;}}return NULL;}
/* At the verified call site, RSI holds the camera state's vtable. The relay is a leaf:
   exact FreeFly vtable -> return null (existing optional-hook failure path);
   all others -> tail-jump to original MakePostStub. No game vtable writes. */
static void install(void){handle sh=GetModuleHandleW((const wchar*)L"Shift.dll"),os=GetModuleHandleW((const wchar*)L"OSF Animation.dll");if(!sh||!os){logline("INACTIVE: SHiFT or OSF Animation not loaded; no changes");return;}
 u64 s=(u64)sh,g=(u64)GetModuleHandleW(NULL);u64 site=s+0x10eae,vt=g+0x4d05260,slot=g+0x4d052c0,original=g+0xfa6830,actual=0;u8 got[sizeof(signature)];
 if(!pe_match(s,0x6b134b42,0x97000)||!pe_match((u64)os,0x6b1c448e,0x3c7000)||!file_match(sh,605184,0xca7a7d3b1643f6a5ull)||!file_match(os,3935232,0xc11e30ced7f12102ull)){logline("INACTIVE: unsupported SHiFT/OSF binary fingerprint; no changes");return;}
 if(!rd(s+0x10ea1,got,sizeof(got))||!eq(got,signature,sizeof(got))||!rd(slot,&actual,8)||actual!=original){logline("INACTIVE: code signature or initial FreeFly slot differs; no changes");return;}
 u8*r=allocate_near(site);if(!r){logline("INACTIVE: no nearby relay allocation");return;}
 /* mov rax,vt; cmp rsi,rax; jne +3; xor eax,eax; ret; jmp rel32 original */
 const u8 tmpl[]={0x48,0xb8,0,0,0,0,0,0,0,0,0x48,0x39,0xc6,0x75,0x03,0x31,0xc0,0xc3,0xe9,0,0,0,0};
 for(u32 i=0;i<sizeof(tmpl);i++)r[i]=tmpl[i];put64(r+2,vt);u32 disp,call;if(!rel32((u64)r+23,s+0x11fd0,&disp)||!rel32(site+5,(u64)r,&call)){VirtualFree(r,0,0x8000);logline("INACTIVE: relay outside relative branch range");return;}put32(r+19,disp);
 u32 old;if(!VirtualProtect(r,0x1000,0x20,&old)||!FlushInstructionCache(process,r,23)){VirtualFree(r,0,0x8000);logline("INACTIVE: relay protection/cache failed");return;}
 if(!VirtualProtect((void*)site,5,0x40,&old)){VirtualFree(r,0,0x8000);logline("INACTIVE: call-site protection failed");return;}
 if(!rd(site,got,5)||!eq(got,signature+13,5)){u32 dummy;VirtualProtect((void*)site,5,old,&dummy);VirtualFree(r,0,0x8000);logline("INACTIVE: call-site changed during verification");return;}
 u8 p[5]={0xe8,0,0,0,0};put32(p+1,call);for(u32 i=0;i<5;i++)((volatile u8*)site)[i]=p[i];int flushed=FlushInstructionCache(process,(void*)site,5);if(!flushed){for(u32 i=0;i<5;i++)((volatile u8*)site)[i]=signature[13+i];FlushInstructionCache(process,(void*)site,5);u32 dummy;VirtualProtect((void*)site,5,old,&dummy);/* Keep relay mapped in case any caller observed it. */logline("ERROR: cache flush failed; original call restored");return;}
 u32 dummy;if(!VirtualProtect((void*)site,5,old,&dummy))logline("WARNING: original page protection could not be restored");
 logline("ACTIVE: SHiFT optional FreeFly slot-12 installation skipped; other camera hooks and recovery checks unchanged");
}
static void message(struct Message*m){if(!m||attempted)return;if(m->type==1){attempted=1;install();}else if(m->type>=2){attempted=1;logline("INACTIVE: missed PostPostLoad; refusing late modification");}}
EX _Bool SFSEPlugin_Load(const struct Interface*s){if(!s||s->runtime!=RUNTIME||s->version!=1)return 0;process=GetCurrentProcess();openlog();logline("SHiFT OSF Animation Compatibility 1.0.0");struct Messaging*m=s->query?(struct Messaging*)s->query(1):NULL;if(!m||m->version!=1||!m->listen||!s->handle||!m->listen(s->handle(),"SFSE",message)){logline("INACTIVE: SFSE messaging unavailable");return 1;}logline("Waiting for SFSE PostPostLoad");return 1;}
