#include <assert.h>
#include <stdio.h>
#include "screen.h"
#include "front.h"
#include "dana.h"
#include "pal.h"

RECT client;
uint8_t *bitmap;
static URect last;
static int ox, oy, pitch, rows;

void copy_rect(int x, int y, int w, int h, int sx, int sy)
{
	assert(x == ox + sx && y == oy + sy);
	assert(x + w <= client.right - (ox < 0 ? ox : 0) && y + h <= client.bottom - (oy < 0 ? oy : 0));
	last = (URect){sx, sy, w, h};
}

static void layout(int w, int h, int sw, int sh, int scale, int zoom)
{
	int x, y, dw = sw * zoom / 2, dh = sh * zoom / 2;
	URect corner = {sw - 1, sh - 1, 1, 1};
	client = (RECT){w, h};
	pitch = dw;
	rows = dh;
	ox = (w - dw) / 2;
	oy = (h - dh) / 2;
	assert(ScreenResize() == SCREEN_NEW);
	assert(ScreenResize() == SCREEN_SAME);
	assert(gS.w == sw && gS.h == sh && gS.scale == scale);
	assert(!ScreenKept() && !ScreenSpareHas());
	for (y = 0; y < sh; y++)
		for (x = 0; x < gS.rowBytes; x++)
			gS.bits[y * gS.rowBytes + x] = (uint8_t)(x + y);
	ScreenShowAll();
	assert(!last.x && !last.y && last.w == pitch && last.h == rows);
	for (y = 0; y < dh; y++) {
		for (x = 0; x < dw; x++) {
			int sx = x * 2 / zoom, sy = y * 2 / zoom, i = (rows - 1 - y) * pitch + x;
			Int16 tx = ox + x, ty = oy + y;
			assert(ScreenPoint(&tx, &ty) && tx == sx / scale && ty == sy / scale);
#ifdef SH3
			{
				int shade = ((sx / 2 + sy) >> (4 - 4 * (sx % 2))) & 15;
				int shown = (bitmap[i / 2] >> (4 - (i % 2) * 4)) & 15;
				assert(gS.depth == 4);
				assert(shown >= shade / 5 && shown <= (shade + 4) / 5);
			}
#else
			assert(((UInt16 *)bitmap)[i] == gfx_pal565()[(sx + sy) & 255]);
#endif
		}
	}
	assert(!ScreenPoint(&(Int16){ox - 1}, &(Int16){oy}));
	assert(!ScreenPoint(&(Int16){ox}, &(Int16){oy + dh}));
	assert(ScreenKeep() && ScreenSpare());
	gfx_fill(&gS, sw - 1, sh - 1, 1, 1, UIC_BLACK);
	ScreenShow(&corner);
	assert(last.x + last.w == dw && last.y + last.h == dh && last.w <= 4 && last.h <= 3);
	ScreenRestore(&corner);
}

#ifndef SH3
static void terrain(int zoom)
{
	int y, width = pitch, height = rows;
	int offset = gS.fullview ? DANA_RAIL_W : 0;
	int bytes = width * height * 2;
	UInt16 *copy = malloc(bytes);
	URect mark = {40, 20, 1, 1};
	int i = (height - 1 - 20 * zoom / 2) * width + offset;
	assert(copy);
	memset(gS.bits - (gS.fullview ? offset : 0), PAL_ROUGH, gS.rowBytes * gS.h);
	for (y = 0; y < gS.h; y++)
		memset(gS.bits + y * gS.rowBytes, PAL_GREEN, 41);
	gS.smooth_y1 = gS.h - 26;
	ScreenShowAll();
	assert(((UInt16 *)bitmap)[i] == gfx_pal565()[PAL_GREEN]);
	assert(((UInt16 *)bitmap)[i + 40 * zoom / 2] != gfx_pal565()[PAL_GREEN]);
	gS.bits[20 * gS.rowBytes + 40] = PAL_WHITE;
	ScreenShow(&mark);
	assert(last.w <= 6 && last.h <= 6);
	memcpy(copy, bitmap, bytes);
	ScreenShowAll();
	assert(!memcmp(copy, bitmap, bytes));
	free(copy);
}
#endif

