/* CE displays use a bottom-up DIB. Only convert and copy the rows and
 * columns the game changed, including the two side panels on an H/PC. */
#include "platform.h"
#include "screen.h"
#include "dana.h"
#include "to16.h"
#include "pal.h"

Surface gS;
static Surface lcd, kept, spare;
static HDC memory;
static HBITMAP dib;
static HGDIOBJ previous;
static UInt8 *pixels;
static int dib_w, dib_h;
#ifndef WIN32_PLATFORM_PSPC
static Surface menu;
static int wide;
#endif
#if defined(ARM) && !defined(WIN32_PLATFORM_PSPC)
#define HPC_ARM
static int indexed;
static UInt16 sky[16][PAL_SKY_N];

/* The 820 maps RGB565 to six levels per channel. Spread the rounding
 * across the row and column pattern already used by the sky. */
static void sky_colours(void)
{
	const UInt16 *pal = gfx_pal565();
	int i, n;
	for (i = 0; i < PAL_SKY_N; i++) {
		UInt16 v = pal[PAL_SKY + i];
		for (n = 0; n < 16; n++) {
			int r = ((v >> 11) * 80 / 31 + n) >> 4;
			int g = (((v >> 5) & 63) * 80 / 63 + n) >> 4;
			int b = ((v & 31) * 80 / 31 + n) >> 4;
			sky[n][i] = (UInt16)(((r * 31 + 2) / 5 << 11) |
			                     ((g * 63 + 2) / 5 << 5) | ((b * 31 + 2) / 5));
		}
	}
}
#endif
static int client_w, client_h, left, top, enlarge;
#ifdef SH3
/* Two 4-bit game pixels per byte, reduced to the 360LX's four shades. */
static UInt8 grey_pair[4][2][256];
#endif

void ScreenDropKept(void)
{
	if (kept.bits) MemPtrFree(kept.bits);
	kept.bits = NULL;
}

void ScreenSpareDrop(void)
{
	if (spare.bits) MemPtrFree(spare.bits);
	spare.bits = NULL;
}

void ScreenClose(void)
{
	ScreenDropKept();
	ScreenSpareDrop();
	if (lcd.bits) MemPtrFree(lcd.bits);
	lcd.bits = gS.bits = NULL;
	if (previous) SelectObject(memory, previous);
	if (memory) DeleteDC(memory);
	if (dib) DeleteObject(dib);
	previous = NULL;
	memory = NULL;
	dib = NULL;
	pixels = NULL;
}

static int output(int n)
{
	return enlarge ? n * 3 / 2 : n;
}

static int make_bitmap(void)
{
	struct {
		BITMAPINFOHEADER header;
		RGBQUAD colours[16];
	} info;
	HDC dc;
	MemSet(&info, sizeof(info), 0);
	info.header.biSize = sizeof(info.header);
	info.header.biWidth = dib_w;
	info.header.biHeight = dib_h;
	info.header.biPlanes = 1;
#ifdef SH3
	/* The 360LX shows four shades. Index 0 is white in the game. */
	{
		static const UInt8 bias[4][4] = {
			{0, 2, 0, 3}, {3, 1, 4, 1},
			{1, 3, 0, 2}, {4, 2, 4, 2}
		};
		int i, x, y;
		for (i = 0; i < 4; i++) {
			RGBQUAD *q = &info.colours[i];
			q->rgbRed = q->rgbGreen = q->rgbBlue = (UInt8)(255 - 85 * i);
		}
		for (y = 0; y < 4; y++) for (x = 0; x < 4; x += 2) for (i = 0; i < 256; i++) {
			int a = i >> 4, b = i & 15;
			grey_pair[y][x / 2][i] = (UInt8)((((a + bias[y][x]) / 5) << 4) |
			                                 ((b + bias[y][x + 1]) / 5));
		}
	}
	info.header.biBitCount = 4;
	info.header.biCompression = BI_RGB;
#else
	{
		DWORD masks[3] = { 0xf800, 0x07e0, 0x001f };
		MemMove(info.colours, masks, sizeof(masks));
	}
	info.header.biBitCount = 16;
	info.header.biCompression = BI_BITFIELDS;
#endif
	info.header.biSizeImage = dib_w * dib_h * info.header.biBitCount / 8;
	dib = CreateDIBSection(NULL, (const BITMAPINFO *)&info, DIB_RGB_COLORS,
	                       (void **)&pixels, NULL, 0);
	if (!dib || !pixels) return 0;
	dc = GetDC(ce_window);
	if (!dc) return 0;
#ifdef HPC_ARM
	indexed = wide && lcd.scale == 2 && GetDeviceCaps(dc, BITSPIXEL) == 8;
	if (indexed) sky_colours();
#endif
	memory = CreateCompatibleDC(dc);
	ReleaseDC(ce_window, dc);
	if (!memory) return 0;
	previous = SelectObject(memory, dib);
	return previous != NULL;
}

