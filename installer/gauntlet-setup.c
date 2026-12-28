/* Gauntlet: Dark Legacy HD - the whole installer in one program. Plain C and Windows functions, no internet, no administrator rights.

   The big files (videos, models, textures) hang behind the end of this EXE, packed with LZMA in blocks. Every block is checked with
   SHA-256 before it is used. The program can do four things:

   1. INSTALL   (the normal start)  asks for Dolphin and for the player's own game and then
        a) reads the game and checks that it is the right version. That file is never changed.
        b) makes a new folder with a new game file: every file of the original disc is found by its name and copied to its place,
           then the HD videos, heroes and monsters are written and the file list is changed to point to them
        c) puts one settings file into Dolphin (GameSettings\GUNE5D.ini). An older one goes into the folder "backup"
        d) unpacks the textures into folders of their own (Load\Textures\GUNE5D). Pictures that are there already stay as they are
        e) makes a shortcut on the desktop and an entry for the uninstaller
   2. UNINSTALL (this program under the name Uninstall.exe)  takes out exactly what was put in, and puts the old settings back
   3. PACK      (only for the maker: a folder "data" lies next to the program)  puts everything into one EXE
   4. without windows, for tests:  /S /DOLPHIN=... /GAME=... [/DEST=...] [/NOTEX] [/NOMODELS] [/NOUNLOCK]   /PACK <data> <new exe>   /REMOVE <folder> */
#define _WIN32_WINNT 0x0A00
#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <direct.h>
#include <zlib.h>
#define LZMA_API_STATIC
#include <lzma.h>
#include "sha256.h"
#include "layout.h"
typedef uint64_t u64;typedef uint32_t u32;typedef uint8_t u8;
#define TITLE "Gauntlet: Dark Legacy HD"
#define NAME "Gauntlet Dark Legacy HD"
#define ISO "Gauntlet - Dark Legacy (HD).iso"
#define KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\GauntletDarkLegacyHD"
enum{FST=2472704,FSTN=71794,NMAX=4000,BUF=1<<20,G_BASE=1,G_MODEL=2,G_SHARP=8,G_KHAN=16};
static const u64 DISC=1273384960ull;
#define APPEND 0x1D924  /* end of the start program */
#define DOLLEN 0x23E0A0 /* length of the game program. What lies between them is filler: it differs from copy to copy and is not needed */
/* the finished game file, as it was tested; it comes out the same for everybody */
#define NEWSHA "7efeefeda58bd9213d42d1d25cc27ac7ec8cc71d92bbd0782e297feff158653e"
static const char*TABSHA="894dc3c60c4baf4c6cd8155ee252ac2229e9f7787c96f3dfb1889663c0c70133",*DOLSHA="8c915b79e606ae7351f1c1c5e0edf1f26eb7737bc09998107056cdf4c00af65f",*APPSHA="f07b5d85ebfe2be136e29329bdbb7f4e6f6d02203b84427fbf6ac14ae2e78cc8";

/* ============================================================ small helpers. All texts inside are UTF-8 */
static wchar_t*W(const char*s){static __thread wchar_t b[4][4096];static __thread int k;k=(k+1)&3;if(!MultiByteToWideChar(CP_UTF8,0,s,-1,b[k],4096))b[k][0]=0;return b[k];}
static char*U(const wchar_t*w){int n=WideCharToMultiByte(CP_UTF8,0,w,-1,0,0,0,0);char*s=malloc(n+1);WideCharToMultiByte(CP_UTF8,0,w,-1,s,n,0,0);s[n]=0;return s;}
static char*fmt(const char*f,...){va_list a;va_start(a,f);int n=vsnprintf(0,0,f,a);va_end(a);char*s=malloc(n+1);va_start(a,f);vsnprintf(s,n+1,f,a);va_end(a);return s;}
static char*join(const char*a,const char*b){return fmt("%s\\%s",a,b);}
static FILE*op(const char*p,const char*m){return _wfopen(W(p),W(m));}
static int isfile(const char*p){DWORD a=GetFileAttributesW(W(p));return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);}
static int isdir(const char*p){DWORD a=GetFileAttributesW(W(p));return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY);}
static void mkdirs(const char*p){char*s=_strdup(p);for(char*c=s+3;*c;c++)if(*c=='\\'){*c=0;_wmkdir(W(s));*c='\\';}_wmkdir(W(s));free(s);}
/* a virus scanner may hold a new file for a moment: try for a while */
static int mv(const char*a,const char*b){for(int i=0;i<30;i++){if(MoveFileExW(W(a),W(b),MOVEFILE_REPLACE_EXISTING))return 1;Sleep(500);}return 0;}
static u64 room(const char*d){ULARGE_INTEGER f;char*s=_strdup(d);for(;;){if(GetDiskFreeSpaceExW(W(s),&f,0,0)){free(s);return f.QuadPart;}char*c=strrchr(s,'\\');if(!c||c<s+3){free(s);return~0ull;}*c=0;}}
static u32 be(const u8*p){return(u32)p[0]<<24|p[1]<<16|p[2]<<8|p[3];}
static void pb(u8*p,u32 v){p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;}
static u32 le(const u8*p,int n){u32 v=0;while(n--)v=v<<8|p[n];return v;}
static void shaof(const void*p,size_t n,char*o){Sha s;sha_init(&s);sha_add(&s,p,n);sha_hex(&s,o);}

/* ============================================================ messages, errors, progress */
static HWND win,hlog,hbar;static FILE*lf;static CRITICAL_SECTION cs;static volatile LONG failed;static char err[1200];static volatile LONG64 done_,total_;static int quiet;
#define M_LINE (WM_APP+1)
#define M_END  (WM_APP+2)
#define M_FOUND (WM_APP+3)
static void line(const char*w,const char*f,va_list a){char b[2400];int k=snprintf(b,sizeof b,"%s",w);vsnprintf(b+k,sizeof b-k,f,a);EnterCriticalSection(&cs);if(lf){fprintf(lf,"%s\r\n",b);fflush(lf);}LeaveCriticalSection(&cs);if(win&&!quiet)PostMessageW(win,M_LINE,0,(LPARAM)_strdup(b));}
static void say(const char*f,...){va_list a;va_start(a,f);line("",f,a);va_end(a);}
/* ends the thread that calls it; the thread that waits for it looks at "failed" */
static void stop(const char*f,...){va_list a;va_start(a,f);EnterCriticalSection(&cs);int first=!failed;if(first){vsnprintf(err,sizeof err,f,a);failed=1;}LeaveCriticalSection(&cs);va_end(a);ExitThread(1);}
static void step(u64 n){InterlockedExchangeAdd64(&done_,n);}
static void*mem(size_t n){void*p=malloc(n?n:1);if(!p)stop("There is not enough memory.");return p;}
static u8*slurp(const char*p,size_t*n){FILE*f=op(p,"rb");if(!f)stop("I can't open the file %s",p);_fseeki64(f,0,SEEK_END);*n=_ftelli64(f);u8*b=mem(*n+1);_fseeki64(f,0,SEEK_SET);if(fread(b,1,*n,f)!=*n)stop("The file %s could not be read.",p);b[*n]=0;fclose(f);return b;}
static void spill(const char*p,const void*b,size_t n){HANDLE h=CreateFileW(W(p),GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);DWORD k=0;if(h==INVALID_HANDLE_VALUE||!WriteFile(h,b,(DWORD)n,&k,0)||k!=n){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);stop("The file %s could not be written. Is the drive full?",p);}CloseHandle(h);}
/* runs f in a thread of its own and waits: 1 = went well */
static int guarded(LPTHREAD_START_ROUTINE f,void*a){failed=0;err[0]=0;HANDLE h=CreateThread(0,1<<22,f,a,0,0);WaitForSingleObject(h,INFINITE);CloseHandle(h);return!failed;}
static const u8*res(const char*n,size_t*z){HRSRC r=FindResourceW(0,W(n),(LPCWSTR)RT_RCDATA);*z=SizeofResource(0,r);return LockResource(LoadResource(0,r));}

/* ============================================================ the package behind the end of the EXE
   [program][blocks][index as text][foot: "GDLHDPAK", place and length of the index, length of the program, SHA-256 of the index]
   index:  B <place> <packed size> <size> <how: 0 as it is, 1/2 LZMA> <sha256>      F <block> <offset> <length> <group> <kind: 0 file, 1 .png> <name> */
