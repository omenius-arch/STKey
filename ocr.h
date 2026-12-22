/* Alt+S: khoanh vùng -> OCR có sẵn của Windows -> dịch sang tiếng Việt. Kèm log. */
static wchar_t shot[MAXT*4];
static void logpath(wchar_t *p){ GetTempPathW(MAX_PATH,p); wcscat(p,L"STKey.log"); }
static wchar_t *flat(const wchar_t *s){
  wchar_t *o=malloc((wcslen(s)+1)*2); int k=0;
  for(;*s;s++){ if(*s==L'\r') continue; o[k++]=*s==L'\n'?0x21B5:*s; }
  o[k]=0; return o;
}
static void logadd(const wchar_t *a,const wchar_t *b){
  wchar_t *fa=flat(a),*fb=flat(b);
  wchar_t *line=malloc(MAXT*6*2); char *u8=malloc(MAXT*18);
  wchar_t p[MAX_PATH+16]; SYSTEMTIME t; GetLocalTime(&t); logpath(p);
  _snwprintf(line,MAXT*6-1,L"[%02d:%02d] %ls\r\n  -> %ls\r\n",t.wHour,t.wMinute,fa,fb);
  int n=WideCharToMultiByte(CP_UTF8,0,line,-1,u8,MAXT*18,0,0);
  HANDLE f=CreateFileW(p,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_ALWAYS,0,0);
  DWORD w; if(f!=INVALID_HANDLE_VALUE){ if(n>1) WriteFile(f,u8,n-1,&w,0); CloseHandle(f); }
  free(line); free(u8); free(fa); free(fb);
}
/* khoá registry tạm tự mất khi tắt/khởi động lại máy -> xoá log cũ */
static void logreset(void){
  HKEY k; DWORD made=0; wchar_t p[MAX_PATH+16];
  if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\STKeySession",0,0,REG_OPTION_VOLATILE,KEY_WRITE,0,&k,&made)) return;
  RegCloseKey(k);
  if(made==REG_CREATED_NEW_KEY){ logpath(p); DeleteFileW(p); }
}
static void logopen(void){
  wchar_t p[MAX_PATH+16]; logpath(p);
  CloseHandle(CreateFileW(p,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_ALWAYS,0,0));
  ShellExecuteW(0,L"open",L"notepad.exe",p,0,SW_SHOWNORMAL);
}
static const char *PSS=
 "$ErrorActionPreference='Stop'\r\n"
 "try{\r\n"
 "Add-Type -AssemblyName System.Windows.Forms,System.Drawing,System.Runtime.WindowsRuntime\r\n"
 "$null=[Windows.Media.Ocr.OcrEngine,Windows.Foundation,ContentType=WindowsRuntime]\r\n"
 "$null=[Windows.Graphics.Imaging.BitmapDecoder,Windows.Graphics,ContentType=WindowsRuntime]\r\n"
 "$null=[Windows.Graphics.Imaging.SoftwareBitmap,Windows.Graphics,ContentType=WindowsRuntime]\r\n"
 "$null=[Windows.Media.Ocr.OcrResult,Windows.Foundation,ContentType=WindowsRuntime]\r\n"
 "$m=([System.WindowsRuntimeSystemExtensions].GetMethods()|Where-Object{$_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'})[0]\r\n"
 "function Await($o,$t){$k=$m.MakeGenericMethod($t).Invoke($null,@($o));$k.Wait()|Out-Null;$k.Result}\r\n"
 "$img=[System.Windows.Forms.Clipboard]::GetImage()\r\n"
 "if(-not $img){throw 'noimg'}\r\n"
 "$ms=New-Object System.IO.MemoryStream\r\n"
 "$img.Save($ms,[System.Drawing.Imaging.ImageFormat]::Png)\r\n"
 "$ms.Position=0\r\n"
 "$ras=[System.IO.WindowsRuntimeStreamExtensions]::AsRandomAccessStream($ms)\r\n"
 "$dec=Await ([Windows.Graphics.Imaging.BitmapDecoder]::CreateAsync($ras)) ([Windows.Graphics.Imaging.BitmapDecoder])\r\n"
 "$bmp=Await ($dec.GetSoftwareBitmapAsync()) ([Windows.Graphics.Imaging.SoftwareBitmap])\r\n"
 "$eng=[Windows.Media.Ocr.OcrEngine]::TryCreateFromUserProfileLanguages()\r\n"
 "if(-not $eng){throw 'noocr'}\r\n"
 "$res=Await ($eng.RecognizeAsync($bmp)) ([Windows.Media.Ocr.OcrResult])\r\n"
 "if([string]::IsNullOrWhiteSpace($res.Text)){throw 'empty'}\r\n"
 "[System.Windows.Forms.Clipboard]::SetText($res.Text)\r\n"
 "}catch{[System.Windows.Forms.Clipboard]::SetText('ERR:'+$_.Exception.Message)}\r\n";
static DWORD WINAPI shotjob(LPVOID arg){
  static wchar_t cmd[MAX_PATH*2+120], ps1[MAX_PATH+32];
  const wchar_t *err=L"Chưa khoanh vùng nào";
  while((GetAsyncKeyState(VK_MENU)&0x8000)) Sleep(20);
  setclip(0);
  ShellExecuteW(0,L"open",L"ms-screenclip:",0,0,SW_SHOWNORMAL);
  int got=0; for(int i=0;i<150&&!got;i++){ Sleep(200); got=IsClipboardFormatAvailable(CF_BITMAP); }
  wchar_t *src=0;
  if(got){
    GetTempPathW(MAX_PATH,ps1); wcscat(ps1,L"stkey_ocr.ps1");
    HANDLE f=CreateFileW(ps1,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY,0); DWORD wr;
    if(f!=INVALID_HANDLE_VALUE){ WriteFile(f,PSS,strlen(PSS),&wr,0); CloseHandle(f); }
    _snwprintf(cmd,MAX_PATH*2+119,L"powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File \"%ls\"",ps1);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if(CreateProcessW(0,cmd,0,0,0,CREATE_NO_WINDOW,0,0,&si,&pi)){
      WaitForSingleObject(pi.hProcess,25000); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
    DeleteFileW(ps1);
    src=getclip();
    err=L"Không chạy được PowerShell (có thể bị chặn)";
    if(src && *src){
      if(!wcsncmp(src,L"ERR:",4)){
        const wchar_t *e=src+4;
        err= !wcscmp(e,L"noocr") ? L"Windows chưa có gói ngôn ngữ OCR (Settings → Time & language)"
           : !wcscmp(e,L"empty") ? L"Không thấy chữ nào trong vùng chọn"
           : !wcscmp(e,L"noimg") ? L"Không lấy được ảnh từ clipboard" : e;
      } else if(wcslen(src)<MAXT && translate(src,L"vi",shot)){ logadd(src,shot); setclip(shot); err=0; }
      else err=L"Không dịch được đoạn này";
    }
  }
  if(err){ wcsncpy(shot,err,400); shot[400]=0; logadd(L"(chụp màn hình)",shot); }
  free(src);
  PostMessageW(mainwnd,WM_APP+3,0,0);
  busy=0; return 0;
}
