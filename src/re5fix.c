/* RE5 Refresh Rate Fix 1.0 - dinput8.dll proxy. MIT licence (see LICENSE).
   Contains no game code; patches the running game in memory only.
   THE BUG: game function 0x0079c4e0 collects the *unique refresh rates* from
   the display-mode list into a caller's 16-byte stack buffer without a size
   check, then sorts them. A monitor/GPU offering more than 16 distinct refresh
   rates overflows that buffer and overwrites the low byte of the caller's
   return address, so execution "returns" into the middle of 0x00727150 and
   crashes a few instructions later (the empty lock / zeroed registers).
   THE FIX: once Steam has unpacked the game, redirect 0x0079c4e0 to a
   replacement that does the same job but never writes more than 16 entries. */
typedef unsigned long DWORD; typedef int BOOL; typedef void *HANDLE, *HMODULE, *LPVOID;
typedef long HRESULT; typedef unsigned int UINT;
#define WINAPI __stdcall
__declspec(dllimport) HMODULE WINAPI LoadLibraryA(const char*);
__declspec(dllimport) void* WINAPI GetProcAddress(HMODULE,const char*);
__declspec(dllimport) HMODULE WINAPI GetModuleHandleA(const char*);
__declspec(dllimport) UINT WINAPI GetSystemDirectoryA(char*,UINT);
__declspec(dllimport) HANDLE WINAPI CreateFileA(const char*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
__declspec(dllimport) BOOL WINAPI WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
__declspec(dllimport) BOOL WINAPI FlushFileBuffers(HANDLE);
__declspec(dllimport) HANDLE WINAPI CreateThread(void*,DWORD,DWORD (WINAPI*)(void*),void*,DWORD,DWORD*);
__declspec(dllimport) void WINAPI Sleep(DWORD);
__declspec(dllimport) DWORD WINAPI GetTickCount(void);
__declspec(dllimport) BOOL WINAPI VirtualProtect(void*,DWORD,DWORD,DWORD*);
__declspec(dllimport) UINT WINAPI GetModuleFileNameA(HMODULE,char*,UINT);

static HANDLE logf = 0; static volatile int lk;
static void L(void){ while(__sync_lock_test_and_set(&lk,1)) Sleep(0); }
static void U(void){ __sync_lock_release(&lk); }
static void lw(const char*s){ DWORD n=0,w; while(s[n])n++; if(logf){WriteFile(logf,s,n,&w,0);FlushFileBuffers(logf);} }
static void hx(DWORD v){ char b[11]="0x00000000"; for(int i=0;i<8;i++){int d=(v>>(28-4*i))&15;b[2+i]=d<10?'0'+d:'a'+d-10;} lw(b); }
static void lv(const char*k,DWORD v){ lw(k); hx(v); lw(" "); }
static void ld(int x){ char t[12]; int p=0; do{t[p++]='0'+x%10;x/=10;}while(x); char b[12]; for(int q=0;q<p;q++) b[q]=t[p-1-q]; b[p]=0; lw(b); }

/* ---- dinput8 forwarding ---- */
typedef HRESULT (WINAPI *DI8C)(void*,DWORD,const void*,void**,void*);
static DI8C real_di8;
__declspec(dllexport) HRESULT WINAPI DirectInput8Create(void*h,DWORD v,const void*r,void**o,void*u){
  if(!real_di8){ char p[300]; UINT n=GetSystemDirectoryA(p,260); const char*f="\\dinput8.dll"; for(int i=0;f[i];i++)p[n++]=f[i]; p[n]=0;
    real_di8=(DI8C)GetProcAddress(LoadLibraryA(p),"DirectInput8Create"); }
  return real_di8?real_di8(h,v,r,o,u):0x80004005L;
}

/* ---- the fix ---- */
#define MAXR 16
static unsigned __thiscall safe_rates(unsigned char *self, unsigned char *out){
  unsigned char seen[256]; for(int i=0;i<256;i++) seen[i]=0;
  DWORD cnt=*(DWORD*)(self+0x1cf34);
  for(DWORD k=0;k<cnt;k++){
    unsigned char *e=self+0x19a98+k*0x68; DWORD n=*(DWORD*)e;
    for(DWORD j=0;j<n && j<16;j++) seen[e[-0x10+(int)j]]=1;
  }
  int total=0; for(int v=0;v<256;v++) total+=seen[v];
  static int logged; if(!logged){ logged=1; L(); lw("refresh rates offered by your display:"); for(int v=0;v<256;v++) if(seen[v]){ lw(" "); ld(v);} lw("  (total "); ld(total); lw(", game limit 16)\r\n"); U(); }
  unsigned char pick[256]; for(int i=0;i<256;i++) pick[i]=0; int c=0;
  if(seen[60]){ pick[60]=1; c++; }                         /* always keep 60 Hz */
  for(int v=255;v>=0 && c<MAXR;v--) if(seen[v] && !pick[v]){ pick[v]=1; c++; }  /* then the highest */
  int o=0; for(int v=0;v<256;v++) if(pick[v]) out[o++]=(unsigned char)v;        /* ascending, like the original */
  return (unsigned)o;
}
static const unsigned char rates_expect[6]={0x83,0xec,0x08,0x33,0xc0,0x39};
#define IAT_ENTER ((void**)0x00f4a0f8)

static DWORD WINAPI patcher(void*x){
  DWORD t0=GetTickCount();
  void*e=GetProcAddress(GetModuleHandleA("ntdll.dll"),"RtlEnterCriticalSection");
  for(;;){
    if(*IAT_ENTER==e){   /* Steam has finished unpacking the game */
      unsigned char*p=(unsigned char*)0x0079c4e0; int ok=1; for(int i=0;i<6;i++) if(p[i]!=rates_expect[i]) ok=0;
      if(ok){ DWORD old; VirtualProtect(p,5,0x40,&old); p[0]=0xE9; *(DWORD*)(p+1)=(DWORD)safe_rates-(DWORD)(p+5); VirtualProtect(p,5,old,&old); }
      L(); lw(ok?"Refresh-rate fix applied":"Refresh-rate fix NOT applied (unexpected game version)"); lv(" after ms=",GetTickCount()-t0); lw("\r\n"); U();
      return 0;
    }
    if(GetTickCount()-t0>20000){ L(); lw("Timed out waiting for unpack\r\n"); U(); return 0; }
    Sleep(0);
  }
}

BOOL WINAPI DllMain(HMODULE h, DWORD reason, LPVOID r){
  if(reason==1){
    char p[300]; UINT n=GetModuleFileNameA(h,p,260); while(n&&p[n-1]!='\\')n--; const char*f="re5fix.log"; for(int i=0;f[i];i++)p[n++]=f[i]; p[n]=0;
    logf=CreateFileA(p,0x40000000,1,0,2,0x80,0);
    lw("RE5 Refresh Rate Fix 1.0 loaded\r\n");
    CreateThread(0,0,patcher,0,0,0);
  }
  return 1;
}
