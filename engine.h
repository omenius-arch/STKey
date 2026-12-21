#include <wchar.h>
#define MAXW 16
typedef struct { wchar_t c[MAXW]; int up[MAXW], n, tone, off, wu; } Word;
static const wchar_t *VT[12] = {L"aàáảãạ",L"ăằắẳẵặ",L"âầấẩẫậ",L"eèéẻẽẹ",L"êềếểễệ",L"iìíỉĩị",
 L"oòóỏõọ",L"ôồốổỗộ",L"ơờớởỡợ",L"uùúủũụ",L"ưừứửữự",L"yỳýỷỹỵ"};
static int vow(wchar_t c){ for(int i=0;i<12;i++) if(VT[i][0]==c) return i; return -1; }

static int valid(const wchar_t *s,int n){
  static const wchar_t *on[]={L"ngh",L"ng",L"nh",L"ch",L"gh",L"gi",L"kh",L"ph",L"th",L"tr",L"qu",L"b",L"c",L"d",L"đ",L"g",L"h",L"k",L"l",L"m",L"n",L"p",L"q",L"r",L"s",L"t",L"v",L"x",L""};
  static const wchar_t *co[]={L"",L"ch",L"ng",L"nh",L"c",L"m",L"n",L"p",L"t"};
  for(int i=0;i<29;i++){
    int a=wcslen(on[i]); if(a>n||wcsncmp(s,on[i],a)) continue;
    int v=0; while(a+v<n && vow(s[a+v])>=0) v++;
    if(v<1||v>3) continue;
    for(int j=0;j<9;j++){ int m=wcslen(co[j]); if(a+v+m==n && !wcsncmp(s+a+v,co[j],m)) return 1; }
  }
  return 0;
}
static int tonepos(const Word *w){
  int a=0,b;
  if(w->n>2 && vow(w->c[2])>=0 && ((w->c[0]==L'q'&&w->c[1]==L'u')||(w->c[0]==L'g'&&w->c[1]==L'i'))) a=2;
  while(a<w->n && vow(w->c[a])<0) a++;
  if(a==w->n) return -1;
  for(b=a;b<w->n && vow(w->c[b])>=0;b++);
  for(int i=b-1;i>=a;i--) if(wcschr(L"ăâêôơư",w->c[i])) return i;
  if(b-a==3) return a+1;
  if(b-a==2){ wchar_t x=w->c[a],y=w->c[a+1];
    if(b<w->n || (x==L'o'&&(y==L'a'||y==L'e')) || (x==L'u'&&y==L'y')) return a+1; }
  return a;
}
static void render(const Word *w,wchar_t *out){
  int p=w->tone?tonepos(w):-1;
  for(int i=0;i<w->n;i++){
    wchar_t c=w->c[i];
    if(i==p) c=VT[vow(c)][w->tone];
    if(w->up[i]) c-= c<0x100?32:1;
    out[i]=c;
  }
  out[w->n]=0;
}
static void append(Word *w,wchar_t k,int up){ if(w->n<MAXW-1){ w->c[w->n]=k; w->up[w->n++]=up; } }

static void apply(Word *w,wchar_t k,int up,int vni){
  const wchar_t *tk=vni?L"021345":L"zfsrxj", *p=wcschr(tk,k), *r=L"";
  if(w->off){ append(w,k,up); return; }
  if(p){
    int t=p-tk;
    int stop=w->n && (wcschr(L"cpt",w->c[w->n-1]) || (w->n>1&&w->c[w->n-1]==L'h'&&w->c[w->n-2]==L'c'));
    if(!valid(w->c,w->n) || (!t&&!w->tone) || (stop&&t&&t!=2&&t!=5)) goto lit;
    if(t && t==w->tone){ w->tone=0; w->off=1; goto lit; }
    w->tone=t; return;
  }
  /* cặp: chữ gốc, chữ có dấu */
  if(vni) r = k==L'6'?L"aâeêoô" : k==L'7'?L"oơuư" : k==L'8'?L"aă" : k==L'9'?L"dđ" : L"";
  else r = k==L'a'?L"aâ" : k==L'e'?L"eê" : k==L'o'?L"oô" : k==L'd'?L"dđ" : k==L'w'?L"aăoơuư" : L"";
  if(!*r) goto lit;
  if(k==L'w'||k==L'7') for(int i=w->n-2;i>=0;i--) if(w->c[i]==L'u'&&w->c[i+1]==L'o'){
    w->c[i]=L'ư'; w->c[i+1]=L'ơ'; if(valid(w->c,w->n)) return; w->c[i]=L'u'; w->c[i+1]=L'o'; }
  if(k==L'w'||k==L'7') for(int i=w->n-2;i>=0;i--) if(w->c[i]==L'u'&&w->c[i+1]==L'a'&&!(i&&w->c[i-1]==L'q')){
    w->c[i]=L'ư'; if(valid(w->c,w->n)) return; w->c[i]=L'u'; }
  for(int i=w->n-1;i>=0;i--) for(const wchar_t *q=r;*q;q+=2) if(w->c[i]==q[0]){
    w->c[i]=q[1]; if(valid(w->c,w->n)||(q[1]==L'đ'&&w->n==1)) return; w->c[i]=q[0]; }
  for(int i=w->n-1;i>=0;i--) for(const wchar_t *q=r;*q;q+=2) if(w->c[i]==q[1]){
    w->off=1;
    if(k==L'w'&&w->wu==i+1){ w->c[i]=L'w'; return; }
    w->c[i]=q[0]; goto lit; }
  if(!vni&&k==L'w'&&w->n<MAXW-1){ append(w,L'ư',up); if(valid(w->c,w->n)){ w->wu=w->n; return; } w->n--; }
lit:
  append(w,k,up);
}
static void backspace(Word *w){
  if(!w->n) return;
  if(w->tone && tonepos(w)==w->n-1) w->tone=0;
  if(!--w->n) w->off=w->tone=0;
  if(w->n<w->wu) w->wu=0;
}
