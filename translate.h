#include <winhttp.h>
#include <mmsystem.h>
#include "json.h"
#define MAXT 2000
static const wchar_t *LN[]={L"Tiếng Anh",L"Tiếng Việt",L"Tiếng Trung",L"Tiếng Nhật",L"Tiếng Hàn",L"Tiếng Pháp",L"Tiếng Đức",L"Tiếng Nga",L"Tiếng Tây Ban Nha"};
static const wchar_t *LC[]={L"en",L"vi",L"zh-CN",L"ja",L"ko",L"fr",L"de",L"ru",L"es"};
#define NL 9
static CRITICAL_SECTION cs;
static HWND target, mainwnd; static volatile LONG busy;

static void say(void){
  wchar_t p[MAX_PATH+16]; GetModuleFileNameW(0,p,MAX_PATH);
  wchar_t *s=wcsrchr(p,L'\\'); if(s) wcscpy(s+1,L"dichxong.wav");
  if(GetFileAttributesW(p)!=INVALID_FILE_ATTRIBUTES && PlaySoundW(p,0,SND_FILENAME|SND_ASYNC|SND_NODEFAULT)) return;
  PlaySoundW(L"DONE",GetModuleHandleW(0),SND_RESOURCE|SND_ASYNC);
}
static int translate_raw(const wchar_t *src,const wchar_t *lang,wchar_t *out){
  /* bộ nhớ chỉ cấp khi đang dịch, xong là trả lại */
  char *u8=malloc(MAXT*3+1), *res=malloc(32768); wchar_t *url=malloc((MAXT*9+100)*2), *wres=malloc(32768*2);
  DWORD len=0,got=0,code=0,sz=4; out[0]=0;
  if(u8&&res&&url&&wres&&WideCharToMultiByte(CP_UTF8,0,src,-1,u8,MAXT*3+1,0,0)){
    int n=wsprintfW(url,L"/translate_a/single?client=gtx&sl=auto&dt=t&tl=%s&q=",lang);
    for(unsigned char *p=(void*)u8;*p;p++) n+=wsprintfW(url+n,L"%%%02X",*p);
    HINTERNET s=WinHttpOpen(L"STKey",0,0,0,0), c=WinHttpConnect(s,L"translate.googleapis.com",443,0);
    HINTERNET r=WinHttpOpenRequest(c,L"GET",url,0,0,0,WINHTTP_FLAG_SECURE);
    WinHttpSetTimeouts(r,5000,5000,5000,8000);
    if(WinHttpSendRequest(r,0,0,0,0,0,0) && WinHttpReceiveResponse(r,0)){
      WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&code,&sz,0);
      while(len<32767 && WinHttpReadData(r,res+len,32767-len,&got) && got) len+=got;
    }
    WinHttpCloseHandle(r); WinHttpCloseHandle(c); WinHttpCloseHandle(s);
    res[len]=0;
    if(code==200 && MultiByteToWideChar(CP_UTF8,0,res,-1,wres,32768)) parse(wres,out,MAXT*4);
  }
  free(u8); free(res); free(url); free(wres);
  return out[0]!=0;
}
static int translate(const wchar_t *s,const wchar_t *l,wchar_t *o){
  EnterCriticalSection(&cs); int r=translate_raw(s,l,o); LeaveCriticalSection(&cs); return r;
}
static void combo(WORD mod,WORD key){
  INPUT in[4]={0};
  WORD k[4]={mod,key,key,mod};
  for(int i=0;i<4;i++){ in[i].type=1; in[i].ki.wVk=k[i]; in[i].ki.dwFlags=(i>1?2:0)|(k[i]==VK_HOME?1:0); }
  SendInput(4,in,sizeof(INPUT));
}
static int openclip(void){ for(int i=0;i<20;i++){ if(OpenClipboard(0)) return 1; Sleep(15); } return 0; }
static void setclip(const wchar_t *s){
  if(!openclip()) return;
  EmptyClipboard();
  if(s){ size_t b=(wcslen(s)+1)*2; HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,b);
    memcpy(GlobalLock(g),s,b); GlobalUnlock(g); SetClipboardData(CF_UNICODETEXT,g); }
  CloseClipboard();
}
static wchar_t *getclip(void){
  wchar_t *r=0;
  if(!openclip()) return 0;
  HANDLE h=GetClipboardData(CF_UNICODETEXT);
  if(h){ wchar_t *p=GlobalLock(h); if(p){ r=_wcsdup(p); GlobalUnlock(h); } }
  CloseClipboard();
  return r;
}
static void logadd(const wchar_t *a,const wchar_t *b);
static DWORD WINAPI job(LPVOID arg){
  wchar_t *out=malloc(MAXT*4*2);
  SetForegroundWindow(target);
  while((GetAsyncKeyState(VK_MENU)|GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_SHIFT))&0x8000) Sleep(20);
  Sleep(80);
  wchar_t *old=getclip(), *src;
  setclip(0); combo(VK_CONTROL,'C'); Sleep(150);
  src=getclip();
  if(!src){ combo(VK_SHIFT,VK_HOME); Sleep(60); combo(VK_CONTROL,'C'); Sleep(150); src=getclip(); }
  if(src && *src && wcslen(src)<MAXT && translate(src,LC[(INT_PTR)arg],out)){
    logadd(src,out); setclip(out); say(); PostMessageW(mainwnd,WM_APP+2,0,0);
    free(old); free(src); free(out); busy=0; return 0;
  } else MessageBoxW(0,L"Không dịch được. Kiểm tra mạng, hoặc chọn đoạn ngắn hơn.",L"STKey",MB_ICONWARNING|MB_TOPMOST);
  setclip(old); free(old); free(src); free(out);
  busy=0; return 0;
}
static void showlangs(HWND h){
  if(busy) return;
  target=GetForegroundWindow();
  HMENU m=CreatePopupMenu(); POINT p; GetCursorPos(&p);
  for(int i=0;i<NL;i++){ wchar_t t[64]; _snwprintf(t,64,L"%ls\tAlt+%d",LN[i],i+1); AppendMenuW(m,0,i+1,t); }
  SetForegroundWindow(h);
  int id=TrackPopupMenu(m,TPM_RETURNCMD,p.x,p.y,0,h,0); DestroyMenu(m);
  if(id){ busy=1; CloseHandle(CreateThread(0,0,job,(LPVOID)(INT_PTR)(id-1),0,0)); }
  else SetForegroundWindow(target);
}
static void quick(int i){
  if(busy||i<0||i>=NL) return;
  target=GetForegroundWindow(); busy=1;
  CloseHandle(CreateThread(0,0,job,(LPVOID)(INT_PTR)i,0,0));
}