typedef struct{u64 at;u32 c,r;int how;char sha[65];int group;}Blk;typedef struct{int b;u32 off,len;int group,kind;char*name;}Rec;
static char self[1200];static u64 exelen;static Blk*bk;static Rec*rc;static int nb,nr;static int havepack;
#define FOOT 96
static void readat(HANDLE h,u64 at,void*p,size_t n){u8*b=p;while(n){OVERLAPPED o={0};o.Offset=(DWORD)at;o.OffsetHigh=at>>32;DWORD k=n>1<<26?1<<26:n,g=0;if(!ReadFile(h,b,k,&g,&o)||!g)stop("This installer could not be read completely. Please download it again.");b+=g;at+=g;n-=g;}}
static HANDLE openself(void){HANDLE h=CreateFileW(W(self),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(h==INVALID_HANDLE_VALUE)stop("I can't open myself: %s",self);return h;}
static DWORD WINAPI openpack(void*x){(void)x;HANDLE h=openself();LARGE_INTEGER z;GetFileSizeEx(h,&z);exelen=z.QuadPart;havepack=0;u8 f[FOOT];readat(h,z.QuadPart-FOOT,f,FOOT);if(memcmp(f,"GDLHDPAK",8)){CloseHandle(h);return 0;}
 u64 at,n;memcpy(&at,f+8,8);memcpy(&n,f+16,8);memcpy(&exelen,f+24,8);if(at+n+FOOT!=(u64)z.QuadPart||n>1<<28)stop("This installer is damaged. Please download it again.");
 char*t=mem(n+1),x2[65];readat(h,at,t,n);t[n]=0;CloseHandle(h);shaof(t,n,x2);if(memcmp(x2,f+32,64))stop("This installer is damaged. Please download it again.");
 int cb=0,cr=0;for(char*l=t;*l;){char*e=strchr(l,'\n');if(e)*e=0;if(*l=='B'){if(nb==cb)bk=realloc(bk,(cb=cb*2+256)*sizeof*bk);Blk*b=bk+nb++;unsigned long long a;if(sscanf(l,"B %llu %u %u %d %64s",&a,&b->c,&b->r,&b->how,b->sha)!=5)stop("This installer is damaged.");b->at=a;b->group=0;}
  else if(*l=='F'){if(nr==cr)rc=realloc(rc,(cr=cr*2+4096)*sizeof*rc);Rec*r=rc+nr++;int k=0;if(sscanf(l,"F %d %u %u %d %d %n",&r->b,&r->off,&r->len,&r->group,&r->kind,&k)!=5||!k||r->b<0||r->b>=nb||(u64)r->off+r->len>bk[r->b].r)stop("This installer is damaged.");r->name=l+k;bk[r->b].group=r->group;}
  if(!e)break;l=e+1;}
 havepack=1;return 0;}
static void filt(int how,lzma_options_lzma*o,lzma_filter*f){lzma_lzma_preset(o,6);o->dict_size=1<<25;if(how==2){o->lc=0;o->lp=4;o->pb=4;}f[0].id=LZMA_FILTER_LZMA2;f[0].options=o;f[1].id=LZMA_VLI_UNKNOWN;f[1].options=0;}
static u8*block(HANDLE h,int i){Blk*b=bk+i;u8*c=mem(b->c);readat(h,b->at,c,b->c);u8*r=c;if(b->how){r=mem(b->r);lzma_options_lzma o;lzma_filter f[2];filt(b->how,&o,f);size_t ip=0,opn=0;if(lzma_raw_buffer_decode(f,0,c,&ip,b->c,r,&opn,b->r)!=LZMA_OK||opn!=b->r)stop("This installer is damaged. Please download it again.");free(c);}
 char x[65];shaof(r,b->r,x);if(strcmp(x,b->sha))stop("This installer is damaged. Please download it again.");return r;}
/* one packed file as a whole */
static u8*packed(const char*name,size_t*n){for(int i=0;i<nr;i++)if(!strcmp(rc[i].name,name)){HANDLE h=openself();u8*b=block(h,rc[i].b);CloseHandle(h);memmove(b,b+rc[i].off,*n=rc[i].len);b=realloc(b,*n+1);b[*n]=0;return b;}stop("The part %s is missing in this installer. Please download it again.",name);return 0;}

/* ============================================================ .zip files (the maker's data, and the monsters) */
typedef struct{char name[300];u32 csize,size,crc,at;int m;}Z;
static Z*zipdir(const u8*b,size_t n,u64 base,int*k){size_t e=n<22?0:n-22;while(e&&le(b+e,4)!=0x06054b50)e--;if(!e)stop("A packed file is damaged.");*k=le(b+e+10,2);u64 p=le(b+e+16,4)-base;Z*z=calloc(*k+1,sizeof(Z));
 for(int i=0;i<*k;i++){if(p+46>n||le(b+p,4)!=0x02014b50)stop("A packed file is damaged.");u32 a=le(b+p+28,2);z[i].m=le(b+p+10,2);z[i].crc=le(b+p+16,4);z[i].csize=le(b+p+20,4);z[i].size=le(b+p+24,4);z[i].at=le(b+p+42,4);if(a>299)stop("A packed file is damaged.");memcpy(z[i].name,b+p+46,a);p+=46+a+le(b+p+30,2)+le(b+p+32,2);}return z;}
static u8*unzip1(const u8*d,const Z*z){u8*o=mem(z->size+1);if(z->m==0)memcpy(o,d,z->size);else{z_stream s={0};s.next_in=(u8*)d;s.avail_in=z->csize;s.next_out=o;s.avail_out=z->size;if(inflateInit2(&s,-15)!=Z_OK||inflate(&s,Z_FINISH)!=Z_STREAM_END)stop("A packed file is damaged.");inflateEnd(&s);}if(crc32(0,o,z->size)!=z->crc)stop("A packed file is damaged.");return o;}
static u8*zipget(const u8*b,size_t n,const Z*z){u64 h=z->at;if(h+30>n)stop("A packed file is damaged.");h+=30+le(b+h+26,2)+le(b+h+28,2);if(h+z->csize>n)stop("A packed file is damaged.");return unzip1(b+h,z);}

/* ============================================================ the player's game */
typedef struct{char path[256];u32 at,len,entry;}Ent;static Ent es[NMAX],et[NMAX];static int ns_,nt_;
static int walk(const u8*t,u32 n,Ent*o){if(n<12||t[0]!=1)return-1;u32 N=be(t+8);if(N<2||N>NMAX||N*12>=n)return-1;const char*s=(const char*)t+12*N;u32 sn=n-12*N;int k=0;static char dir[16][256];static u32 end[16];int d=0;dir[0][0]=0;end[0]=N;
 for(u32 i=1;i<N;i++){while(d&&i>=end[d])d--;const u8*e=t+12*i;u32 nm=be(e)&0xffffff;if(nm>=sn)return-1;char p[256];if(snprintf(p,256,"%s/%s",dir[d],s+nm)>=256)return-1;for(char*c=p;*c;c++)*c=tolower((u8)*c);
  if(e[0]){if(++d>15)return-1;strcpy(dir[d],p);end[d]=be(e+8);}else{strcpy(o[k].path,p);o[k].at=be(e+4);o[k].len=be(e+8);o[k++].entry=12*i;}}return k;}
static int ecmp(const void*a,const void*b){return strcmp(((Ent*)a)->path,((Ent*)b)->path);}
static void rd(FILE*f,u64 at,void*p,size_t n){if(_fseeki64(f,at,SEEK_SET)||fread(p,1,n,f)!=n)stop("Your game file could not be read.");}
static int packedgame(const u8*h){return!memcmp(h,"RVZ\1",4)||!memcmp(h,"WIA\1",4)||!memcmp(h,"CISO",4)||be(h)==0x01c00bb1;}
static void idrev(const u8*h){if(memcmp(h,"GUNE5D",6)){if(!memcmp(h,"GUN",3))stop("This is Gauntlet from another country (%.6s). It has to be the USA version (GUNE5D).",h);stop("This is another game (%.6s). It has to be Gauntlet: Dark Legacy for the GameCube, USA version.",h);}if(h[7]!=1)stop("This is revision %d of the game. The HD version only works with revision 1.",h[7]);}
static FILE*opengame(const char*p){FILE*f=op(p,"rb");if(!f)stop("I can't open this file.");static u8 h[0x440];if(fread(h,1,0x440,f)!=0x440)stop("This file is too small to be a game.");
 if(be(h+0x1c)!=0xc2339f3d)stop("This is not a GameCube game (.iso).");idrev(h);char x[65];u8*a=mem(0x23e100);u32 dol=be(h+0x420);rd(f,0x2440,a,APPEND-0x2440);shaof(a,APPEND-0x2440,x);if(strcmp(x,APPSHA))stop("This disc was changed by somebody. Please use an unchanged copy.");
 rd(f,dol,a,DOLLEN);shaof(a,DOLLEN,x);if(strcmp(x,DOLSHA))stop("This disc was changed by somebody. Please use an unchanged copy.");free(a);
 u32 at=be(h+0x424),n=be(h+0x428);if(n!=FSTN)stop("The file list of this disc is different. Please use an unchanged copy.");u8*t=mem(n);rd(f,at,t,n);ns_=walk(t,n,es);free(t);if(ns_<=0)stop("The file list of this disc is damaged.");
 _fseeki64(f,0,SEEK_END);u64 z=_ftelli64(f);for(int i=0;i<ns_;i++)if((u64)es[i].at+es[i].len>z)stop("This game file is not complete.");qsort(es,ns_,sizeof(Ent),ecmp);nt_=walk(LAYOUT,FSTN,et);qsort(et,nt_,sizeof(Ent),ecmp);if(nt_!=ns_)stop("The files on this disc are different.");
 for(int i=0;i<nt_;i++)if(strcmp(et[i].path,es[i].path)||(et[i].len&&et[i].len!=es[i].len))stop("This is already an HD version, or a changed copy. Please choose your original game.");return f;}
/* a look at the game when it was chosen. Compressed games are only looked at from outside; they are checked again after Dolphin unpacked them */
static DWORD WINAPI checkgame(void*p){FILE*f=op(p,"rb");if(!f)stop("I can't find this file.");static u8 h[0x8020];size_t n=fread(h,1,sizeof h,f);fclose(f);if(n<0x440)stop("This file is too small to be a game.");
 if(packedgame(h)){if(h[0]=='R'||h[0]=='W')idrev(h+0x58);else if(h[0]=='C'&&n==sizeof h)idrev(h+0x8000);return 0;}fclose(opengame(p));return 0;}

/* ============================================================ what the player wants */
static struct{char*dol,*game,*dest,*user;int tex,models,unlock;}J;
static char*known(REFKNOWNFOLDERID id){PWSTR w=0;char*s=0;if(!SHGetKnownFolderPath(id,0,0,&w)&&w){s=U(w);CoTaskMemFree(w);}return s;}
static char*regstr(const wchar_t*k,const wchar_t*v){wchar_t b[1200];DWORD n=sizeof b;return RegGetValueW(HKEY_CURRENT_USER,k,v,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ,0,b,&n)?0:U(b);}
static void noslash(char*s){size_t n=strlen(s);while(n>3&&(s[n-1]=='\\'||s[n-1]=='/'))s[--n]=0;for(;*s;s++)if(*s=='/')*s='\\';}
/* where Dolphin keeps its files: the same rules as in Dolphin itself */
static char*userdir(const char*dol){char*l=regstr(L"Software\\Dolphin Emulator",L"LocalUserConfig");if(isfile(join(dol,"portable.txt"))||(l&&!strcmp(l,"1")))return join(dol,"User");char*r=regstr(L"Software\\Dolphin Emulator",L"UserConfigPath");if(r&&*r){noslash(r);return r;}
 char*d=known(&FOLDERID_Documents);if(d){d=join(d,"Dolphin Emulator");if(isdir(d))return d;}char*a=known(&FOLDERID_RoamingAppData);return join(a?a:"C:","Dolphin Emulator");}
static int gooddolphin(const char*d){return*d&&isfile(join(d,"Dolphin.exe"))&&isdir(join(d,"Sys"));}
static int canwrite(const char*d){char*t=join(d,"gauntlet-hd-test.tmp");HANDLE h=CreateFileW(W(t),GENERIC_WRITE,0,0,CREATE_NEW,FILE_FLAG_DELETE_ON_CLOSE,0);if(h==INVALID_HANDLE_VALUE)return 0;CloseHandle(h);return 1;}
/* a new folder: never one that belongs to something else */
static int empty(const char*d){WIN32_FIND_DATAW w;HANDLE h=FindFirstFileW(W(join(d,"*")),&w);int n=0;if(h!=INVALID_HANDLE_VALUE){do n+=wcscmp(w.cFileName,L".")&&wcscmp(w.cFileName,L"..")&&_wcsicmp(w.cFileName,L"Uninstall.exe");while(FindNextFileW(h,&w));FindClose(h);}return!n;}
static char*newfolder(const char*base){char*d=join(base,"Gauntlet HD");for(int i=2;isdir(d)&&!isfile(join(d,"setup.ini"))&&!empty(d)&&i<100;i++)d=fmt("%s\\Gauntlet HD %d",base,i);return d;}
static char*destfor(const char*dol){if(canwrite(dol))return newfolder(dol);char*l=known(&FOLDERID_LocalAppData);return newfolder(l?l:"C:");}
static int running(void){HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);PROCESSENTRY32W p={sizeof p};int r=0;if(Process32FirstW(s,&p))do if(!_wcsicmp(p.szExeFile,L"Dolphin.exe"))r=1;while(Process32NextW(s,&p));CloseHandle(s);return r;}

