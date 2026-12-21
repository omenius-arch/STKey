/* Alt+S: khoanh vùng -> OCR có sẵn của Windows -> dịch sang tiếng Việt. Kèm log. */
static wchar_t shot[MAXT*4];
static void logpath(wchar_t *p){ GetTempPathW(MAX_PATH,p); wcscat(p,L"STKey.log"); }
static void logadd(const wchar_t *a,const wchar_t *b){
  static wchar_t line[MAXT*6]; static char u8[MAXT*18];
  wchar_t p[MAX_PATH+16]; SYSTEMTIME t; GetLocalTime(&t); logpath(p);
  _snwprintf(line,MAXT*6-1,L"[%02d:%02d] %ls\r\n  -> %ls\r\n",t.wHour,t.wMinute,a,b);
  int n=WideCharToMultiByte(CP_UTF8,0,line,-1,u8,sizeof u8,0,0);
  HANDLE f=CreateFileW(p,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_ALWAYS,0,0);
  DWORD w; if(f!=INVALID_HANDLE_VALUE){ if(n>1) WriteFile(f,u8,n-1,&w,0); CloseHandle(f); }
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
static const wchar_t *PS=L"powershell.exe -NoProfile -STA -Command \""
 L"Add-Type -AssemblyName System.Windows.Forms,System.Drawing,System.Runtime.WindowsRuntime;"
 L"$null=[Windows.Media.Ocr.OcrEngine,Windows.Foundation,ContentType=WindowsRuntime];"
 L"$null=[Windows.Graphics.Imaging.BitmapDecoder,Windows.Graphics,ContentType=WindowsRuntime];"
 L"$m=([System.WindowsRuntimeSystemExtensions].GetMethods()|?{$_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'})[0];"
 L"function w($o,$t){$k=$m.MakeGenericMethod($t).Invoke($null,@($o));$k.Wait();$k.Result};"
 L"$s=New-Object IO.MemoryStream;[Windows.Forms.Clipboard]::GetImage().Save($s,[Drawing.Imaging.ImageFormat]::Png);$s.Position=0;"
 L"$d=w ([Windows.Graphics.Imaging.BitmapDecoder]::CreateAsync([System.IO.WindowsRuntimeStreamExtensions]::AsRandomAccessStream($s))) ([Windows.Graphics.Imaging.BitmapDecoder]);"
 L"$b=w ($d.GetSoftwareBitmapAsync()) ([Windows.Graphics.Imaging.SoftwareBitmap]);"
 L"$x=w ([Windows.Media.Ocr.OcrEngine]::TryCreateFromUserProfileLanguages().RecognizeAsync($b)) ([Windows.Media.Ocr.OcrResult]);"
 L"[Windows.Forms.Clipboard]::SetText($x.Text)\"";
static DWORD WINAPI shotjob(LPVOID arg){
  static wchar_t cmd[2048];
  const wchar_t *err=L"Chưa khoanh vùng nào";
  while((GetAsyncKeyState(VK_MENU)&0x8000)) Sleep(20);
  setclip(0);
  ShellExecuteW(0,L"open",L"ms-screenclip:",0,0,SW_SHOWNORMAL);
  int got=0; for(int i=0;i<150&&!got;i++){ Sleep(200); got=IsClipboardFormatAvailable(CF_BITMAP); }
  if(got){
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    wcscpy(cmd,PS); err=L"Không đọc được chữ trong ảnh";
    if(CreateProcessW(0,cmd,0,0,0,CREATE_NO_WINDOW,0,0,&si,&pi)){
      WaitForSingleObject(pi.hProcess,20000); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
    wchar_t *src=getclip();
    if(src && *src){
      if(wcslen(src)<MAXT && translate(src,L"vi",shot)){ logadd(src,shot); setclip(shot); err=0; }
      else err=L"Không dịch được đoạn này";
    }
    free(src);
  }
  if(err){ wcscpy(shot,err); logadd(L"(chụp màn hình)",err); }
  PostMessageW(mainwnd,WM_APP+3,0,0);
  busy=0; return 0;
}