#ifndef WIN32_PLATFORM_PSPC
static void handheld(void)
{
	Surface pane;
	int x, y, mx = ox, my = oy, scale = gS.scale;
	int mw = gS.w, mh = gS.h, height = client.bottom & ~1;
	ox = oy = 0;
	ScreenGame(true);
	assert(gS.fullview && gS.w == 448 && gS.h == height && gS.scale == scale);
	assert(gS.lw == 448 / scale && gS.lh == height / scale && gS.rowBytes == 640 * gS.depth / 8);
	assert(!ScreenKept() && !ScreenSpareHas());
	assert(ScreenDanaPane(false, &pane) && pane.bits + 96 * gS.depth / 8 == gS.bits);
	assert(pane.scale == 1 && pane.lh == height && pane.lw == 96);
	assert(ScreenDanaPane(true, &pane) && pane.bits == gS.bits + 448 * gS.depth / 8);
	assert(pane.scale == 1 && pane.lh == height && pane.lw == 96);
	ScreenDanaShow(true, height - 4, 4);
	assert(last.x == 544 && last.w == 96 && last.y == height - 4 && last.h == 4);
	for (y = 0; y < height; y++) for (x = 0; x < 640; x++) {
		Int16 tx = x, ty = y;
		assert(ScreenPoint(&tx, &ty));
		if (x < 96) assert(tx == x && ty == y);
		else if (x >= 544) assert(tx == x - 448 + gS.lw && ty == y);
		else assert(tx == 96 + (x - 96) / scale && ty == y / scale);
	}
#ifdef SH3
	memset(gS.bits - DANA_RAIL_W / 2, 0xff, gS.h * gS.rowBytes);
	ScreenShowAll();
	assert(last.w == 640 && last.h == height);
	for (x = 320 * (rows - height); x < 320 * rows; x++) assert(bitmap[x] == 0x33);
#else
	terrain(2);
	assert(last.w == 640 && last.h == height);
	if (scale == 2) {
		UInt16 *out = (UInt16 *)bitmap;
		int distinct = 0;
		URect patch = {0, 0, PAL_SKY_N * 8, 8};
		for (y = 0; y < 8; y++) for (x = 0; x < patch.w; x++)
			gS.bits[y * gS.rowBytes + x] = PAL_SKY + x / 8;
		ScreenShow(&patch);
		for (y = 0; y < 8; y++) for (x = 0; x < patch.w; x++) {
			UInt16 *row = out + (rows - 1 - y) * pitch + DANA_RAIL_W;
			if (height == 454) distinct += row[x] != row[x & ~7];
			else assert(row[x] == gfx_pal565()[PAL_SKY + x / 8]);
		}
		if (height == 454) assert(distinct > 256);
	}
#endif
	assert(ScreenKeep() && ScreenSpare());
	ox = mx;
	oy = my;
	ScreenGame(false);
	assert(!gS.fullview && gS.w == mw && gS.h == mh && gS.scale == scale);
	assert(!ScreenKept() && !ScreenSpareHas());
	ScreenShowAll();
	assert(last.w == 640 && last.h == mh);
}
#endif

static void wide(void)
{
#ifdef WIN32_PLATFORM_PSPC
	Surface pane;
#endif
	int id;
#ifdef WIN32_PLATFORM_PSPC
	layout(640, 240, 560, 160, 1, 2);
#else
	layout(640, 240, 640, 240, 1, 2);
#endif
	assert(ScreenPicType() == (gS.depth == 4 || gS.w == 560 ? 'Pic2' : 'Pic8'));
#ifdef SH3
	/* Every 4x4 patch should average within half a dot of its target. */
	for (id = 0; id < 16; id++) {
		URect patch = {0, 0, 4, 4};
		int sum = 0, y;
		for (y = 0; y < 4; y++) memset(gS.bits + y * gS.rowBytes, id * 17, 2);
		ScreenShow(&patch);
		for (y = 0; y < 4; y++) {
			uint8_t *row = bitmap + ((rows - oy - 1 - y) * pitch + ox) / 2;
			sum += (row[0] >> 4) + (row[0] & 15) + (row[1] >> 4) + (row[1] & 15);
		}
		assert(abs(sum * 5 - id * 16) <= 2);
	}
#endif
	for (id = 0; id < 2; id++) {
		int base = (gS.w == 560 ? PIC_DANA_TITLE : PIC_HPC_TITLE) + 10 * id;
		int band, depth = ScreenPicType() == 'Pic2' ? 2 : 8;
		for (band = 0; band < gS.h; band += depth == 2 ? 160 : 64) {
			char path[64];
			uint8_t data[65536];
			FILE *file;
			sprintf(path, "build/art/Pic%d-%d.bin", depth, base++);
			file = fopen(path, "rb");
			assert(file);
			assert(!gfx_pic_band(&gS, data, fread(data, 1, sizeof(data), file)));
			fclose(file);
		}
		ScreenShowAll();
	}
#ifndef WIN32_PLATFORM_PSPC
	handheld();
	layout(640, 214, 640, 240, 1, 2);
	handheld();
#else
	ScreenGame(true);
	assert(gS.fullview && gS.w == DANA_SCENE_W);
	assert(ScreenDanaPane(false, &pane) && pane.bits + pane.w * pane.depth / 8 == gS.bits);
	assert(ScreenDanaPane(true, &pane) && pane.bits == gS.bits + gS.w * gS.depth / 8);
	ScreenDanaShow(true, 33, 4);
	assert(last.x == 464 && last.w == 96 && last.y == 33 && last.h == 4);
#ifndef SH3
	terrain(2);
#endif
	ScreenGame(false);
	assert(!gS.fullview && gS.w == 560);
#endif
}