/* ============================================================ making the new game file */
static FILE*fout;static char*tmpname;static u8 buf[BUF],buf2[BUF];
static void wr(u64 at,const void*p,size_t n){if(_fseeki64(fout,at,SEEK_SET)||fwrite(p,1,n,fout)!=n)stop("The new game file could not be written. Is the drive full?");}
static void rb(u64 at,void*p,size_t n){if(_fseeki64(fout,at,SEEK_SET)||fread(p,1,n,fout)!=n)stop("The new game file could not be read again.");}
static void rel(u8*t,u64 e,u64 oa,u64 ol,u64 at,u64 len){if(e<FST||e+12>FST+FSTN||at+len>0xffffffffull)stop("The list of new files is damaged.");u8*p=t+(e-FST);if(be(p)!=oa||be(p+4)!=ol)stop("The list of new files does not fit.");pb(p,(u32)at);pb(p+4,(u32)len);}
static char*nextline(char**p){char*l=*p;if(!l||!*l)return 0;char*e=strpbrk(l,"\r\n");if(e){*e++=0;while(*e=='\r'||*e=='\n')e++;}*p=e?e:l+strlen(l);return l;}
static void convert(void){FILE*f=op(J.game,"rb");if(!f)stop("I can't open your game file.");u8 h[8]={0};fread(h,1,8,f);fclose(f);if(!packedgame(h))return;char*t=join(J.dol,"DolphinTool.exe");
 if(!isfile(t))stop("This is a compressed game file, and your Dolphin is too old to unpack it. In Dolphin, right-click the game, choose 'Convert File...' and the format ISO. Then use that file.");
 say("Your game is compressed. Dolphin unpacks a copy of it");char*o=join(J.dest,"unpacked.tmp"),*u=join(J.dest,"tmp"),*c=fmt("\"%s\" convert -u \"%s\" -i \"%s\" -o \"%s\" -f iso",t,u,J.game,o);STARTUPINFOW si={sizeof si};PROCESS_INFORMATION pi;_wremove(W(o));
 wchar_t cw[8000];MultiByteToWideChar(CP_UTF8,0,c,-1,cw,8000);if(!CreateProcessW(0,cw,0,0,0,CREATE_NO_WINDOW,0,W(J.dol),&si,&pi))stop("Dolphin's unpacker could not be started.");WaitForSingleObject(pi.hProcess,INFINITE);DWORD x=1;GetExitCodeProcess(pi.hProcess,&x);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
 if(x||!isfile(o))stop("Dolphin could not unpack this game file. In Dolphin, right-click the game, choose 'Convert File...' and the format ISO. Then use that file.");J.game=o;}
static void build(void){
 say("Checking your game: %s",J.game);FILE*f=opengame(J.game);say("It is the right version. It is only read, never changed.");char x[65];static u8 t[FSTN];memcpy(t,LAYOUT,FSTN);shaof(t,FSTN,x);if(strcmp(x,TABSHA))stop("This installer is damaged.");
 char*iso=join(J.dest,ISO);tmpname=fmt("%s.tmp",iso);fout=op(tmpname,"w+b");if(!fout)stop("I can't write into the folder %s",J.dest);
 say("Copying the game into a new file");static u8 h[0x25BB00];rd(f,0,h,0x440);u32 dol=be(h+0x420);rd(f,0x440,h+0x440,APPEND-0x440);rd(f,dol,h+0x1DA00,DOLLEN);memset(h+0x200,0,0x20);pb(h+0x420,0x1DA00);pb(h+0x424,FST);pb(h+0x428,FSTN);pb(h+0x42c,FSTN);wr(0,h,0x25BB00);
 for(int i=0;i<nt_;i++)for(u64 a=0,m=et[i].len;a<m;){size_t k=m-a>BUF?BUF:m-a;rd(f,(u64)es[i].at+a,buf,k);wr((u64)et[i].at+a,buf,k);a+=k;step(k);}
 fclose(f);u8 z=0;_fseeki64(fout,0,SEEK_END);if((u64)_ftelli64(fout)<DISC)wr(DISC-1,&z,1);
 say("Adding the HD videos");size_t n;char*p=(char*)packed("patch.txt",&n),*l;char part[64][40];int np=0,nw=0;u64 wa[128],wl[128];
 while((l=nextline(&p))){char a[40];unsigned long long u,v;if(sscanf(l,"part %39s",a)==1&&np<64)strcpy(part[np++],a);else if(sscanf(l,"write %llu %llu",&u,&v)==2&&nw<128){if(u<FST+FSTN||u+v>DISC)stop("The list of videos is damaged.");wa[nw]=u;wl[nw++]=v;}}
 int j=0;u64 a=0;for(int i=0;i<np;i++){u8*b=packed(part[i],&n);for(size_t q=0;q<n;){if(j>=nw)stop("The videos do not fit.");size_t k=wl[j]-a<n-q?wl[j]-a:n-q;wr(wa[j]+a,b+q,k);for(size_t v=0;v<k;){size_t c=k-v>BUF?BUF:k-v;rb(wa[j]+a+v,buf2,c);if(memcmp(buf2,b+q+v,c))stop("The new game file was not written correctly.");v+=c;}
   a+=k;q+=k;step(k);if(a==wl[j]){j++;a=0;}}free(b);}
 if(j!=nw)stop("The videos are not complete.");
 if(J.models){say("Adding the smoother heroes");u8*d=packed("heroes.dat",&n);wr(DISC,d,n);u64 end=DISC+n;u8*c=mem(n);rb(DISC,c,n);if(memcmp(c,d,n))stop("The new game file was not written correctly.");free(c);free(d);step(n);int k=0;p=(char*)packed("heroes.txt",&n);
  while((l=nextline(&p))){unsigned long long e,oa,ol,na,nl;if(sscanf(l,"file %llu %llu %llu %llu %llu",&e,&oa,&ol,&na,&nl)==5){if(na+nl>end)stop("The list of heroes does not fit.");rel(t,e,oa,ol,na,nl);k++;}}say("  %d models",k);
  say("Adding the rounder monsters");u64 base=(end+2047)/2048*2048;char open[40]="";u8*zb=0;size_t zn=0;Z*zd=0;int zk=0;k=0;p=(char*)packed("monsters.txt",&n);
  while((l=nextline(&p))){unsigned long long e,oa,ol,ra,nl;char nm[200],s[80],pk[40];if(sscanf(l,"file %llu %llu %llu %llu %llu %199s %79s %39s",&e,&oa,&ol,&ra,&nl,nm,s,pk)!=8)continue;if(strcmp(open,pk)){free(zb);free(zd);zb=packed(pk,&zn);zd=zipdir(zb,zn,0,&zk);strcpy(open,pk);}
   int i=0;while(i<zk&&strcmp(zd[i].name,nm))i++;if(i==zk)stop("The model %s is missing.",nm);u8*o=zipget(zb,zn,zd+i);shaof(o,zd[i].size,x);if(zd[i].size!=nl||strcmp(x,s))stop("The model %s is damaged.",nm);wr(base+ra,o,nl);u8*q=mem(nl);rb(base+ra,q,nl);if(memcmp(q,o,nl))stop("The new game file was not written correctly.");free(q);free(o);rel(t,e,oa,ol,base+ra,nl);step(nl);k++;}
  say("  %d models",k);}
 wr(FST,t,FSTN);if(fflush(fout))stop("The new game file could not be written.");rb(FST,buf,FSTN);if(memcmp(buf,t,FSTN))stop("The new game file was not written correctly.");
 int bad=fclose(fout);fout=0;if(bad||!mv(tmpname,iso))stop("The new game file could not be put in place. Is it open in Dolphin?");tmpname=0;
 f=op(iso,"rb");if(!f)stop("The new game file could not be read again.");Sha q;sha_init(&q);while((n=fread(buf,1,BUF,f))){sha_add(&q,buf,n);if(failed)break;}fclose(f);sha_hex(&q,x);if(failed)ExitThread(1);
 say("The new game is ready: %s",iso);say(strcmp(x,NEWSHA)?"  It is not quite the same as the tested one (SHA-256 %s). If something looks wrong, please report it.":"  Compared: it is exactly the tested version.",x);}

/* ============================================================ textures, on all processor cores */
static char*tdir;static FILE*tlist;static char**ol;static int no,kept,tn;static volatile LONG nextb;
static int scmp(const void*a,const void*b){return strcmp(*(char**)a,*(char**)b);}
static int have(const char*s){int a=0,b=no;while(a<b){int m=(a+b)/2,c=strcmp(ol[m],s);if(!c)return 1;if(c<0)a=m+1;else b=m;}return 0;}
static const char*TD[]={"!Sharper shop","!Sharper menus","!Sharper levels","!Sharper loading screens","~More sharp pictures","Danny Khan HD textures"};
static int okpath(const char*m){const char*r=strchr(m,'/');if(!r)return 0;int ok=0;for(int i=0;i<6;i++)if(strlen(TD[i])==(size_t)(r-m)&&!strncmp(m,TD[i],r-m))ok=1;size_t n=strlen(++r);if(!ok||n<9||strncmp(r,"tex1_",5))return 0;for(const char*c=r;*c;c++)if(!isalnum((u8)*c)&&!strchr("_.$-",*c))return 0;return!strcmp(r+n-4,".dds")||!strcmp(r+n-4,".png");}
static u8*pngout(const u8*b,u32 n,size_t*z){u32 a,r,s;memcpy(&a,b,4);if((u64)a+8>n)stop("A texture is damaged.");memcpy(&r,b+4+a,4);if((u64)a+r+12>n)stop("A texture is damaged.");memcpy(&s,b+8+a+r,4);if((u64)a+r+s+12!=n)stop("A texture is damaged.");
 uLongf q=compressBound(r);u8*o=mem(a+q+s+12);memcpy(o,b+4,a);if(compress2(o+a+8,&q,b+8+a,r,4)!=Z_OK)stop("There is not enough memory.");pb(o+a,q);memcpy(o+a+4,"IDAT",4);pb(o+a+8+q,crc32(0,o+a+4,q+4));memcpy(o+a+12+q,b+12+a+r,s);*z=a+q+s+12;return o;}
