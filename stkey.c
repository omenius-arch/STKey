#include <windows.h>
#include <shellapi.h>
#include <stdlib.h>
#include "engine.h"
#include "translate.h"
#include "ocr.h"
static void toast(const wchar_t *s,int ms);
#include "gui.h"
static Word w; static int on=1,vni=0; static NOTIFYICONDATAW nid;
#define RUNKEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
static void reset(void){ ZeroMemory(&w,sizeof w); }

static HWND pop; static const wchar_t *msg1; static int alpha, ph=72;
static void text(HDC d,const wchar_t *s,int y,int size,int bold,COLORREF c){
  HFONT f=CreateFontW(-size,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
  HGDIOBJ old=SelectObject(d,f); SetTextColor(d,c); TextOutW(d,72,y,s,wcslen(s));
  SelectObject(d,old); DeleteObject(f);
}
static int body(HDC d,int calc){
  HFONT f=CreateFontW(-16,0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
  HGDIOBJ old=SelectObject(d,f); RECT r={72,34,268,calc?34:ph-10};
  SetTextColor(d,RGB(255,255,255));
  DrawTextW(d,msg1,-1,&r,DT_WORDBREAK|DT_NOPREFIX|(calc?DT_CALCRECT:DT_END_ELLIPSIS));
  SelectObject(d,old); DeleteObject(f); return r.bottom;
}
static LRESULT CALLBACK popproc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  if(m!=WM_PAINT) return DefWindowProcW(h,m,wp,lp);
  PAINTSTRUCT ps; HDC d=BeginPaint(h,&ps);
  RECT r={0,0,280,ph}, bar={0,0,5,ph};
  HBRUSH bg=CreateSolidBrush(RGB(30,32,40)), ac=CreateSolidBrush(on?RGB(230,57,70):RGB(120,135,160));
  FillRect(d,&r,bg); FillRect(d,&bar,ac);
  HICON ic=LoadImageW(GetModuleHandleW(0),MAKEINTRESOURCEW(on?1:2),IMAGE_ICON,40,40,0);
  DrawIconEx(d,20,16,ic,40,40,0,0,DI_NORMAL); DestroyIcon(ic);
  SetBkMode(d,TRANSPARENT);
  text(d,L"STKey",14,13,0,RGB(150,156,170)); body(d,0);
  DeleteObject(bg); DeleteObject(ac); EndPaint(h,&ps); return 0;
}
static void toast(const wchar_t *s,int ms){
  RECT r; SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0);
  if(!pop){
    WNDCLASSW wc={0}; wc.lpfnWndProc=popproc; wc.hInstance=GetModuleHandleW(0); wc.lpszClassName=L"STKeyPop"; RegisterClassW(&wc);
    pop=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED,L"STKeyPop",0,WS_POPUP,0,0,280,72,0,0,wc.hInstance,0);
  }
  msg1=s; alpha=245; KillTimer(mainwnd,2);
  HDC d=GetDC(pop); ph=body(d,1)+14; ReleaseDC(pop,d);
  if(ph<72) ph=72; if(ph>320) ph=320;
  SetWindowRgn(pop,CreateRoundRectRgn(0,0,281,ph+1,16,16),0);
  SetLayeredWindowAttributes(pop,0,alpha,LWA_ALPHA);
  SetWindowPos(pop,HWND_TOPMOST,r.right-296,r.bottom-ph-16,280,ph,SWP_NOACTIVATE|SWP_SHOWWINDOW);
  InvalidateRect(pop,0,1); SetTimer(mainwnd,1,ms,0);
}
static void tray(DWORD msg){
  if(msg==NIM_MODIFY) toast(on?L"Tiếng Việt":L"English",1000);
  if(nid.hIcon) DestroyIcon(nid.hIcon);
  nid.hIcon=LoadImageW(GetModuleHandleW(0),MAKEINTRESOURCEW(on?1:2),IMAGE_ICON,16,16,0);
  Shell_NotifyIconW(msg,&nid);
}
static void emit(int backs,const wchar_t *s){
  INPUT in[4*MAXW]={0}; int n=0;
  for(int i=0;i<backs*2;i++,n++){ in[n].type=1; in[n].ki.wVk=VK_BACK; in[n].ki.dwFlags=i&1?2:0; }
  for(;*s;s++) for(int u=0;u<2;u++,n++){ in[n].type=1; in[n].ki.wScan=*s; in[n].ki.dwFlags=4|(u?2:0); }
  SendInput(n,in,sizeof(INPUT));
}
#define DOWN(v) (GetAsyncKeyState(v)&0x8000)
static void nomenu(void){ keybd_event(0xE8,0,0,0); keybd_event(0xE8,0,2,0); }
static LRESULT CALLBACK kb(int code,WPARAM wp,LPARAM lp){
  KBDLLHOOKSTRUCT *k=(void*)lp; DWORD v=k->vkCode;
  if(code!=0 || (wp!=WM_KEYDOWN&&wp!=WM_SYSKEYDOWN) || (k->flags&LLKHF_INJECTED)) goto pass;
  if(v=='Z' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); on=!on; reset(); tray(NIM_MODIFY); return 1; }
  if(v=='X' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); reset(); PostMessageW(mainwnd,WM_APP+1,0,0); return 1; }
  if(v>='1'&&v<='9' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); reset(); PostMessageW(mainwnd,WM_APP+6,v-'1',0); return 1; }
  if(v=='C' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); reset(); PostMessageW(mainwnd,WM_APP+8,0,0); return 1; }
  if(v=='H' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); reset(); PostMessageW(mainwnd,WM_APP+9,0,0); return 1; }
  if(v=='E' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); reset(); PostMessageW(mainwnd,WM_APP+10,0,0); return 1; }
  if(v=='G' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); reset(); PostMessageW(mainwnd,WM_APP+7,0,0); return 1; }
  if(v=='S' && (k->flags&LLKHF_ALTDOWN) && !DOWN(VK_CONTROL)){ nomenu(); reset(); PostMessageW(mainwnd,WM_APP+4,0,0); return 1; }
  if(v==VK_SHIFT||v==VK_LSHIFT||v==VK_RSHIFT||v==VK_CAPITAL) goto pass;
  if(DOWN(VK_CONTROL)||DOWN(VK_MENU)||DOWN(VK_LWIN)||DOWN(VK_RWIN)){ reset(); goto pass; }
  if(v==VK_BACK){ backspace(&w); goto pass; }
  if(on && ((v>='A'&&v<='Z') || (vni&&v>='0'&&v<='9'&&!DOWN(VK_SHIFT)))){
    wchar_t a[MAXW+1],b[MAXW+1];
    int letterkey=v>='A', up=letterkey && (!!DOWN(VK_SHIFT) ^ (GetKeyState(VK_CAPITAL)&1));
    wchar_t c=letterkey?v+32:v;
    if(w.n>=MAXW-1) reset();
    render(&w,a); apply(&w,c,up,vni); render(&w,b);
    int i=0; while(a[i]&&a[i]==b[i]) i++;
    int backs=wcslen(a)-i;
    if(!backs && b[i] && !b[i+1] && b[i]==(up?c-32:c)) goto pass;
    emit(backs,b+i); return 1;
  }
  reset();