Int16 ScreenResize(void)
{
	RECT r;
	int w, h, sc, bytes;

	if (!GetClientRect(ce_window, &r)) return SCREEN_FAILED;
	w = r.right;
	h = r.bottom;
	if (lcd.bits && w == client_w && h == client_h) return SCREEN_SAME;
	ScreenClose();
	if (w < 160 || h < 160) return SCREEN_FAILED;
	client_w = w;
	client_h = h;
	enlarge = 0;
	sc = w >= 320 && h >= 320 ? 2 : 1;
#ifndef WIN32_PLATFORM_PSPC
	wide = w == 640 && h <= 240 * sc;
	if (wide && sc == 2) {
		w = 480;
		h = 320;
	} else
#endif
	if (w >= DANA_SCREEN_W && h < 320) {
		w = DANA_SCREEN_W;
		h = 160;
	} else {
#ifndef SH3
		/* Three display pixels for each pair on QVGA and VGA. */
		if (w >= 240 * sc && h >= 240 * sc && (w >= 300 * sc || h >= 300 * sc)) {
			enlarge = 1;
			w = w * 2 / 3;
			h = h * 2 / 3;
		}
#endif
		if (w > 240 * sc) w = 240 * sc;
		if (h > 240 * sc) h = 240 * sc;
		w &= ~15;
		h &= ~1;
	}
	left = (client_w - output(w)) / 2;
	top = (client_h - output(h)) / 2;
	MemSet(&lcd, sizeof(lcd), 0);
	lcd.w = (Int16)w;
	lcd.h = (Int16)h;
	lcd.scale = (UInt8)sc;
#ifdef SH3
	lcd.depth = 4;
#else
	lcd.depth = 8;
#endif
	lcd.rowBytes = (UInt16)(w * lcd.depth / 8);
	gfx_init(&lcd);
	bytes = h * lcd.rowBytes;
	dib_w = output(w);
	dib_h = output(h);
#ifndef WIN32_PLATFORM_PSPC
	/* Reserve the whole play area once. */
	if (wide) {
		dib_w = client_w;
		dib_h = client_h & ~1;
		bytes = dib_w * dib_h * lcd.depth / 8;
	}
#endif
	lcd.bits = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, bytes);
	if (!lcd.bits || !make_bitmap()) {
		ScreenClose();
		return SCREEN_FAILED;
	}
	gS = lcd;
	return SCREEN_NEW;
}

Err ScreenOpen(void)
{
	return ScreenResize() == SCREEN_FAILED;
}

int ScreenPoint(Int16 *x, Int16 *y)
{
	int px = *x - left, py = *y - top;
	if (!lcd.bits || px < 0 || py < 0 || px >= output(lcd.w) || py >= output(lcd.h)) return 0;
	if (gS.fullview) {
		if (px >= lcd.w - DANA_RAIL_W)
			px -= gS.w - gS.lw;
		else if (px >= DANA_RAIL_W) {
			px = DANA_RAIL_W + (px - DANA_RAIL_W) / gS.scale;
			py /= gS.scale;
		}
		*x = (Int16)px;
		*y = (Int16)py;
		return 1;
	}
	*x = (Int16)((enlarge ? px * 2 / 3 : px) / lcd.scale);
	*y = (Int16)((enlarge ? py * 2 / 3 : py) / lcd.scale);
	return 1;
}

void ScreenGame(Boolean playing)
{
	if (!playing) gS.smooth_y1 = 0;
	if (!!gS.fullview == !!playing) return;
#ifndef WIN32_PLATFORM_PSPC
	if (wide) {
		if (playing) {
			menu = lcd;
			lcd.w = dib_w;
			lcd.rowBytes = (UInt16)(dib_w * lcd.depth / 8);
			lcd.h = dib_h;
			gfx_init(&lcd);
		} else {
			lcd = menu;
		}
		left = (client_w - output(lcd.w)) / 2;
		top = (client_h - output(lcd.h)) / 2;
	} else
#endif
	if (lcd.w != DANA_SCREEN_W) return;
	ScreenDropKept();
	ScreenSpareDrop();
	gS = lcd;
	if (playing) {
		gS.bits += (DANA_RAIL_W << lcd.lg) >> 3;
		gS.w = lcd.w - 2 * DANA_RAIL_W;
		gS.lw = gS.w / gS.scale;
		gS.fullview = 1;
	}
}