static DWORD WINAPI texwork(void*x){(void)x;HANDLE h=openself();for(;;){int i=InterlockedIncrement(&nextb)-1;if(i>=nb||failed)break;if(!(bk[i].group&(G_SHARP|G_KHAN)))continue;u8*b=block(h,i);
  int lo=0,hi=nr;while(lo<hi){int m=(lo+hi)/2;if(rc[m].b<i)lo=m+1;else hi=m;}
  for(int j=lo;j<nr&&rc[j].b==i&&!failed;j++){Rec*r=rc+j;if(!okpath(r->name))stop("A texture has a wrong name.");char*w=fmt("%s\\%s",tdir,r->name);for(char*c=w+strlen(tdir);*c;c++)if(*c=='/')*c='\\';
   int skip=0;if(!have(r->name)){if(isfile(w))skip=1;else if(r->group==G_KHAN){char*q=join(tdir,strchr(r->name,'/')+1);skip=isfile(q);free(q);}}
   EnterCriticalSection(&cs);if(skip)kept++;else{if(!have(r->name))fprintf(tlist,"%s\n",r->name);tn++;}LeaveCriticalSection(&cs);
   if(!skip){if(r->kind){size_t z;u8*o=pngout(b+r->off,r->len,&z);spill(w,o,z);free(o);}else spill(w,b+r->off,r->len);}free(w);}
  step(bk[i].r);free(b);}CloseHandle(h);return 0;}
static void textures(void){tdir=join(J.user,"Load\\Textures\\GUNE5D");say("Unpacking the textures into %s",tdir);for(int i=0;i<6;i++)mkdirs(join(tdir,TD[i]));char*lp=join(J.dest,"pictures.txt");no=kept=tn=0;nextb=0;
 if(isfile(lp)){size_t n;char*p=(char*)slurp(lp,&n),*l;ol=mem((n/8+2)*sizeof(char*));while((l=nextline(&p)))ol[no++]=l;qsort(ol,no,sizeof(char*),scmp);}tlist=op(lp,"ab");if(!tlist)stop("I can't write into %s",J.dest);
 SYSTEM_INFO si;GetSystemInfo(&si);MEMORYSTATUSEX ms={sizeof ms};GlobalMemoryStatusEx(&ms);int k=si.dwNumberOfProcessors;if(k>8)k=8;int mm=(int)(ms.ullAvailPhys/300000000);if(k>mm)k=mm;if(k<1)k=1;HANDLE t[8];for(int i=0;i<k;i++)t[i]=CreateThread(0,1<<20,texwork,0,0,0);WaitForMultipleObjects(k,t,1,INFINITE);for(int i=0;i<k;i++)CloseHandle(t[i]);
 fclose(tlist);tlist=0;if(failed)ExitThread(1);say("  %d textures are in place",tn);if(kept)say("  %d were there already and stay as they are",kept);}

/* ============================================================ settings, shortcut, uninstaller */
static void settings(void){size_t n;const u8*r=res("SETTINGS",&n);char*s=mem(n+1);memcpy(s,r,n);s[n]=0;if(!J.unlock){char*e=strstr(s,"[ActionReplay_Enabled]"),*u=e?strstr(e,"$Unlock All Characters (Rev. 1)"):0;if(!u)stop("This installer is damaged.");char*z=strchr(u,'\n')+1;memmove(u,z,strlen(z)+1);n=strlen(s);}
 char*gs=join(J.user,"GameSettings"),*to=join(gs,"GUNE5D.ini"),*bd=join(J.dest,"backup");mkdirs(gs);
 if(!isdir(bd)){mkdirs(bd);if(isfile(to)){if(!CopyFileW(W(to),W(join(bd,"GUNE5D.ini")),1)){_wrmdir(W(bd));stop("Your old settings file could not be saved.");}say("Your old settings for this game are kept in %s",bd);}}
 spill(join(J.dest,"GUNE5D.ini"),s,n);spill(to,s,n);say("Settings for the game: %s",to);}
static char*lnkpath(void){char*d=known(&FOLDERID_Desktop);return d?join(d,NAME ".lnk"):0;}
/* start this game in full screen; Dolphin takes that from the command line only and never saves it */
#define START "-b -e \"%s\" -C Dolphin.Display.Fullscreen=True"
static void shortcut(void){char*l=lnkpath();if(!l)return;IShellLinkW*s;IPersistFile*p;if(FAILED(CoCreateInstance(&CLSID_ShellLink,0,CLSCTX_INPROC_SERVER,&IID_IShellLinkW,(void**)&s)))return;IShellLinkW_SetPath(s,W(join(J.dol,"Dolphin.exe")));IShellLinkW_SetArguments(s,W(fmt(START,join(J.dest,ISO))));IShellLinkW_SetWorkingDirectory(s,W(J.dol));IShellLinkW_SetIconLocation(s,W(join(J.dest,"Uninstall.exe")),0);IShellLinkW_SetDescription(s,W(TITLE));
 if(SUCCEEDED(IShellLinkW_QueryInterface(s,&IID_IPersistFile,(void**)&p))){if(SUCCEEDED(IPersistFile_Save(p,W(l),1)))say("Shortcut on the desktop: %s",NAME);IPersistFile_Release(p);}IShellLinkW_Release(s);}
static void reg(HKEY k,const wchar_t*n,const char*v){const wchar_t*w=W(v);RegSetValueExW(k,n,0,REG_SZ,(const BYTE*)w,(DWORD)(wcslen(w)+1)*2);}
static void uninstaller(void){HANDLE h=openself();u8*b=mem(exelen);readat(h,0,b,exelen);CloseHandle(h);spill(join(J.dest,"Uninstall.exe"),b,exelen);char*i=join(J.dest,"setup.ini"),*s=fmt("[places]\r\nDolphin=%s\r\nUser=%s\r\n",J.dol,J.user);spill(i,s,strlen(s));
 size_t n;const u8*r=res("README",&n);spill(join(J.dest,"What this installer does.txt"),r,n);char*sd=join(J.dest,"source");mkdirs(sd);static const char*R[]={"SRC1","SRC2","SRC3"},*F[]={"gauntlet-setup.c","sha256.h","layout.h"};for(int k=0;k<3;k++){r=res(R[k],&n);spill(join(sd,F[k]),r,n);}
 HKEY k;if(!RegCreateKeyExW(HKEY_CURRENT_USER,KEY,0,0,0,KEY_WRITE,0,&k,0)){reg(k,L"DisplayName",TITLE);reg(k,L"DisplayVersion","0.2 test");reg(k,L"Publisher","Fan project");reg(k,L"InstallLocation",J.dest);reg(k,L"DisplayIcon",join(J.dest,"Uninstall.exe"));reg(k,L"UninstallString",fmt("\"%s\"",join(J.dest,"Uninstall.exe")));DWORD o=1;RegSetValueExW(k,L"NoModify",0,REG_DWORD,(BYTE*)&o,4);RegSetValueExW(k,L"NoRepair",0,REG_DWORD,(BYTE*)&o,4);RegCloseKey(k);}}
static u64 texraw(void){u64 s=0;for(int i=0;i<nb;i++)if(bk[i].group&(G_SHARP|G_KHAN))s+=bk[i].r;return s;}
/* is there enough room? The new folder and Dolphin's own folder (textures) can be on different drives. 0, or what to tell the player */
static wchar_t*volume(const char*p){wchar_t*v=calloc(1200,2);if(!GetVolumePathNameW(W(p),v,1200))wcscpy(v,W(p));return v;}
static char*space(void){FILE*f=op(J.game,"rb");u8 h[8]={0};if(f){fread(h,1,8,f);fclose(f);}u64 iso=DISC+225000000ull+(packedgame(h)?1460000000ull:0),tex=!J.tex?0:isfile(join(J.dest,"pictures.txt"))?300000000ull:texraw()*7/10+800000000ull;
 char*u=userdir(J.dol);wchar_t*a=volume(J.dest),*b=volume(u);int one=!_wcsicmp(a,b);u64 fa=room(J.dest),fb=room(u),na=one?iso+tex:iso;
 if(na>fa)return fmt("There is not enough free space on %s\n\nNeeded: %.1f GB\nFree: %.1f GB\n\nMake some room%s%s.",U(a),na/1e9,fa/1e9,!one||tex<=fa?", or press \"Change\" to put the new folder on another drive":"",one&&tex&&iso<=fa?", or leave out the HD textures":"");
 if(!one&&tex>fb)return fmt("There is not enough free space on %s\nThe HD textures go into Dolphin's folder there.\n\nNeeded: %.1f GB\nFree: %.1f GB\n\nMake some room, or leave out the HD textures.",U(b),tex/1e9,fb/1e9);return 0;}
static DWORD WINAPI install(void*x){(void)x;CoInitializeEx(0,COINIT_APARTMENTTHREADED);J.user=userdir(J.dol);mkdirs(J.dest);EnterCriticalSection(&cs);lf=op(join(J.dest,"install log.txt"),"ab");LeaveCriticalSection(&cs);if(!lf)stop("I can't write into the folder %s",J.dest);
 say("Dolphin: %s",J.dol);say("New folder: %s",J.dest);uninstaller();convert();build();if(isfile(join(J.dest,"unpacked.tmp"))){_wremove(W(join(J.dest,"unpacked.tmp")));}settings();if(J.tex)textures();shortcut();say("");say("New to Dolphin? Set up your controller there first: Controllers, then GameCube Controllers.");say("Finished. This list is also in the file 'install log.txt'.");return 0;}
/* after a stop: no half-finished files */
static void cleanup(void){if(fout){fclose(fout);fout=0;}if(tmpname){_wremove(W(tmpname));tmpname=0;}if(J.dest)_wremove(W(join(J.dest,"unpacked.tmp")));if(tlist){fclose(tlist);tlist=0;}}
static void emptytmp(const char*d,int lvl){/* the folder that Dolphin's unpacker made for itself */WIN32_FIND_DATAW w;HANDLE h=FindFirstFileW(W(join(d,"*")),&w);if(h!=INVALID_HANDLE_VALUE){do{if(w.cFileName[0]=='.')continue;char*p=join(d,U(w.cFileName));if(w.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)continue;if(w.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){if(lvl<8)emptytmp(p,lvl+1);}else _wremove(W(p));}while(FindNextFileW(h,&w));FindClose(h);}_wrmdir(W(d));}
static int doinstall(void){done_=0;total_=DISC+430000000ull+(J.models?120000000ull:0)+(J.tex?texraw():0);int ok=guarded(install,0);cleanup();if(J.dest)emptytmp(join(J.dest,"tmp"),0);if(!ok){va_list a;(void)a;say("STOPPED: %s",err);}EnterCriticalSection(&cs);if(lf){fclose(lf);lf=0;}LeaveCriticalSection(&cs);return ok;}

