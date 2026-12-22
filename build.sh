x86_64-w64-mingw32-windres --codepage=65001 stkey.rc -O coff -o res.o
x86_64-w64-mingw32-gcc stkey.c res.o -o STKey.exe -Os -s -fno-ident -fno-asynchronous-unwind-tables -Wall -mwindows -municode -lgdi32 -luser32 -lshell32 -ladvapi32 -lwinhttp -lwinmm
