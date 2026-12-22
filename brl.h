/* Lưới pixel -> ký tự braille (mỗi ký tự = ô 2x4 điểm) */
#define AW 64
#define AH 64
static unsigned char px[AH][AW];
static int build(wchar_t *o){
  static const unsigned char bit[4][2]={{1,8},{2,16},{4,32},{64,128}};
  int r0=AH/4,r1=-1,c0=AW/2,c1=-1,n=0;
  for(int r=0;r<AH/4;r++) for(int c=0;c<AW/2;c++) for(int k=0;k<8;k++) if(px[r*4+k/2][c*2+k%2]){
    if(r<r0)r0=r; if(r>r1)r1=r; if(c<c0)c0=c; if(c>c1)c1=c; }
  if(r1<0){ if(o) o[0]=0; return 0; }               /* chưa vẽ gì */
  for(int r=r0;r<=r1;r++){
    for(int c=c0;c<=c1;c++){
      int b=0; for(int dy=0;dy<4;dy++) for(int dx=0;dx<2;dx++) if(px[r*4+dy][c*2+dx]) b|=bit[dy][dx];
      if(o) o[n]=0x2800+b; n++; }
    if(r<r1){ if(o){ o[n]=L'\r'; o[n+1]=L'\n'; } n+=2; }
  }
  if(o) o[n]=0; return n;
}
