/* Just the GDI calls the display test needs, in process memory. */
#include <stdint.h>
#include <stdlib.h>

typedef void *HANDLE, *HWND, *HDC, *HBITMAP, *HGDIOBJ;
typedef uint32_t DWORD;
typedef struct { int right, bottom; } RECT;
typedef struct { uint8_t rgbBlue, rgbGreen, rgbRed, reserved; } RGBQUAD;
typedef struct {
	int biSize, biWidth, biHeight, biPlanes, biBitCount, biCompression, biSizeImage;
} BITMAPINFOHEADER, BITMAPINFO;

extern RECT client;
extern uint8_t *bitmap;
void copy_rect(int x, int y, int w, int h, int sx, int sy);
#define InvalidateRect(w,r,b) ((void)0)
#define GetClientRect(w,r) (*(r) = client, 1)
#define BI_RGB 0
#define BI_BITFIELDS 3
#define CreateDIBSection(dc,h,mode,p,f,off) (*(p) = bitmap = calloc(1, (h)->biSizeImage))
#define GetDeviceCaps(dc,key) (client.bottom == 454 ? 8 : 16)
#define GetDC(w) (&client)
#define CreateCompatibleDC(dc) (dc)
static inline HGDIOBJ SelectObject(HDC dc, HGDIOBJ b) { (void)b; return dc; }
#define ReleaseDC(w,d) ((void)0)
#define DeleteDC(dc) ((void)0)
#define DeleteObject(b) free(b)
#define HeapAlloc(h,f,n) calloc(1,n)
#define HeapFree(h,f,p) free(p)
#define BitBlt(dc,x,y,w,h,m,sx,sy,op) copy_rect(x,y,w,h,sx,sy)
