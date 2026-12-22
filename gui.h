/* Bảng dịch (Alt+G) kiểu Google Dịch */
typedef struct { wchar_t *s; int lang; LONG my; } TJ;
static HWND tw, tin, tout, tcb; static wchar_t gres[MAXT*4]; static volatile LONG gseq;
static DWORD WINAPI trjob(LPVOID a){
  TJ *j=a; wchar_t *o=malloc(MAXT*4*2);
  int ok=translate(j->s,LC[j->lang<0?0:j->lang],o);
  if(j->my==gseq){
    wcsncpy(gres,ok?o:L"(Không dịch được, kiểm tra kết nối mạng)",MAXT*4-1); gres[MAXT*4-1]=0;
    PostMessageW(tw,WM_APP+5,0,0);
  }
  free(o); free(j->s); free(j); return 0;
}
static void trgo(void){
  wchar_t *s=malloc((MAXT+1)*2); GetWindowTextW(tin,s,MAXT);
  if(!*s){ SetWindowTextW(tout,L""); free(s); return; }
  TJ *j=malloc(sizeof *j); j->s=s; j->lang=(int)SendMessageW(tcb,CB_GETCURSEL,0,0); j->my=InterlockedIncrement(&gseq);
  CloseHandle(CreateThread(0,0,trjob,j,0,0));
}
static LRESULT CALLBACK trproc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  if(m==WM_CREATE){
    HINSTANCE hi=GetModuleHandleW(0);
    HFONT f=CreateFontW(-16,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    DWORD es=WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL;
    tcb=CreateWindowW(L"COMBOBOX",0,WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL,12,10,190,300,h,(HMENU)11,hi,0);
    for(int i=0;i<NL;i++) SendMessageW(tcb,CB_ADDSTRING,0,(LPARAM)LN[i]);
    SendMessageW(tcb,CB_SETCURSEL,0,0);
    CreateWindowW(L"BUTTON",L"Dịch",WS_CHILD|WS_VISIBLE,210,9,80,28,h,(HMENU)12,hi,0);
    CreateWindowW(L"BUTTON",L"Sao chép",WS_CHILD|WS_VISIBLE,298,9,100,28,h,(HMENU)13,hi,0);
    CreateWindowW(L"BUTTON",L"Xoá",WS_CHILD|WS_VISIBLE,406,9,70,28,h,(HMENU)14,hi,0);
    tin=CreateWindowW(L"EDIT",0,es,12,46,520,150,h,(HMENU)10,hi,0);
    tout=CreateWindowW(L"EDIT",0,es|ES_READONLY,12,206,520,150,h,(HMENU)15,hi,0);
    for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) SendMessageW(c,WM_SETFONT,(WPARAM)f,1);
    return 0;
  }
  if(m==WM_COMMAND){
    int id=LOWORD(wp), code=HIWORD(wp);
    if(id==10 && code==EN_CHANGE) SetTimer(h,3,600,0);        /* tự dịch sau khi ngừng gõ */
    if((id==11 && code==CBN_SELCHANGE) || id==12) trgo();
    if(id==13){ wchar_t *s=malloc((MAXT*4+1)*2); GetWindowTextW(tout,s,MAXT*4); if(*s){ wchar_t *in=malloc((MAXT+1)*2); GetWindowTextW(tin,in,MAXT); logadd(in,s); free(in); setclip(s); toast(L"Đã chép, bấm Ctrl+V",1200); } free(s); }
    if(id==14){ SetWindowTextW(tin,L""); SetWindowTextW(tout,L""); SetFocus(tin); }
    return 0;
  }
  if(m==WM_TIMER && wp==3){ KillTimer(h,3); trgo(); return 0; }
  if(m==WM_APP+5){ SetWindowTextW(tout,gres); return 0; }
  if(m==WM_CLOSE){ ShowWindow(h,SW_HIDE); return 0; }
  return DefWindowProcW(h,m,wp,lp);
}
static void trinit(HINSTANCE hi){
  WNDCLASSW wc={0}; wc.lpfnWndProc=trproc; wc.hInstance=hi; wc.lpszClassName=L"STKeyTr";
  wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(1)); wc.hCursor=LoadCursorW(0,IDC_ARROW);
  RegisterClassW(&wc);
  RECT r={0,0,544,372}; AdjustWindowRect(&r,WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,0);
  tw=CreateWindowExW(0,L"STKeyTr",L"STKey · Bảng dịch",WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,hi,0);
}
static void trtoggle(void){
  if(IsWindowVisible(tw)){ ShowWindow(tw,SW_HIDE); return; }
  ShowWindow(tw,SW_SHOW); SetForegroundWindow(tw); SetFocus(tin);
}
static void guide(HWND h){
  static wchar_t t[1600]; int n=0;
  n+=_snwprintf(t+n,1600-n,L"STKey 0.1 · k0rrupt\n\nGÕ TIẾNG VIỆT\n  Alt+Z    Bật/tắt tiếng Việt\n  Telex/VNI: chuột phải vào biểu tượng ở khay\n\nDỊCH\n  Alt+X    Chọn ngôn ngữ rồi dịch đoạn đang chọn\n  Alt+1…9  Dịch nhanh theo số thứ tự:\n");
  for(int i=0;i<NL;i++) n+=_snwprintf(t+n,1600-n,L"              %d = %ls\n",i+1,LN[i]);
  n+=_snwprintf(t+n,1600-n,L"  Alt+S    Khoanh vùng màn hình, đọc chữ, dịch ra tiếng Việt\n  Alt+G    Mở/đóng bảng dịch\n  Alt+C    Vẽ tranh pixel để dán vào chat game\n  Alt+H    Lịch sử dịch (chọn để chép lại)\n  Alt+E    Emoji, kaomoji, ký tự đặc biệt\n\nDịch xong sẽ có tiếng “dịch xong”, bấm Ctrl+V để dán.\nLog: chuột phải vào biểu tượng → Xem log.");
  MessageBoxW(h,t,L"Hướng dẫn sử dụng",MB_OK|MB_ICONINFORMATION);
}