/* ============================================================ taking everything out again */
static char*inival(const char*file,const char*key){size_t n;if(!isfile(file))return 0;char*p=(char*)slurp(file,&n),*l;while((l=nextline(&p)))if(!strncmp(l,key,strlen(key))&&l[strlen(key)]=='=')return _strdup(l+strlen(key)+1);return 0;}
static int same(const char*a,const char*b){if(!isfile(a)||!isfile(b))return 0;size_t n,m;u8*x=slurp(a,&n),*y=slurp(b,&m);return n==m&&!memcmp(x,y,n);}
static DWORD WINAPI removeall(void*v){char*d=v;CoInitializeEx(0,COINIT_APARTMENTTHREADED);char*u=inival(join(d,"setup.ini"),"User");if(!u||!*u)stop("The file setup.ini is missing, so I don't know what belongs to the HD version. Nothing was removed.");char*t=join(u,"Load\\Textures\\GUNE5D"),*lp=join(d,"pictures.txt");
 if(isfile(lp)){size_t n;char*p=(char*)slurp(lp,&n),*l;int k=0;total_=n;while((l=nextline(&p))){step(strlen(l)+1);if(!okpath(l))continue;char*w=fmt("%s\\%s",t,l);for(char*c=w+strlen(t);*c;c++)if(*c=='/')*c='\\';if(!_wremove(W(w)))k++;free(w);}say("%d textures removed",k);}
 for(int i=0;i<6;i++)_wrmdir(W(join(t,TD[i])));_wrmdir(W(t));char*to=join(u,"GameSettings\\GUNE5D.ini"),*bk_=join(d,"backup\\GUNE5D.ini");
 if(same(to,join(d,"GUNE5D.ini"))){if(isfile(bk_)){if(!CopyFileW(W(bk_),W(to),0))stop("Your old settings file could not be put back. It is still in %s\\backup",d);say("Your old settings file is back.");}else _wremove(W(to));_wremove(W(bk_));}else if(isfile(to))say("You changed the settings file, so it stays: %s",to);
 char*l=lnkpath();if(l)_wremove(W(l));static const char*F[]={ISO,"pictures.txt","GUNE5D.ini","setup.ini","install log.txt","What this installer does.txt","source\\gauntlet-setup.c","source\\sha256.h","source\\layout.h","source\\gauntlet-tool.c","source\\setup.nsi","gauntlet-tool.exe","Uninstall.exe"};for(int i=0;i<13;i++){const char*f=join(d,F[i]);for(int k=0;isfile(f)&&_wremove(W(f))&&k<60;k++)Sleep(250);}  /* the program that started this one may still be closing: try for a while */

 _wrmdir(W(join(d,"source")));_wrmdir(W(join(d,"backup")));_wrmdir(W(d));RegDeleteKeyW(HKEY_CURRENT_USER,KEY);if(isdir(d))say("The folder %s still holds files that are not mine, so it stays.",d);say("Done. Your original game, Dolphin and your saved games were not touched.");return 0;}

/* every part of this file is unpacked once and compared with its checksum; nothing is written */
static DWORD WINAPI checkwork(void*x){(void)x;HANDLE h=openself();for(;;){int i=InterlockedIncrement(&nextb)-1;if(i>=nb||failed)break;free(block(h,i));}CloseHandle(h);return 0;}
static DWORD WINAPI checkself(void*x){(void)x;SYSTEM_INFO si;GetSystemInfo(&si);int k=si.dwNumberOfProcessors;if(k>8)k=8;if(k<1)k=1;nextb=0;HANDLE t[8];for(int i=0;i<k;i++)t[i]=CreateThread(0,1<<20,checkwork,0,0,0);WaitForMultipleObjects(k,t,1,INFINITE);if(failed)ExitThread(1);say("%d parts are right",nb);return 0;}

/* ============================================================ packing (only the maker needs this) */
typedef struct{char*file,*name;Z z;int group,kind;}Src;typedef struct{Src*s;int n;int how;}Job;static Job*jb;static int nj;static volatile LONG nextj;static LONG turn;static CONDITION_VARIABLE cv;static HANDLE hout;static u64 opos;static char*ix;static size_t ixn,ixc;static int nblk;
static void ixadd(const char*f,...){va_list a;va_start(a,f);if(ixc-ixn<1000)ix=realloc(ix,ixc=ixc*2+100000);ixn+=vsnprintf(ix+ixn,1000,f,a);va_end(a);}
static void put(const void*p,size_t n){DWORD k;const u8*b=p;while(n){DWORD m=n>1<<26?1<<26:n;if(!WriteFile(hout,b,m,&k,0)||k!=m)stop("The new EXE could not be written. Is the drive full?");b+=m;n-=m;opos+=m;}}
static u8*pngin(const u8*b,size_t n,size_t*z){static const u8 sig[8]={137,80,78,71,13,10,26,10};if(n<57||memcmp(b,sig,8))return 0;size_t p=8,first=0,last=0,cn=0;while(p+12<=n){size_t k=be(b+p);if(p+12+k>n)return 0;if(!memcmp(b+p+4,"IDAT",4)){if(!first)first=p;else if(last!=p)return 0;last=p+12+k;cn+=k;}p+=12+k;}if(!first||p!=n)return 0;
 u8*c=mem(cn);size_t q=0;for(p=first;p<last;p+=12+be(b+p)){memcpy(c+q,b+p+8,be(b+p));q+=be(b+p);}size_t cap=cn*4+65536,got=0;u8*r=mem(cap);z_stream s={0};if(inflateInit(&s)!=Z_OK)stop("There is not enough memory.");s.next_in=c;s.avail_in=cn;int e;do{if(got==cap){r=realloc(r,cap*=2);if(!r)stop("There is not enough memory.");}s.next_out=r+got;s.avail_out=cap-got;e=inflate(&s,Z_NO_FLUSH);got=cap-s.avail_out;}while(e==Z_OK);inflateEnd(&s);free(c);if(e!=Z_STREAM_END){free(r);return 0;}
 u32 a=first,rn=got,sf=n-last;u8*o=mem(12+(size_t)a+rn+sf);memcpy(o,&a,4);memcpy(o+4,b,a);memcpy(o+4+a,&rn,4);memcpy(o+8+a,r,rn);memcpy(o+8+a+rn,&sf,4);memcpy(o+12+a+rn,b+last,sf);free(r);*z=12+(size_t)a+rn+sf;return o;}
static DWORD WINAPI packwork(void*x){(void)x;for(;;){int i=InterlockedIncrement(&nextj)-1;if(i>=nj||failed)break;Job*j=jb+i;size_t n=0,cap=1<<25;u8*r=mem(cap);u32*of=mem(j->n*4),*ln=mem(j->n*4);FILE*f=0;char*cur="";u64 in=0;
  for(int k=0;k<j->n;k++){Src*s=j->s+k;u8*b;size_t m;if(strcmp(cur,s->file)){if(f)fclose(f);f=op(cur=s->file,"rb");if(!f)stop("The file %s is missing.",cur);}
   if(!s->z.name[0]){_fseeki64(f,0,SEEK_END);m=_ftelli64(f);b=mem(m);rd(f,0,b,m);in+=m;}else{u8 h[30];rd(f,s->z.at,h,30);u8*c=mem(s->z.csize);rd(f,(u64)s->z.at+30+le(h+26,2)+le(h+28,2),c,s->z.csize);b=unzip1(c,&s->z);free(c);m=s->z.size;in+=s->z.csize;}
   if(s->kind){size_t q;u8*o=pngin(b,m,&q);if(o){free(b);b=o;m=q;}else s->kind=0;}
   if(j->how==2)while(n%16!=12){if(n==cap)r=realloc(r,cap*=2);r[n++]=0;}while(n+m+64>cap){r=realloc(r,cap*=2);if(!r)stop("There is not enough memory.");}memcpy(r+n,b,m);of[k]=n;ln[k]=m;n+=m;free(b);}
  if(f)fclose(f);char sha[65];shaof(r,n,sha);u8*c=r;size_t cn=n;int how=j->how;if(how){lzma_options_lzma o;lzma_filter fl[2];filt(how,&o,fl);c=mem(n+n/8+4096);cn=0;if(lzma_raw_buffer_encode(fl,0,r,n,c,&cn,n+n/8+4096)!=LZMA_OK)stop("There is not enough memory to pack.");if(cn>=n){free(c);c=r;cn=n;how=0;}}
  EnterCriticalSection(&cs);while(turn!=i&&!failed)SleepConditionVariableCS(&cv,&cs,500);LeaveCriticalSection(&cs);if(failed)break;ixadd("B %llu %u %u %d %s\n",(unsigned long long)opos,(u32)cn,(u32)n,how,sha);for(int k=0;k<j->n;k++)ixadd("F %d %u %u %d %d %s\n",nblk,of[k],ln[k],j->s[k].group,j->s[k].kind,j->s[k].name);nblk++;put(c,cn);
  EnterCriticalSection(&cs);turn++;LeaveCriticalSection(&cs);WakeAllConditionVariable(&cv);step(in);if(c!=r)free(c);free(r);free(of);free(ln);}return 0;}
static void job(Src*s,int n,int how){static int c;if(nj==c)jb=realloc(jb,(c=c*2+256)*sizeof(Job));jb[nj].s=s;jb[nj].n=n;jb[nj++].how=how;}
static void single(const char*dir,const char*nm,int g,int how){Src*s=calloc(1,sizeof(Src));s->file=join(dir,nm);s->name=_strdup(nm);s->group=g;if(!isfile(s->file))stop("The file %s is missing.",s->file);WIN32_FILE_ATTRIBUTE_DATA a;GetFileAttributesExW(W(s->file),GetFileExInfoStandard,&a);total_+=a.nFileSizeLow;job(s,1,how);}
static void zips(const char*dir,const char*list,int g){size_t n;char*p=(char*)slurp(join(dir,list),&n),*l;while((l=nextline(&p))){char a[40],sh[80];if(sscanf(l,"pack %39s %79s",a,sh)!=2)continue;char*zp=join(dir,a);size_t m;u8*b=slurp(zp,&m);char x[65];shaof(b,m,x);if(strcmp(x,sh))stop("The file %s is damaged.",zp);int k;Z*z=zipdir(b,m,0,&k);free(b);Src*s=calloc(k,sizeof(Src));int c=0;for(int i=0;i<k;i++){size_t e=strlen(z[i].name);if(!e||z[i].name[e-1]=='/')continue;if(!okpath(z[i].name))stop("%s: wrong name %s",zp,z[i].name);s[c].file=zp;s[c].name=z[i].name;s[c].z=z[i];s[c].group=g;s[c].kind=!strcmp(z[i].name+e-4,".png");total_+=z[i].csize;c++;}
  u64 lim=g==G_KHAN?12000000:30000000,sum=0;int from=0;for(int i=0;i<c;i++){sum+=s[i].z.size;if(sum>=lim||i==c-1){job(s+from,i+1-from,g==G_KHAN?1:2);from=i+1;sum=0;}}}}
