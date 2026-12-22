/* Lịch sử dịch (Alt+H, đọc từ log) và bảng emoji/ký tự (Alt+E) */
static HWND hw, hlb, ew, ecb, elg, elk, prevwnd;
typedef struct { wchar_t t[8]; wchar_t *src,*res; } HE;
static HE he[30]; static int hcount;

static void pick(const wchar_t *s,HWND w){
  setclip(s); ShowWindow(w,SW_HIDE);
  if(prevwnd && IsWindow(prevwnd)) SetForegroundWindow(prevwnd);
  toast(L"Đã chép, bấm Ctrl+V",1200);
}
static wchar_t *dupn(const wchar_t *s,int n){
  wchar_t *o=malloc((n*2+1)*2); int k=0;
  for(int i=0;i<n;i++){ if(s[i]==0x21B5){ o[k++]=13; o[k++]=10; } else o[k++]=s[i]; }
  o[k]=0; return o;
}
static void hload(void){
  wchar_t p[MAX_PATH+16]; logpath(p);
  for(int i=0;i<30;i++){ free(he[i].src); free(he[i].res); he[i].src=he[i].res=0; }
  hcount=0;
  HANDLE f=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0);
  if(f==INVALID_HANDLE_VALUE) return;
  DWORD sz=GetFileSize(f,0), rd=0, cap=262144;           /* chỉ đọc 256 KB cuối */
  if(sz>cap) SetFilePointer(f,sz-cap,0,FILE_BEGIN); else cap=sz;
  char *b=malloc(cap+1); wchar_t *w=malloc((cap+1)*2);
  ReadFile(f,b,cap,&rd,0); CloseHandle(f);
  int n=MultiByteToWideChar(CP_UTF8,0,b,rd,w,cap); w[n]=0;
  wchar_t *sp=0, tm[8]={0}; int sn=0;
  for(wchar_t *l=w;*l;){
    wchar_t *e=wcschr(l,L'\n'); int len=e?(int)(e-l):(int)wcslen(l);
    if(len&&l[len-1]==L'\r') len--;
    if(len>=8 && l[0]==L'[' && l[3]==L':' && l[6]==L']' && l[7]==L' '){ wmemcpy(tm,l+1,5); tm[5]=0; sp=l+8; sn=len-8; }
    else if(sp && len>=5 && !wcsncmp(l,L"  -> ",5)){
      if(wcsncmp(sp,L"(chụp màn hình)",wcslen(L"(chụp màn hình)"))){     /* bỏ các dòng lỗi */
        HE *h=&he[hcount%30]; free(h->src); free(h->res);
        wcscpy(h->t,tm); h->src=dupn(sp,sn); h->res=dupn(l+5,len-5); hcount++;
      }
      sp=0;
    }
    if(!e) break; l=e+1;
  }
  free(b); free(w);
}
static void hfill(void){
  hload(); SendMessageW(hlb,LB_RESETCONTENT,0,0);
  int n=hcount<30?hcount:30;
  for(int k=0;k<n;k++){
    HE *h=&he[(hcount-1-k)%30]; wchar_t t[128]; int j=_snwprintf(t,16,L"%ls   ",h->t);
    for(int i=0;h->res[i]&&j<120;i++) t[j++]=(h->res[i]==13||h->res[i]==10)?L' ':h->res[i];
    t[j]=0;
    int idx=(int)SendMessageW(hlb,LB_ADDSTRING,0,(LPARAM)t); SendMessageW(hlb,LB_SETITEMDATA,idx,(LPARAM)h);
  }
  if(!n) SendMessageW(hlb,LB_ADDSTRING,0,(LPARAM)L"(Chưa có bản dịch nào trong lần mở máy này)");
}
static HE *hsel(void){
  int i=(int)SendMessageW(hlb,LB_GETCURSEL,0,0);
  if(i<0||!hcount) return 0;
  return (HE*)SendMessageW(hlb,LB_GETITEMDATA,i,0);
}
static LRESULT CALLBACK hproc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  if(m==WM_CREATE){
    HINSTANCE hi=GetModuleHandleW(0);
    HFONT f=CreateFontW(-15,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    hlb=CreateWindowW(L"LISTBOX",0,WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL|WS_HSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,10,10,500,300,h,(HMENU)20,hi,0);
    CreateWindowW(L"BUTTON",L"Chép bản dịch",WS_CHILD|WS_VISIBLE,10,320,130,32,h,(HMENU)21,hi,0);
    CreateWindowW(L"BUTTON",L"Chép bản gốc",WS_CHILD|WS_VISIBLE,148,320,120,32,h,(HMENU)22,hi,0);
    CreateWindowW(L"BUTTON",L"Xoá lịch sử",WS_CHILD|WS_VISIBLE,276,320,110,32,h,(HMENU)23,hi,0);
    for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) SendMessageW(c,WM_SETFONT,(WPARAM)f,1);
    return 0;
  }
  if(m==WM_COMMAND){
    int id=LOWORD(wp); HE *e=hsel();
    if((id==20&&HIWORD(wp)==LBN_DBLCLK)||id==21){ if(e) pick(e->res,h); }
    if(id==22 && e) pick(e->src,h);
    if(id==23){ wchar_t p[MAX_PATH+16]; logpath(p); DeleteFileW(p); hfill(); }
    return 0;
  }
  if(m==WM_CLOSE){ ShowWindow(h,SW_HIDE); return 0; }
  return DefWindowProcW(h,m,wp,lp);
}