Boolean ScreenDanaPane(Boolean right, Surface *s)
{
	if (!gS.fullview) return false;
	*s = lcd;
	if (right) s->bits += ((lcd.w - DANA_RAIL_W) << lcd.lg) >> 3;
	s->scale = 1;
	s->lh = s->h;
	s->w = s->lw = DANA_RAIL_W;
	return true;
}

#ifndef WIN32_PLATFORM_PSPC
/* Frame the fixed-size menu artwork. */
static void surround(void)
{
#ifndef SH3
	const UInt16 *pal = gfx_pal565();
#endif
	int x, y;
	for (y = 0; y < dib_h; y++) {
#ifdef SH3
		UInt8 *row = pixels + (dib_h - y - 1) * (dib_w / 2);
#else
		UInt16 *row = (UInt16 *)pixels + (dib_h - y - 1) * dib_w;
#endif
		int dy = y < top ? top - y : y - (top + lcd.h - 1);
		for (x = 0; x < dib_w; x++) {
			int dx = x < left ? left - x : x - (left + lcd.w - 1);
			int d = dx > dy ? dx : dy;
			if (d <= 0) x = left + lcd.w - 1;
#ifdef SH3
			else {
				UInt8 shade = d == 3 ? 0 : d < 3 ? 3 : 2;
				if (x & 1) row[x / 2] |= shade;
				else row[x / 2] = (UInt8)(shade << 4);
			}
#else
			else row[x] = pal[PAL_UI + (d == 3 ? UIC_BRASS : d < 3 ? UIC_SHADOW : UIC_TITLE)];
#endif
		}
	}
}
#endif