static char*pk_in,*pk_out;
static DWORD WINAPI packall(void*x){(void)x;size_t n;done_=total_=0;say("Collecting the files from %s",pk_in);char*p=(char*)slurp(join(pk_in,"patch.txt"),&n),*l;single(pk_in,"patch.txt",G_BASE,1);while((l=nextline(&p))){char a[40];if(sscanf(l,"part %39s",a)==1)single(pk_in,a,G_BASE,0);}single(pk_in,"heroes.txt",G_MODEL,1);single(pk_in,"heroes.dat",G_MODEL,1);single(pk_in,"monsters.txt",G_MODEL,1);single(pk_in,"monsters1.zip",G_MODEL,0);single(pk_in,"monsters2.zip",G_MODEL,0);single(pk_in,"monsters3.zip",G_MODEL,0);
 zips(pk_in,"files.txt",G_SHARP);if(isfile(join(pk_in,"khan.txt")))zips(pk_in,"khan.txt",G_KHAN);char*tmp=fmt("%s.part",pk_out);char*dd=_strdup(pk_out);*strrchr(dd,'\\')=0;if(room(dd)<(u64)total_)stop("There is not enough free space. The EXE needs up to %.1f GB.",total_/1e9);
 hout=CreateFileW(W(tmp),GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);if(hout==INVALID_HANDLE_VALUE)stop("I can't write %s",tmp);HANDLE h=openself();u8*b=mem(exelen);readat(h,0,b,exelen);CloseHandle(h);put(b,exelen);while(opos%4096)put("",1);
 SYSTEM_INFO si;GetSystemInfo(&si);MEMORYSTATUSEX ms={sizeof ms};GlobalMemoryStatusEx(&ms);int k=si.dwNumberOfProcessors,mm=(int)(ms.ullAvailPhys/700000000);if(k>mm)k=mm;if(k>24)k=24;if(k<1)k=1;say("Packing %.2f GB with %d threads. This takes a few minutes, once",total_/1e9,k);InitializeConditionVariable(&cv);HANDLE t[24];for(int i=0;i<k;i++)t[i]=CreateThread(0,1<<20,packwork,0,0,0);WaitForMultipleObjects(k,t,1,INFINITE);for(int i=0;i<k;i++)CloseHandle(t[i]);if(failed){CloseHandle(hout);_wremove(W(tmp));ExitThread(1);}
 u64 at=opos,z=ixn;char f[FOOT];memcpy(f,"GDLHDPAK",8);memcpy(f+8,&at,8);memcpy(f+16,&z,8);memcpy(f+24,&exelen,8);char x2[65];shaof(ix,ixn,x2);memcpy(f+32,x2,64);put(ix,ixn);put(f,FOOT);CloseHandle(hout);if(opos>=0xffffffffull){_wremove(W(tmp));stop("The EXE is %.2f GB. Windows can't start an EXE of 4 GB or more.",opos/1e9);}
 if(!mv(tmp,pk_out))stop("The finished EXE could not be put in place: %s",pk_out);say("Computing the checksum");FILE*g=op(pk_out,"rb");Sha s;sha_init(&s);while((n=fread(buf,1,BUF,g)))sha_add(&s,buf,n);fclose(g);sha_hex(&s,x2);char*sf=fmt("%s.sha256.txt",pk_out),*nm=strrchr(pk_out,'\\')+1,*o=fmt("%s  %s\r\n",x2,nm);spill(sf,o,strlen(o));say("Testing the finished EXE: it starts once and compares every part");{STARTUPINFOW q={sizeof q};PROCESS_INFORMATION pi;wchar_t cw[2000];wcscpy(cw,W(fmt("\"%s\" /CHECK",pk_out)));if(!CreateProcessW(0,cw,0,0,0,0,0,0,&q,&pi))stop("Windows could not start the finished EXE (error %u).",(unsigned)GetLastError());WaitForSingleObject(pi.hProcess,INFINITE);DWORD e=1;GetExitCodeProcess(pi.hProcess,&e);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);if(e)stop("The finished EXE is damaged. Please make it again.");}
 say("Everything is right.");say("Finished: %s (%.2f GB)",pk_out,opos/1e9);say("SHA-256: %s",x2);return 0;}