#ifndef SH3
static void preview(void)
{
	uint8_t data[65536], full[4 * PREVIEW_W * PREVIEW_H];
	Surface large = gS;
	FILE *file = fopen("build/art/Pic8-1200.bin", "rb");
	size_t n;
	int x, y;
	assert(file);
	n = fread(data, 1, sizeof(data), file);
	fclose(file);
	large.bits = full;
	large.w = large.rowBytes = 2 * PREVIEW_W;
	large.h = 2 * PREVIEW_H;
	large.scale = 2;
	gfx_init(&large);
	assert(!gfx_pic_band(&large, data, n));
	gfx_centre(&gS, 1);
	gS.ox += PREVIEW_X;
	gS.oy += PREVIEW_Y;
	assert(!gfx_pic_band(&gS, data, n));
	for (y = 0; y < PREVIEW_H; y++)
		for (x = 0; x < PREVIEW_W; x++)
			assert(gS.bits[(gS.oy + y) * gS.rowBytes + gS.ox + x] ==
			       full[2 * y * large.rowBytes + 2 * x]);
	gfx_centre(&gS, 0);
}
#endif

#ifdef WIN32_PLATFORM_PSPC
static void mobile(int landscape, int sc)
{
	Int16 x, y;
	layout((landscape ? 320 : 240) * sc, (landscape ? 240 : 320) * sc,
	       (landscape ? 224 : 160) * sc, (landscape ? 160 : 224) * sc, sc, 3);
	assert(ox <= 0 && oy <= 0 && pitch + ox >= client.right && rows + oy >= client.bottom);
	if (sc == 1) preview();
	ScreenGame(true);
	ox = landscape ? 4 * sc : 0;
	oy = landscape || sc == 2 ? 0 : 1;
	assert(!ScreenKept() && !ScreenSpareHas());
	assert(gS.w == (landscape ? 208 : 160) * sc && gS.h == (landscape ? 160 * sc : sc == 1 ? 212 : 426));
	terrain(3);
	ScreenGame(false);
	ox = landscape ? -8 * sc : 0;
	oy = landscape ? 0 : -8 * sc;
	ScreenShowAll();
	x = client.right / 2;
	y = client.bottom / 2;
	assert(ScreenPoint(&x, &y));
	assert(x == gS.lw / 2 && y == gS.lh / 2);
}
#endif

int main(void)
{
	wide();
#ifdef WIN32_PLATFORM_PSPC
	mobile(0, 1);
	mobile(1, 1);
	mobile(0, 2);
	mobile(1, 2);
#elif !defined(SH3)
	layout(640, 454, 640, 480, 2, 2);
	terrain(2);
#ifndef WIN32_PLATFORM_PSPC
	handheld();
#endif
	layout(640, 480, 640, 480, 2, 2);
	terrain(2);
#ifndef WIN32_PLATFORM_PSPC
	handheld();
	terrain(2);
#endif
	assert(ScreenPicType() == 'Pic8');
	layout(480, 640, 320, 426, 2, 3);
	layout(240, 320, 160, 212, 1, 3);
	terrain(3);
	preview();
	layout(320, 240, 208, 160, 1, 3);
	preview();
#endif
	ScreenClose();
	puts("CE screen OK");
	return 0;
}