/* ---- emoji, kaomoji, ký tự ---- */
static const wchar_t *E1[]={L"😀",L"😁",L"😂",L"🤣",L"😅",L"😆",L"😉",L"😊",L"😍",L"😘",L"😎",L"🤩",L"🥳",L"😏",L"😒",L"😞",L"😢",L"😭",L"😡",L"🤬",L"😱",L"😨",L"🤔",L"🤨",L"😐",L"😴",L"🥺",L"😤",L"🙄",L"🤡",L"💀",L"👻",L"🤖",L"😈",L"🤫",L"🫡"};
static const wchar_t *E2[]={L"👍",L"👎",L"👏",L"🙌",L"🤝",L"🙏",L"💪",L"👀",L"🔥",L"💯",L"✨",L"⭐",L"🎉",L"❤️",L"💔",L"💙",L"💚",L"💜",L"🖤",L"💥",L"💢",L"💤",L"👋",L"🤞",L"✌️",L"🫶",L"🤙",L"☝️"};
static const wchar_t *E3[]={L"🎮",L"🕹️",L"🔫",L"💣",L"🗡️",L"🏆",L"🥇",L"🎯",L"🧠",L"👑",L"💎",L"🚀",L"⚡",L"🛡️",L"☠️",L"🩸",L"🐐",L"🤏",L"🔊",L"🔇",L"⏱️",L"🏳️",L"🚩",L"🎧"};
static const wchar_t *K1[]={L"¯\\_(ツ)_/¯",L"(╯°□°）╯︵ ┻━┻",L"┬─┬ノ( º _ ºノ)",L"ಠ_ಠ",L"( ͡° ͜ʖ ͡°)",L"(っ◔◡◔)っ ♥",L"٩(◕‿◕｡)۶",L"(ง •̀_•́)ง",L"ʕ•ᴥ•ʔ",L"(¬‿¬)",L"ヽ(´▽`)/",L"(；一_一)",L"(=^･ω･^=)",L"(⌐■_■)",L"o(╥﹏╥)o",L"(｡•́︿•̀｡)",L"(☞ﾟヮﾟ)☞",L"(ノಠ益ಠ)ノ彡┻━┻",L"( ˘▽˘)っ♨",L"ᕕ( ᐛ )ᕗ"};
static const wchar_t *S1[]={L"★",L"☆",L"♥",L"♡",L"♪",L"♫",L"✓",L"✔",L"✗",L"✘",L"➜",L"→",L"←",L"↑",L"↓",L"⇒",L"●",L"○",L"◆",L"◇",L"■",L"□",L"▲",L"▼",L"•",L"…",L"™",L"©",L"®",L"°",L"±",L"×",L"÷",L"≈",L"≠",L"∞",L"√",L"✦",L"✧",L"☀",L"☁",L"☂",L"⚔",L"♠",L"♣",L"♦",L"░",L"▒",L"▓",L"█"};
typedef struct { const wchar_t *name; const wchar_t **it; int n, grid; } CAT;
#define NC(a) (int)(sizeof a/sizeof *a)
static CAT cats[]={{L"Mặt cười",E1,NC(E1),1},{L"Cử chỉ và trái tim",E2,NC(E2),1},{L"Game",E3,NC(E3),1},{L"Kaomoji",K1,NC(K1),0},{L"Ký tự đặc biệt",S1,NC(S1),1}};
static void efill(void){
  int c=(int)SendMessageW(ecb,CB_GETCURSEL,0,0); if(c<0) c=0;
  HWND lb=cats[c].grid?elg:elk;
  ShowWindow(elg,cats[c].grid?SW_SHOW:SW_HIDE); ShowWindow(elk,cats[c].grid?SW_HIDE:SW_SHOW);
  SendMessageW(lb,LB_RESETCONTENT,0,0);
  for(int i=0;i<cats[c].n;i++) SendMessageW(lb,LB_ADDSTRING,0,(LPARAM)cats[c].it[i]);
}
static LRESULT CALLBACK eproc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  if(m==WM_CREATE){
    HINSTANCE hi=GetModuleHandleW(0);
    HFONT f=CreateFontW(-15,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    HFONT g=CreateFontW(-24,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI Emoji");
    ecb=CreateWindowW(L"COMBOBOX",0,WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL,10,10,220,200,h,(HMENU)30,hi,0);
    for(int i=0;i<NC(cats);i++) SendMessageW(ecb,CB_ADDSTRING,0,(LPARAM)cats[i].name);
    SendMessageW(ecb,CB_SETCURSEL,0,0); SendMessageW(ecb,WM_SETFONT,(WPARAM)f,1);
    elg=CreateWindowW(L"LISTBOX",0,WS_CHILD|WS_BORDER|WS_HSCROLL|LBS_MULTICOLUMN|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,10,46,440,320,h,(HMENU)31,hi,0);
    elk=CreateWindowW(L"LISTBOX",0,WS_CHILD|WS_BORDER|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,10,46,440,320,h,(HMENU)32,hi,0);
    SendMessageW(elg,WM_SETFONT,(WPARAM)g,1); SendMessageW(elg,LB_SETCOLUMNWIDTH,52,0); SendMessageW(elg,LB_SETITEMHEIGHT,0,42);
    SendMessageW(elk,WM_SETFONT,(WPARAM)f,1); SendMessageW(elk,LB_SETITEMHEIGHT,0,26);
    efill(); return 0;
  }
  if(m==WM_COMMAND){
    int id=LOWORD(wp), code=HIWORD(wp);
    if(id==30 && code==CBN_SELCHANGE) efill();
    if((id==31||id==32) && code==LBN_SELCHANGE){
      HWND lb=id==31?elg:elk; wchar_t t[128]; int i=(int)SendMessageW(lb,LB_GETCURSEL,0,0);
      if(i>=0 && SendMessageW(lb,LB_GETTEXT,i,(LPARAM)t)>0){ SendMessageW(lb,LB_SETCURSEL,-1,0); pick(t,h); }
    }
    return 0;
  }
  if(m==WM_CLOSE){ ShowWindow(h,SW_HIDE); return 0; }
  return DefWindowProcW(h,m,wp,lp);
}
static HWND mkwin(HINSTANCE hi,const wchar_t *cls,WNDPROC p,const wchar_t *title,int cw,int ch){
  WNDCLASSW wc={0}; wc.lpfnWndProc=p; wc.hInstance=hi; wc.lpszClassName=cls;
  wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(1)); wc.hCursor=LoadCursorW(0,IDC_ARROW);
  RegisterClassW(&wc);
  RECT r={0,0,cw,ch}; AdjustWindowRect(&r,WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,0);
  return CreateWindowExW(WS_EX_TOPMOST,cls,title,WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,hi,0);
}
static void qkinit(HINSTANCE hi){
  hw=mkwin(hi,L"STKeyHist",hproc,L"STKey · Lịch sử dịch",520,362);
  ew=mkwin(hi,L"STKeyEmo",eproc,L"STKey · Emoji và ký tự",460,376);
}
static void qkshow(HWND w,int hist){
  if(IsWindowVisible(w)){ ShowWindow(w,SW_HIDE); return; }
  prevwnd=GetForegroundWindow();
  if(hist) hfill();
  ShowWindow(w,SW_SHOW); SetForegroundWindow(w);
}
