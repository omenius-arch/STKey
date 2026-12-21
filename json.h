#include <wchar.h>
/* Lấy bản dịch từ JSON dạng [[["dịch","gốc",...],...],...] */
static void parse(const wchar_t *p,wchar_t *o,int max){
  int d=0,first=0,n=0;
  for(;*p;p++){
    if(*p==L'['){ first=++d==3; continue; }
    if(*p==L']'){ if(--d==1) break; }
    else if(*p==L'"'){
      int take=d==3&&first;
      for(p++;*p&&*p!=L'"';p++){
        wchar_t c=*p;
        if(c==L'\\'&&p[1]){ c=*++p;
          if(c==L'n') c=L'\n'; else if(c==L'r') c=L'\r'; else if(c==L't') c=L'\t';
          else if(c==L'u'){ unsigned u=0; swscanf(p+1,L"%4x",&u); c=u; for(int i=0;i<4&&p[1];i++) p++; } }
        if(take&&n<max-1) o[n++]=c;
      }
      if(!*p) break;
    }
    first=0;
  }
  o[n]=0;
}