/* ============================================================ looking for Dolphin and the game, so that most people only have to press Install */
static DWORD tend;static char*fdol,*fgame;static volatile LONG searching;
static int skipdir(const wchar_t*n){static const wchar_t*S[]={L"Windows",L"$Recycle.Bin",L"System Volume Information",L"ProgramData",L"AppData",L"node_modules",L"Sys",L"User",L"WindowsApps",L"WinSxS",L"Recovery",0};if(n[0]=='.')return 1;for(int i=0;S[i];i++)if(!_wcsicmp(n,S[i]))return 1;return 0;}
static int finddol(const char*d,int depth){if(gooddolphin(d)){fdol=_strdup(d);return 1;}if(!depth||GetTickCount()>tend)return 0;WIN32_FIND_DATAW w;HANDLE h=FindFirstFileW(W(join(d,"*")),&w);if(h==INVALID_HANDLE_VALUE)return 0;int r=0;do if((w.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&!(w.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&!skipdir(w.cFileName)){char*n=U(w.cFileName),*p=join(d,n);free(n);r=finddol(p,depth-1);free(p);}while(!r&&FindNextFileW(h,&w));FindClose(h);return r;}
static int isgame(const char*p){FILE*f=op(p,"rb");if(!f)return 0;static u8 h[0x8020];size_t n=fread(h,1,sizeof h,f);fclose(f);const u8*g=h;if(n<0x440)return 0;if(!memcmp(h,"RVZ\1",4)||!memcmp(h,"WIA\1",4))g=h+0x58;else if(!memcmp(h,"CISO",4)&&n==sizeof h)g=h+0x8000;return!memcmp(g,"GUNE5D",6)&&g[7]==1;}
static int findgame(const char*d,int depth){if(GetTickCount()>tend)return 0;WIN32_FIND_DATAW w;HANDLE h=FindFirstFileW(W(join(d,"*")),&w);if(h==INVALID_HANDLE_VALUE)return 0;int r=0;do{char*n=U(w.cFileName),*p=join(d,n);if(w.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){if(depth&&!(w.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&!skipdir(w.cFileName))r=findgame(p,depth-1);}else{char*l=_strlwr(_strdup(n)),*e=strrchr(l,'.');if(e&&strstr(l,"gauntlet")&&!strstr(l,"hd")&&(!strcmp(e,".iso")||!strcmp(e,".gcm")||!strcmp(e,".rvz")||!strcmp(e,".wia")||!strcmp(e,".ciso"))&&isgame(p)){fgame=_strdup(p);r=1;}free(l);}free(n);free(p);}while(!r&&FindNextFileW(h,&w));FindClose(h);return r;}
static DWORD WINAPI search(void*x){(void)x;fdol=fgame=0;tend=GetTickCount()+9000;char*here=_strdup(self);*strrchr(here,'\\')=0;const GUID*G[]={&FOLDERID_Downloads,&FOLDERID_Desktop,&FOLDERID_Documents,&FOLDERID_ProgramFilesX64,&FOLDERID_LocalAppData};char*k[5];for(int i=0;i<5;i++)k[i]=known(G[i]);char*up=_strdup(here);char*c=strrchr(up,'\\');if(c&&c>up+2)*c=0;
 if(!finddol(here,1)&&!finddol(up,1))for(int i=0;i<4&&!fdol;i++)if(k[i])finddol(k[i],2);if(!fdol&&k[4])finddol(join(k[4],"Programs"),1);DWORD m=GetLogicalDrives();for(int dep=1;dep<=3&&!fdol;dep++)for(int i=2;i<26&&!fdol;i++)if(m>>i&1){char r[4]={'A'+i,':',0};if(GetDriveTypeW(W(fmt("%c:\\",'A'+i)))==DRIVE_FIXED)finddol(r,dep);}
 PostMessageW(win,M_FOUND,1,(LPARAM)fdol);tend=GetTickCount()+15000;if(!findgame(here,1))for(int i=0;i<3&&!fgame;i++)if(k[i])findgame(k[i],1);
 if(!fgame&&fdol){char*ini=join(userdir(fdol),"Config\\Dolphin.ini");FILE*f=op(ini,"rb");if(f){char l[1200];while(!fgame&&fgets(l,sizeof l,f)){char*e=strchr(l,'=');if(strncmp(l,"ISOPath",7)||!isdigit((u8)l[7])||!e)continue;while(*++e==' ');e[strcspn(e,"\r\n")]=0;noslash(e);findgame(e,1);}fclose(f);}}
 PostMessageW(win,M_FOUND,2,(LPARAM)fgame);searching=0;return 0;}

/* ============================================================ the window */
enum{I_DOL=100,I_BDOL,I_SDOL,I_GAME,I_BGAME,I_SGAME,I_DEST,I_BDEST,I_TEX,I_UNL,I_GO,I_CLOSE,I_GET,I_READ,I_PLAY,I_OPEN};
static HWND C[32];static int nc;static HFONT fn,fb,ft,fs;static int dpi=96;static HBRUSH white;static int page,busy,okd,okg,mode_;static char*udir;enum{INSTALL,UNINSTALL,PACK};
static int S(int v){return MulDiv(v,dpi,96);}
static HFONT font(int px,int bold);
static HWND ctl(const wchar_t*c,const char*t,DWORD st,int x,int y,int w,int h,int id,HFONT f){if(!wcscmp(c,L"SysLink"))f=font(13,0);  /* a link may delete its font when it goes away: it gets one of its own */
 HWND k=CreateWindowExW(c[0]=='E'?WS_EX_CLIENTEDGE:0,c,W(t),WS_CHILD|WS_VISIBLE|st,S(x),S(y),S(w),S(h),win,(HMENU)(INT_PTR)id,GetModuleHandleW(0),0);SendMessageW(k,WM_SETFONT,(WPARAM)f,1);C[nc++]=k;return k;}
static char*text(int id){HWND h=GetDlgItem(win,id);int n=GetWindowTextLengthW(h);wchar_t*w=calloc(n+2,2);GetWindowTextW(h,w,n+1);char*s=U(w);free(w);char*a=s;while(*a==' '||*a=='"')a++;size_t m=strlen(a);while(m&&(a[m-1]==' '||a[m-1]=='"'))a[--m]=0;noslash(a);return a;}
static void put_(int id,const char*s){SetWindowTextW(GetDlgItem(win,id),W(s));}
static int good[200];static void status(int id,int ok,const char*s){good[id]=ok;put_(id,s);InvalidateRect(GetDlgItem(win,id),0,1);}
static void ready(void){HWND g=GetDlgItem(win,I_GO);int on=okd&&okg;if(on&&!IsWindowEnabled(g)){EnableWindow(g,1);SetFocus(g);}else EnableWindow(g,on);}
static char*mydest;  /* a folder the player chose himself */
static void see_dol(void){char*d=text(I_DOL);if(!*d){okd=0;status(I_SDOL,0,"Press Browse and choose Dolphin.exe.");}else{size_t n=strlen(d);if(n>12&&!_stricmp(d+n-12,"\\Dolphin.exe")){d[n-12]=0;put_(I_DOL,d);}okd=gooddolphin(d);if(!okd)status(I_SDOL,2,"This is not Dolphin. Press Browse and choose Dolphin.exe.");else{status(I_SDOL,1,isfile(join(d,"DolphinTool.exe"))?"Dolphin found.":"Dolphin found, but it is an old one. Please update it if the game looks wrong.");put_(I_DEST,mydest?mydest:destfor(d));}}ready();}
static void see_game(void){char*g=text(I_GAME);if(!*g){okg=0;status(I_SGAME,0,"Your own copy, GameCube, USA version. It is only read, never changed.");}else{SetCursor(LoadCursor(0,IDC_WAIT));okg=guarded(checkgame,g);if(okg)status(I_SGAME,1,"This is the right game. It is only read, never changed.");else status(I_SGAME,2,err);}ready();}
static void header(HDC d,RECT*r){int h=S(84);TRIVERTEX v[2]={{0,0,0x1a00,0x1200,0x1400,0},{r->right,h,0x5200,0x1400,0x1600,0}};GRADIENT_RECT g={0,1};GradientFill(d,v,2,&g,1,GRADIENT_FILL_RECT_H);HICON i=LoadImageW(GetModuleHandleW(0),MAKEINTRESOURCEW(1),IMAGE_ICON,S(52),S(52),0);DrawIconEx(d,S(18),S(16),i,S(52),S(52),0,0,DI_NORMAL);DestroyIcon(i);SetBkMode(d,TRANSPARENT);SelectObject(d,ft);SetTextColor(d,RGB(236,200,120));TextOutW(d,S(84),S(14),W(TITLE),wcslen(W(TITLE)));SelectObject(d,fn);SetTextColor(d,RGB(230,220,214));
 const char*s=mode_==INSTALL?"Makes an HD version from your own copy of the game.":mode_==UNINSTALL?"Takes the HD version off this PC.":"Puts everything into one EXE.";TextOutW(d,S(86),S(50),W(s),wcslen(W(s)));}
static void wipe(void){for(int i=0;i<nc;i++)DestroyWindow(C[i]);nc=0;hlog=hbar=0;}
static void pg_start(void){wipe();page=0;int x=24,w=572;ctl(L"STATIC","1.  Where is Dolphin?",0,x,100,300,20,0,fb);ctl(L"SysLink","<a>I don't have Dolphin yet</a>",WS_TABSTOP,x+w-150,101,150,20,I_GET,fn);ctl(L"EDIT","",WS_TABSTOP|ES_AUTOHSCROLL,x,124,w-104,25,I_DOL,fn);ctl(L"BUTTON","Browse...",WS_TABSTOP,x+w-96,123,96,27,I_BDOL,fn);ctl(L"STATIC","Looking for it...",SS_NOPREFIX,x,153,w,18,I_SDOL,fs);
 ctl(L"STATIC","2.  Where is your original game?",0,x,184,300,20,0,fb);ctl(L"EDIT","",WS_TABSTOP|ES_AUTOHSCROLL,x,208,w-104,25,I_GAME,fn);ctl(L"BUTTON","Browse...",WS_TABSTOP,x+w-96,207,96,27,I_BGAME,fn);ctl(L"STATIC","Looking for it...",SS_NOPREFIX,x,237,w,34,I_SGAME,fs);
 ctl(L"STATIC","The HD game gets a new folder of its own:",0,x,278,300,18,0,fn);ctl(L"SysLink","<a>Change</a>",WS_TABSTOP,x+w-46,278,46,18,I_BDEST,fn);ctl(L"STATIC","Inside your Dolphin folder",SS_NOPREFIX|SS_PATHELLIPSIS,x,297,w,18,I_DEST,fs);
 HWND h=ctl(L"BUTTON","HD textures (with Danny Khan's pack)",BS_AUTOCHECKBOX|WS_TABSTOP,x,326,400,20,I_TEX,fn);SendMessageW(h,BM_SETCHECK,1,0);h=ctl(L"BUTTON","All secret characters unlocked from the start",BS_AUTOCHECKBOX|WS_TABSTOP,x,349,400,20,I_UNL,fn);SendMessageW(h,BM_SETCHECK,1,0);
 ctl(L"SysLink","<a>What does this do to my PC?</a>",WS_TABSTOP,x,392,230,20,I_READ,fn);ctl(L"BUTTON","Install",WS_TABSTOP|BS_DEFPUSHBUTTON|WS_DISABLED,x+w-232,384,130,34,I_GO,fb);ctl(L"BUTTON","Cancel",WS_TABSTOP,x+w-94,384,94,34,I_CLOSE,fn);}
static void pg_work(const char*t){wipe();page=1;good[I_SDOL]=0;int x=24,w=572;ctl(L"STATIC",t,0,x,98,w,20,I_SDOL,fb);good[I_SDOL]=0;hbar=ctl(PROGRESS_CLASSW,"",0,x,124,w,18,0,fn);SendMessageW(hbar,PBM_SETRANGE32,0,1000);hlog=ctl(L"EDIT","",ES_MULTILINE|ES_READONLY|WS_VSCROLL|ES_AUTOVSCROLL,x,152,w,220,0,fs);SendMessageW(hlog,EM_SETLIMITTEXT,1<<20,0);ctl(L"BUTTON","Cancel",WS_TABSTOP,x+w-94,384,94,34,I_CLOSE,fn);SetTimer(win,1,150,0);}
static DWORD WINAPI worker(void*x){(void)x;int ok;if(mode_==INSTALL)ok=doinstall();else{ok=guarded(mode_==PACK?packall:removeall,udir);if(!ok)say("STOPPED: %s",err);}PostMessageW(win,M_END,ok,0);return 0;}
static void go(void){busy=1;CloseHandle(CreateThread(0,1<<20,worker,0,0,0));}
static int msg(const char*t,UINT f){wchar_t a[1500];MultiByteToWideChar(CP_UTF8,0,t,-1,a,1500);return MessageBoxW(win,a,W(TITLE),f);}
static void begin(void){see_dol();see_game();if(!okd||!okg)return;J.dol=text(I_DOL);J.game=text(I_GAME);J.dest=text(I_DEST);J.models=1;J.tex=IsDlgButtonChecked(win,I_TEX);J.unlock=IsDlgButtonChecked(win,I_UNL);
 while(running())if(msg("Please close Dolphin first, then press Retry.",MB_RETRYCANCEL|MB_ICONINFORMATION)==IDCANCEL)return;char*w=space();if(w){msg(w,MB_ICONWARNING);return;}
 pg_work("Installing. This takes a few minutes.");go();}
static char*pick(int folder,const char*title){IFileOpenDialog*d;char*r=0;if(FAILED(CoCreateInstance(&CLSID_FileOpenDialog,0,CLSCTX_INPROC_SERVER,&IID_IFileOpenDialog,(void**)&d)))return 0;IFileOpenDialog_SetTitle(d,W(title));DWORD o;IFileOpenDialog_GetOptions(d,&o);IFileOpenDialog_SetOptions(d,o|FOS_FORCEFILESYSTEM|(folder==1?FOS_PICKFOLDERS:FOS_FILEMUSTEXIST));if(folder==2){COMDLG_FILTERSPEC f[]={{L"Dolphin",L"Dolphin.exe"}};IFileOpenDialog_SetFileTypes(d,1,f);}if(!folder){COMDLG_FILTERSPEC f[]={{L"GameCube games",L"*.iso;*.gcm;*.rvz;*.wia;*.gcz;*.ciso"},{L"All files",L"*.*"}};IFileOpenDialog_SetFileTypes(d,2,f);}
 if(SUCCEEDED(IFileOpenDialog_Show(d,win))){IShellItem*i;if(SUCCEEDED(IFileOpenDialog_GetResult(d,&i))){PWSTR w;if(SUCCEEDED(IShellItem_GetDisplayName(i,SIGDN_FILESYSPATH,&w))){r=U(w);CoTaskMemFree(w);}IShellItem_Release(i);}}IFileOpenDialog_Release(d);return r;}
static LRESULT CALLBACK rproc(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_SIZE)MoveWindow(GetWindow(h,GW_CHILD),0,0,LOWORD(l),HIWORD(l),1);if(m==WM_CTLCOLORSTATIC){SetBkColor((HDC)w,RGB(255,255,255));return(LRESULT)white;}return DefWindowProcW(h,m,w,l);}
static void readme(void){size_t n;const u8*r=res("README",&n);char*s=calloc(n+1,1);memcpy(s,r,n);wchar_t*w=calloc(n+1,2);MultiByteToWideChar(CP_UTF8,0,s,-1,w,n+1);static int once;if(!once){WNDCLASSW c={0};c.lpfnWndProc=rproc;c.hInstance=GetModuleHandleW(0);c.lpszClassName=L"GDLHDText";c.hCursor=LoadCursor(0,IDC_ARROW);c.hIcon=LoadIconW(c.hInstance,MAKEINTRESOURCEW(1));RegisterClassW(&c);once=1;}
 HWND h=CreateWindowExW(0,L"GDLHDText",L"What this installer does",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,S(640),S(620),win,0,GetModuleHandleW(0),0);HWND e=CreateWindowExW(0,L"EDIT",w,WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_READONLY|WS_VSCROLL,0,0,10,10,h,0,GetModuleHandleW(0),0);SendMessageW(e,WM_SETFONT,(WPARAM)fn,0);SendMessageW(e,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELONG(S(14),S(14)));ShowWindow(h,SW_SHOW);}
static void ending(int ok){busy=0;KillTimer(win,1);SendMessageW(hbar,PBM_SETPOS,ok?1000:0,0);DestroyWindow(GetDlgItem(win,I_CLOSE));int x=24,w=572;if(ok&&mode_==INSTALL){status(I_SDOL,1,"Ready to play! There is a shortcut on your desktop.");ctl(L"BUTTON","Play now",WS_TABSTOP|BS_DEFPUSHBUTTON,x+w-232,384,130,34,I_PLAY,fb);ctl(L"BUTTON","Open the folder",WS_TABSTOP,x,384,130,34,I_OPEN,fn);}
 else if(ok&&mode_==PACK){status(I_SDOL,1,"The installer is ready.");ctl(L"BUTTON","Start it",WS_TABSTOP|BS_DEFPUSHBUTTON,x+w-232,384,130,34,I_PLAY,fb);ctl(L"BUTTON","Open the folder",WS_TABSTOP,x,384,130,34,I_OPEN,fn);}
 else if(ok)status(I_SDOL,1,"The HD version was removed.");else status(I_SDOL,2,mode_==INSTALL?"It did not work. Your original game was not changed. The reason is in the last line.":"It did not work. The reason is in the last line.");ctl(L"BUTTON","Close",WS_TABSTOP,x+w-94,384,94,34,I_CLOSE,fn);SetFocus(GetDlgItem(win,ok&&mode_!=UNINSTALL?I_PLAY:I_CLOSE));if(quiet)DestroyWindow(win);}
static void look(void){if(!InterlockedExchange(&searching,1))CloseHandle(CreateThread(0,1<<20,search,0,0,0));}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){switch(m){
 case WM_PAINT:{PAINTSTRUCT p;HDC d=BeginPaint(h,&p);RECT r;GetClientRect(h,&r);header(d,&r);EndPaint(h,&p);return 0;}
 case WM_CTLCOLORSTATIC:{int id=GetDlgCtrlID((HWND)l);SetBkColor((HDC)w,RGB(255,255,255));if(id>=100&&id<200&&(id==I_SDOL||id==I_SGAME))SetTextColor((HDC)w,good[id]==1?RGB(16,120,40):good[id]==2?RGB(178,32,24):page==1?0:RGB(90,90,90));else if(id==I_DEST)SetTextColor((HDC)w,RGB(90,90,90));return(LRESULT)white;}
 case M_LINE:{char*s=(char*)l;if(hlog){int n=GetWindowTextLengthW(hlog);SendMessageW(hlog,EM_SETSEL,n,n);wchar_t a[2600];MultiByteToWideChar(CP_UTF8,0,s,-1,a,2500);wcscat(a,L"\r\n");SendMessageW(hlog,EM_REPLACESEL,0,(LPARAM)a);}free(s);return 0;}
 case M_FOUND:if(page==0&&mode_==INSTALL){if(w==1&&!*text(I_DOL)){if(l)put_(I_DOL,(char*)l);see_dol();}if(w==2&&!*text(I_GAME)){if(l)put_(I_GAME,(char*)l);see_game();}}return 0;
 case M_END:ending((int)w);return 0;
 case WM_ACTIVATEAPP:if(w&&page==0&&mode_==INSTALL&&nc&&!searching&&(!*text(I_DOL)||!*text(I_GAME)))look();break;  /* back from the download page: look again */
 case DM_GETDEFID:{int id=GetDlgItem(h,I_GO)?I_GO:GetDlgItem(h,I_PLAY)?I_PLAY:I_CLOSE;return MAKELONG(id,DC_HASDEFID);}
 case WM_TIMER:if(hbar&&total_)SendMessageW(hbar,PBM_SETPOS,(WPARAM)(done_*1000/total_>995?995:done_*1000/total_),0);return 0;
 case WM_NOTIFY:{NMHDR*n=(NMHDR*)l;if(n->code==NM_CLICK||n->code==NM_RETURN){if(n->idFrom==I_GET)ShellExecuteW(h,L"open",L"https://dolphin-emu.org/download/",0,0,SW_SHOW);if(n->idFrom==I_READ)readme();if(n->idFrom==I_BDEST){char*p=pick(1,"Where should the new folder go?");if(p){noslash(p);mydest=newfolder(p);put_(I_DEST,mydest);}}}return 0;}
 case WM_COMMAND:switch(LOWORD(w)){
  case I_DOL:if(HIWORD(w)==EN_KILLFOCUS&&*text(I_DOL))see_dol();break;case I_GAME:if(HIWORD(w)==EN_KILLFOCUS&&*text(I_GAME))see_game();if(HIWORD(w)==EN_CHANGE&&!okg)EnableWindow(GetDlgItem(h,I_GO),okd&&*text(I_GAME));break;
  case I_BDOL:{char*p=pick(2,"Choose Dolphin.exe");if(p){noslash(p);put_(I_DOL,p);see_dol();}break;}case I_BGAME:{char*p=pick(0,"Choose your original game");if(p){put_(I_GAME,p);see_game();}break;}
  case I_GO:begin();break;case I_PLAY:{if(mode_==PACK){ShellExecuteW(h,L"open",W(pk_out),0,0,SW_SHOW);DestroyWindow(h);break;}char*l2=lnkpath();if(!l2||(INT_PTR)ShellExecuteW(h,L"open",W(l2),0,0,SW_SHOW)<33)ShellExecuteW(h,L"open",W(join(J.dol,"Dolphin.exe")),W(fmt(START,join(J.dest,ISO))),W(J.dol),SW_SHOW);DestroyWindow(h);break;}case I_OPEN:if(mode_==PACK)ShellExecuteW(h,L"open",L"explorer.exe",W(fmt("/select,\"%s\"",pk_out)),0,SW_SHOW);else ShellExecuteW(h,L"open",W(J.dest),0,0,SW_SHOW);break;case I_CLOSE:case IDCANCEL:SendMessageW(h,WM_CLOSE,0,0);break;}return 0;
 case WM_CLOSE:if(busy&&mode_!=UNINSTALL){if(msg("Stop now?\n\nWhat is already there can be removed with Uninstall.exe in the new folder.",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;if(busy){EnterCriticalSection(&cs);if(!failed){strcpy(err,"You pressed Cancel.");failed=1;}LeaveCriticalSection(&cs);Sleep(300);cleanup();}}else if(busy)return 0;DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcW(h,m,w,l);}
static HFONT font(int px,int bold){return CreateFontW(-S(px),0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");}
static void window(void){INITCOMMONCONTROLSEX ic={sizeof ic,ICC_STANDARD_CLASSES|ICC_LINK_CLASS|ICC_PROGRESS_CLASS};InitCommonControlsEx(&ic);HDC d=GetDC(0);dpi=GetDeviceCaps(d,LOGPIXELSX);ReleaseDC(0,d);fn=font(13,0);fb=font(14,1);ft=font(26,1);fs=font(12,0);white=CreateSolidBrush(RGB(255,255,255));
 WNDCLASSW c={0};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(0);c.lpszClassName=L"GDLHDSetup";c.hCursor=LoadCursor(0,IDC_ARROW);c.hIcon=LoadIconW(c.hInstance,MAKEINTRESOURCEW(1));c.hbrBackground=white;RegisterClassW(&c);RECT r={0,0,S(620),S(434)};DWORD st=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;AdjustWindowRect(&r,st,0);int w=r.right-r.left,h=r.bottom-r.top;
 win=CreateWindowExW(WS_EX_CONTROLPARENT,L"GDLHDSetup",W(mode_==UNINSTALL?TITLE " - Uninstall":TITLE),st,(GetSystemMetrics(SM_CXSCREEN)-w)/2,(GetSystemMetrics(SM_CYSCREEN)-h)/2,w,h,0,0,c.hInstance,0);}
static void loop(void){MSG m;while(GetMessageW(&m,0,0,0)>0)if(!IsDialogMessageW(win,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
static char*arg(int c,wchar_t**v,const char*n){for(int i=1;i<c;i++){char*s=U(v[i]);if(!_strnicmp(s,n,strlen(n)))return s+strlen(n);}return 0;}
static int away(wchar_t*me,char*here,const char*how){wchar_t t[600];GetTempPathW(400,t);wcscat(t,L"gauntlet-hd-uninstall.exe");CopyFileW(me,t,0);return(INT_PTR)ShellExecuteW(0,L"open",t,W(fmt("%s \"%s\"",how,here)),0,SW_SHOW)>32?0:1;}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE q,PWSTR cl,int sh){(void)h;(void)q;(void)cl;(void)sh;InitializeCriticalSection(&cs);CoInitializeEx(0,COINIT_APARTMENTTHREADED);int c;wchar_t**v=CommandLineToArgvW(GetCommandLineW(),&c);wchar_t me[1200];GetModuleFileNameW(0,me,1200);strcpy(self,U(me));char*here=_strdup(self);*strrchr(here,'\\')=0;char*a;
 if(!guarded(openpack,0)){if(!arg(c,v,"/S"))msg(err,MB_ICONERROR);return 9;}
 /* without windows */
 if((a=arg(c,v,"/LOG=")))lf=op(a,"wb");
 if(c>=4&&!wcscmp(v[1],L"/PACK")){pk_in=U(v[2]);pk_out=U(v[3]);int ok=guarded(packall,0);if(!ok)say("STOPPED: %s",err);return ok?0:1;}
 if(c>=2&&!wcscmp(v[1],L"/CHECK"))return havepack&&guarded(checkself,0)?0:9;
 if(arg(c,v,"/S")){if(isfile(join(here,"setup.ini"))&&!havepack)return away(me,here,"/REMOVES");if(!havepack)return 8;J.dol=arg(c,v,"/DOLPHIN=");J.game=arg(c,v,"/GAME=");if(!J.dol||!J.game||!gooddolphin(J.dol))return 7;J.dest=arg(c,v,"/DEST=");if(!J.dest)J.dest=destfor(J.dol);J.models=!arg(c,v,"/NOMODELS");J.tex=!arg(c,v,"/NOTEX");J.unlock=!arg(c,v,"/NOUNLOCK");char*g=J.game;if(!guarded(checkgame,g)){say("STOPPED: %s",err);return 3;}if((a=space())){say("%s",a);return 6;}return doinstall()?0:4;}
 /* uninstall: a copy in the temporary folder does the work, because a running program can't remove itself */
 if(c==3&&!wcscmp(v[1],L"/REMOVES"))return guarded(removeall,U(v[2]))?0:1;
 if(c==3&&!wcscmp(v[1],L"/REMOVE")){mode_=UNINSTALL;udir=U(v[2]);window();if(msg("Remove the HD version of the game?\n\nYour original game, Dolphin and your saved games stay.",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;while(running())if(msg("Please close Dolphin first, then press Retry.",MB_RETRYCANCEL)==IDCANCEL)return 0;ShowWindow(win,SW_SHOW);pg_work("Removing the HD version");go();loop();return 0;}
 if(!havepack&&isfile(join(here,"setup.ini")))return away(me,here,"/REMOVE");
 if(!havepack){if(!isfile(join(here,"data\\patch.txt"))){msg("This installer is not complete. Please download it again.",MB_ICONERROR);return 9;}mode_=PACK;pk_in=join(here,"data");pk_out=join(here,NAME " Setup.exe");window();ShowWindow(win,SW_SHOW);pg_work("Putting everything into one EXE. This takes a few minutes, once.");go();loop();return 0;}
 mode_=INSTALL;window();pg_start();ShowWindow(win,SW_SHOW);look();loop();return 0;}