pass:
  return CallNextHookEx(0,code,wp,lp);
}
static LRESULT CALLBACK ms(int code,WPARAM wp,LPARAM lp){
  if(wp==WM_LBUTTONDOWN||wp==WM_RBUTTONDOWN||wp==WM_MBUTTONDOWN) reset();
  return CallNextHookEx(0,code,wp,lp);
}
static int autorun(int toggle){
  int has=RegGetValueW(HKEY_CURRENT_USER,RUNKEY,L"STKey",RRF_RT_REG_SZ,0,0,0)==0;
  if(!toggle) return has;
  if(has) RegDeleteKeyValueW(HKEY_CURRENT_USER,RUNKEY,L"STKey");
  else { wchar_t p[MAX_PATH+3]=L"\""; GetModuleFileNameW(0,p+1,MAX_PATH); wcscat(p,L"\"");
    RegSetKeyValueW(HKEY_CURRENT_USER,RUNKEY,L"STKey",REG_SZ,p,(wcslen(p)+1)*2); }
  return !has;
}
/* ---- menu khay: vẽ tay, nền tối ---- */
typedef struct { int id; const wchar_t *t,*k; int on, kind; } MI;   /* kind: 0 mục, 1 vạch, 2 đầu menu, 3 nguy hiểm */
static HBRUSH mbr;
static void fillr(HDC d,RECT *r,COLORREF c){ HBRUSH b=CreateSolidBrush(c); FillRect(d,r,b); DeleteObject(b); }
static void say_text(HDC d,const wchar_t *s,RECT r,int size,int bold,const wchar_t *face,COLORREF c,UINT fl){
  HFONT f=CreateFontW(-size,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,face);
  HGDIOBJ o=SelectObject(d,f); SetTextColor(d,c);
  DrawTextW(d,s,-1,&r,fl|DT_SINGLELINE|DT_NOPREFIX); SelectObject(d,o); DeleteObject(f);
}
static void drawitem(DRAWITEMSTRUCT *q){
  MI *m=(MI*)q->itemData; HDC d=q->hDC; RECT r=q->rcItem;
  int sel=(q->itemState&ODS_SELECTED) && (m->kind==0||m->kind==3);
  fillr(d,&r,sel?RGB(52,56,72):RGB(30,32,40)); SetBkMode(d,TRANSPARENT);
  if(m->kind==1){ RECT l={r.left+14,(r.top+r.bottom)/2,r.right-14,(r.top+r.bottom)/2+1}; fillr(d,&l,RGB(62,66,82)); return; }
  if(m->kind==2){
    HICON ic=LoadImageW(GetModuleHandleW(0),MAKEINTRESOURCEW(on?1:2),IMAGE_ICON,32,32,0);
    DrawIconEx(d,r.left+14,r.top+9,ic,32,32,0,0,DI_NORMAL); DestroyIcon(ic);
    RECT a={r.left+56,r.top+7,r.right,r.top+28}, b={r.left+56,r.top+27,r.right,r.bottom};
    say_text(d,L"STKey",a,16,1,L"Segoe UI",RGB(255,255,255),DT_LEFT);
    say_text(d,on?L"Đang gõ tiếng Việt · by k0rrupt":L"Đang tắt tiếng Việt · by k0rrupt",b,12,0,L"Segoe UI",RGB(150,156,170),DT_LEFT);
    return;
  }
  if(sel){ RECT bar={r.left,r.top+5,r.left+3,r.bottom-5}; fillr(d,&bar,RGB(230,57,70)); }
  COLORREF fg=m->kind==3?RGB(255,110,120):RGB(235,238,245);
  RECT mk={r.left+14,r.top,r.left+38,r.bottom}, tx={r.left+44,r.top,r.right-10,r.bottom}, kk={r.left,r.top,r.right-16,r.bottom};
  if(m->on) say_text(d,m->on&&(m->id==2||m->id==3)?L"●":L"✓",mk,m->id==2||m->id==3?10:15,1,L"Segoe UI Symbol",RGB(230,57,70),DT_CENTER|DT_VCENTER);
  say_text(d,m->t,tx,15,0,L"Segoe UI",fg,DT_LEFT|DT_VCENTER);
  if(*m->k) say_text(d,m->k,kk,13,0,L"Segoe UI",RGB(130,136,152),DT_RIGHT|DT_VCENTER);
}
#include "art.h"
#include "qk.h"
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  if(m==WM_APP+1) showlangs(h);
  if(m==WM_APP+2) toast(L"Dịch xong, bấm Ctrl+V",1000);
  if(m==WM_APP+3) toast(shot,2000);
  if(m==WM_APP+6 && !busy){ quick((int)wp); toast(L"Đang dịch…",800); }
  if(m==WM_APP+7) trtoggle();
  if(m==WM_APP+8) arttoggle();
  if(m==WM_APP+9) qkshow(hw,1);
  if(m==WM_APP+10) qkshow(ew,0);
  if(m==WM_APP+4 && !busy){ busy=1; CloseHandle(CreateThread(0,0,shotjob,0,0,0)); }
  if(m==WM_TIMER && wp==1){ KillTimer(h,1); SetTimer(h,2,15,0); }
  if(m==WM_TIMER && wp==2){ alpha-=25; if(alpha>0) SetLayeredWindowAttributes(pop,0,alpha,LWA_ALPHA); else { KillTimer(h,2); ShowWindow(pop,SW_HIDE); } }
  if(m==WM_APP && lp==WM_LBUTTONUP){ on=!on; reset(); tray(NIM_MODIFY); }
  if(m==WM_MEASUREITEM){ MEASUREITEMSTRUCT *q=(void*)lp; MI *x=(MI*)q->itemData; q->itemWidth=235; q->itemHeight=x->kind==1?10:x->kind==2?50:32; return 1; }
  if(m==WM_DRAWITEM){ drawitem((void*)lp); return 1; }
  if(m==WM_APP && lp==WM_RBUTTONUP){
    static MI it[]={
      {0,L"",L"",0,2},{0,L"",L"",0,1},
      {1,L"Gõ tiếng Việt",L"Alt+Z",1,0},{2,L"Telex",L"",2,0},{3,L"VNI",L"",2,0},{0,L"",L"",0,1},
      {8,L"Bảng dịch",L"Alt+G",0,0},{11,L"Vẽ pixel cho chat",L"Alt+C",0,0},{12,L"Lịch sử dịch",L"Alt+H",0,0},{13,L"Emoji và ký tự",L"Alt+E",0,0},{10,L"Chụp màn hình và dịch",L"Alt+S",0,0},{7,L"Xem log",L"",0,0},{0,L"",L"",0,1},
      {9,L"Hướng dẫn sử dụng",L"",0,0},{6,L"Giới thiệu",L"",0,0},{4,L"Khởi động cùng Windows",L"",1,0},{0,L"",L"",0,1},
      {5,L"Thoát",L"",0,3}};
    HMENU mn=CreatePopupMenu(); POINT p; GetCursorPos(&p);
    if(!mbr) mbr=CreateSolidBrush(RGB(30,32,40));
    MENUINFO mi={sizeof mi,MIM_BACKGROUND,0,0,mbr}; SetMenuInfo(mn,&mi);
    for(int i=0;i<(int)(sizeof it/sizeof *it);i++){ int id=it[i].id; if(id==1) it[i].on=on; if(id==2) it[i].on=!vni; if(id==3) it[i].on=vni; if(id==4) it[i].on=autorun(0); }
    for(int i=0;i<(int)(sizeof it/sizeof *it);i++)
      AppendMenuW(mn,MF_OWNERDRAW|(it[i].id?0:MF_GRAYED|MF_DISABLED),it[i].id,(LPCWSTR)&it[i]);
    SetForegroundWindow(h);
    int id=TrackPopupMenu(mn,TPM_RETURNCMD|TPM_BOTTOMALIGN,p.x,p.y,0,h,0); DestroyMenu(mn);
    reset();
    if(id==1){ on=!on; tray(NIM_MODIFY); }
    if(id==2||id==3){ vni=id==3; toast(vni?L"VNI":L"Telex",1000); }
    if(id==4) autorun(1);
    if(id==6) MessageBoxW(h,L"STKey 0.1\nBộ gõ tiếng Việt\n\n© 2026 k0rrupt",L"Giới thiệu",MB_ICONINFORMATION);
    if(id==7) logopen();
    if(id==8) trtoggle();
    if(id==9) guide(h);
    if(id==11) arttoggle();
    if(id==12) qkshow(hw,1);
    if(id==13) qkshow(ew,0);
    if(id==10) PostMessageW(h,WM_APP+4,0,0);
    if(id==5) PostQuitMessage(0);
  }
  return DefWindowProcW(h,m,wp,lp);
}
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE prev,PWSTR cmd,int show){
  CreateMutexW(0,0,L"STKeyMutex"); if(GetLastError()==ERROR_ALREADY_EXISTS) return 0;
  WNDCLASSW wc={0}; wc.lpfnWndProc=proc; wc.hInstance=hi; wc.lpszClassName=L"STKey"; RegisterClassW(&wc);
  nid.cbSize=sizeof nid; nid.hWnd=CreateWindowW(L"STKey",0,0,0,0,0,0,0,0,hi,0);
  nid.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP; nid.uCallbackMessage=WM_APP; wcscpy(nid.szTip,L"STKey · Alt+Z Việt/Anh · Alt+G dịch · Alt+E emoji · chuột phải: menu");
  InitializeCriticalSection(&cs); trinit(hi); artinit(hi); qkinit(hi);
  mainwnd=nid.hWnd; logreset();
  if(!SetWindowsHookExW(WH_KEYBOARD_LL,kb,hi,0)) return 1;
  SetWindowsHookExW(WH_MOUSE_LL,ms,hi,0);
  tray(NIM_ADD);
  MSG m; while(GetMessageW(&m,0,0,0)>0){ TranslateMessage(&m); DispatchMessageW(&m); }
  Shell_NotifyIconW(NIM_DELETE,&nid);
  return 0;
}