static void blit(int x, int y, int w, int h)
{
	int x1 = x + w, y1 = y + h, row, i;
	HDC dc;
#ifndef SH3
	const UInt16 *pal = gfx_pal565();
	int origin = gS.fullview ? DANA_RAIL_W : 0;
	To16 line = {0};
#endif
	if (!lcd.bits || w <= 0 || h <= 0) return;
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (x1 > lcd.w) x1 = lcd.w;
	if (y1 > lcd.h) y1 = lcd.h;
	if (x >= x1 || y >= y1) return;
#ifdef SH3
	x &= ~3;
	x1 = (x1 + 3) & ~3;
#else
	if (gS.smooth_y1 && y < gS.smooth_y1 && x < origin + gS.w && x1 > origin) {
		/* A moving sprite changes the edge blend of the adjacent pixels. */
		if (x > origin) x--;
		if (x1 < origin + gS.w) x1++;
		if (y > 0) y--;
		if (y1 < gS.smooth_y1) y1++;
	}
	if (enlarge) {
		x &= ~1;
		y &= ~1;
		x1 = (x1 + 1) & ~1;
		y1 = (y1 + 1) & ~1;
	}
	line.bits = gS.bits;
	line.srb = gS.rowBytes;
	line.width = gS.w;
	line.pal = pal;
	line.le = 1;
	line.smooth_y1 = gS.smooth_y1;
	line.x0 = (Int16)(x > origin ? x - origin : 0);
	line.x1 = (Int16)(x1 < origin + gS.w ? x1 - origin : gS.w);
#endif
	for (row = y; row < y1; row++) {
		const UInt8 *src = lcd.bits + row * lcd.rowBytes;
#ifdef SH3
		UInt8 *dst = pixels + (dib_h - row - 1) * (dib_w / 2);
		const UInt8 (*pair)[256] = grey_pair[row & 3];
		if (wide && !gS.fullview) dst += left / 2 - top * (dib_w / 2);
		for (i = x / 2; i < x1 / 2; i += 2) {
			dst[i] = pair[0][src[i]];
			dst[i + 1] = pair[1][src[i + 1]];
		}
#else
		int stride = dib_w;
		UInt16 *dst = (UInt16 *)pixels + (dib_h - output(row) - 1) * stride;
		static UInt16 expanded[480];
		int smooth = row > 0 && row + 1 < line.smooth_y1 && line.x0 < line.x1;
#ifdef HPC_ARM
		if (wide && !gS.fullview) dst += left - top * stride;
#endif
		if (smooth) {
			/* A zero output stride writes just this row of the bottom-up DIB.
			 * Only the unscaled layout has side panels. */
			line.d = (UInt8 *)(enlarge ? expanded : dst + origin);
			line.y0 = (Int16)row;
			line.y1 = (Int16)(row + 1);
			to16_run(&line);
		}
		if (enlarge) {
			/* Each even pixel and row is repeated. */
			int j = output(x);
			if (row & 1) dst -= stride;
			for (i = x; i < x1; i += 2, j += 3) {
				dst[j] = dst[j + 1] = smooth ? expanded[i] : pal[src[i]];
				dst[j + 2] = smooth ? expanded[i + 1] : pal[src[i + 1]];
			}
			if (!(row & 1))
				MemMove(dst - stride + output(x), dst + output(x), output(x1 - x) * 2);
		} else if (smooth) {
			for (i = x; i < origin; i++) dst[i] = pal[src[i]];
			for (i = origin + gS.w; i < x1; i++) dst[i] = pal[src[i]];
		} else {
			for (i = x; i < x1; i++) dst[i] = pal[src[i]];
		}
#ifdef HPC_ARM
		if (indexed && gS.fullview) {
			static const UInt8 rank[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
			const UInt8 *pattern = rank + ((row & 3) << 2);
			for (i = line.x0; i < line.x1; i++) {
				unsigned shade = src[origin + i] - PAL_SKY;
				if (shade < PAL_SKY_N)
					dst[origin + i] = sky[pattern[i & 3] ^ ((i ^ row) & 4)][shade];
			}
		}
#endif
#endif
	}
	dc = GetDC(ce_window);
	if (dc) {
#ifndef WIN32_PLATFORM_PSPC
		if (wide && !gS.fullview) {
			if (!x && !y && x1 == lcd.w && y1 == lcd.h) {
				surround();
				BitBlt(dc, 0, 0, dib_w, dib_h, memory, 0, 0, SRCCOPY);
			} else {
				BitBlt(dc, left + x, top + y, x1 - x, y1 - y, memory, left + x, top + y, SRCCOPY);
			}
		} else
#endif
		BitBlt(dc, left + output(x), top + output(y), output(x1 - x), output(y1 - y),
		       memory, output(x), output(y), SRCCOPY);
		ReleaseDC(ce_window, dc);
	}
}

void ScreenShow(const URect *d)
{
	blit(d->x + (gS.fullview ? DANA_RAIL_W : 0), d->y, d->w, d->h);
}

void ScreenDanaShow(Boolean right, Int16 y, Int16 h)
{
	if (gS.fullview) blit(right ? lcd.w - DANA_RAIL_W : 0, y, DANA_RAIL_W, h);
}

void ScreenShowAll(void)
{
	blit(0, 0, lcd.w, lcd.h);
}

static Surface *buffer(Surface *s)
{
	if (!gS.bits) return NULL;
	if (!s->bits) {
		*s = gS;
		s->bits = MemPtrNew(gS.rowBytes * gS.h);
	}
	return s->bits ? s : NULL;
}

Boolean ScreenKeep(void)
{
	if (!buffer(&kept)) return false;
	gfx_copy(&kept, &gS, 0, 0, gS.w, gS.h);
	kept.smooth_y1 = gS.smooth_y1;
	return true;
}

Surface *ScreenKept(void) { return kept.bits ? &kept : NULL; }
Surface *ScreenSpare(void) { return buffer(&spare); }
Surface *ScreenSpareHas(void) { return spare.bits ? &spare : NULL; }

Boolean ScreenKeepSpare(void)
{
	if (!spare.bits) return false;
	ScreenDropKept();
	kept = spare;
	spare.bits = NULL;
	return true;
}

void ScreenRestore(const URect *d)
{
	if (kept.bits) gfx_copy(&gS, &kept, d->x, d->y, d->w, d->h);
}

void ScreenRestoreAll(void)
{
	if (kept.bits) {
		gfx_copy(&gS, &kept, 0, 0, gS.w, gS.h);
		gS.smooth_y1 = kept.smooth_y1;
	}
}

/* Switch in one copy to avoid repeated full-screen transfers during flight. */
Boolean ScreenFadeFrom(const Surface *src, Int16 y1) { return false; }
void ScreenFadeDrop(void) {}

UInt32 ScreenDissolve(Int16 y1, UInt16 ms)
{
	blit(gS.fullview ? DANA_RAIL_W : 0, 0, gS.w, y1);
	return 0;
}

UInt32 ScreenDissolveTo(Surface *m, Int16 y1, UInt16 ms, ScreenStep step)
{
	gfx_copy(&gS, m, 0, 0, gS.w, gS.h);
	gS.smooth_y1 = m->smooth_y1;
	ScreenShowAll();
	return 0;
}

UInt32 ScreenPicType(void)
{
	/* The 560-wide title and menu only come in Pic2, even on a Jornada. */
	return gS.depth == 8 && gS.w != DANA_SCREEN_W ? 'Pic8' : 'Pic2';
}
