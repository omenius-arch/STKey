/* Cửa sổ vẽ pixel (Alt+C) */
#include "brl.h"
#define CS 8
#define TOP 44
static HWND aw; static int lx=-1,ly=-1;
static void artitle(void){
  wchar_t t[96]; _snwprintf(t,96,L"STKey · Vẽ pixel cho chat · %d ký tự",build(0));
  SetWindowTextW(aw,t);
}
static void setpx(int x,int y,int v){
  if(x<0||y<0||x>=AW||y>=AH||px[y][x]==v) return;
  px[y][x]=v; RECT r={x*CS,TOP+y*CS,x*CS+CS,TOP+y*CS+CS}; InvalidateRect(aw,&r,0);
}
static void artline(int x0,int y0,int x1,int y1,int v){
  int dx=abs(x1-x0),dy=abs(y1-y0),n=dx>dy?dx:dy;
  for(int i=0;i<=n;i++) setpx(n?x0+(x1-x0)*i/n:x0, n?y0+(y1-y0)*i/n:y0, v);
}
static int cell(int a){ return a<0?-1:a/CS; }
static LRESULT CALLBACK artproc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  if(m==WM_CREATE){
    HINSTANCE hi=GetModuleHandleW(0);
    HFONT f=CreateFontW(-15,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    CreateWindowW(L"BUTTON",L"Sao chép",WS_CHILD|WS_VISIBLE,10,7,100,30,h,(HMENU)1,hi,0);
    CreateWindowW(L"BUTTON",L"Xoá hết",WS_CHILD|WS_VISIBLE,118,7,80,30,h,(HMENU)2,hi,0);
    CreateWindowW(L"BUTTON",L"Đảo màu",WS_CHILD|WS_VISIBLE,206,7,86,30,h,(HMENU)3,hi,0);
    CreateWindowW(L"STATIC",L"Chuột trái: vẽ · Chuột phải: xoá",WS_CHILD|WS_VISIBLE,304,14,208,20,h,(HMENU)4,hi,0);
    for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) SendMessageW(c,WM_SETFONT,(WPARAM)f,1);
    return 0;
  }
  if(m==WM_COMMAND){
    int id=LOWORD(wp);
    if(id==1){
      wchar_t *b=malloc((AW/2*AH/4+AH/4*2+4)*2);
      if(build(b)){ setclip(b); toast(L"Đã chép tranh, bấm Ctrl+V trong chat",1500); }
      else toast(L"Chưa vẽ gì cả",1200);
      free(b);
    }
    if(id==2) memset(px,0,sizeof px);
    if(id==3) for(int y=0;y<AH;y++) for(int x=0;x<AW;x++) px[y][x]=!px[y][x];
    if(id==2||id==3){ InvalidateRect(h,0,0); artitle(); }
    return 0;
  }
  if(m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN||m==WM_MOUSEMOVE){
    int v=(wp&MK_LBUTTON)?1:(wp&MK_RBUTTON)?0:-1;
    if(v<0){ lx=-1; return 0; }
    int x=cell((short)LOWORD(lp)), y=cell((short)HIWORD(lp)-TOP);
    if(m!=WM_MOUSEMOVE){ SetCapture(h); lx=-1; }
    if(lx<0){ lx=x; ly=y; }
    artline(lx,ly,x,y,v); lx=x; ly=y;
    return 0;
  }
  if(m==WM_LBUTTONUP||m==WM_RBUTTONUP){
    if(!(wp&(MK_LBUTTON|MK_RBUTTON))) ReleaseCapture();
    lx=-1; artitle(); return 0;
  }
  if(m==WM_PAINT){
    PAINTSTRUCT ps; HDC d=BeginPaint(h,&ps);
    RECT cv={0,TOP,AW*CS,TOP+AH*CS}; fillr(d,&cv,RGB(20,22,28));
    HBRUSH on1=CreateSolidBrush(RGB(245,245,250)), off=CreateSolidBrush(RGB(40,43,55));
    for(int y=0;y<AH;y++) for(int x=0;x<AW;x++){
      RECT r={x*CS+1,TOP+y*CS+1,x*CS+CS,TOP+y*CS+CS}, t;
      if(IntersectRect(&t,&r,&ps.rcPaint)) FillRect(d,&r,px[y][x]?on1:off);
    }
    DeleteObject(on1); DeleteObject(off); EndPaint(h,&ps); return 0;
  }
  if(m==WM_CLOSE){ ShowWindow(h,SW_HIDE); return 0; }
  return DefWindowProcW(h,m,wp,lp);
}
static void artinit(HINSTANCE hi){
  WNDCLASSW wc={0}; wc.lpfnWndProc=artproc; wc.hInstance=hi; wc.lpszClassName=L"STKeyArt";
  wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(1)); wc.hCursor=LoadCursorW(0,IDC_CROSS);
  RegisterClassW(&wc);
  RECT r={0,0,AW*CS,TOP+AH*CS}; AdjustWindowRect(&r,WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,0);
  aw=CreateWindowExW(0,L"STKeyArt",L"STKey · Vẽ pixel cho chat",WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,hi,0);
}
static void arttoggle(void){
  if(IsWindowVisible(aw)){ ShowWindow(aw,SW_HIDE); return; }
  ShowWindow(aw,SW_SHOW); SetForegroundWindow(aw); artitle();
}
