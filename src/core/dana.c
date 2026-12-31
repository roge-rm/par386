#include "dana.h"
#include "trig.h"

#ifdef __palmos__
#include <PalmOS.h>
#else
#include <stdlib.h>
#include <string.h>
#endif

#define RAIL_IN (DANA_RAIL_W - 4)
#ifdef PAR_CE
typedef struct {
	int16_t row, par, map, wind, book, pin, club, lie, shape, meter, nav, act;
} Rail;

static const Rail compact = { 13, 16, 30, 127, 143, 17, 32, 47, 62, DANA_METER_Y, 125, 143 };

/* Nine rows on the shot side. The map takes the middle five on the other. */
static Rail layout(int16_t h)
{
	Rail r;
	int16_t pitch;
	if (h < 180) return compact;
	pitch = (h - 2) / 9;
	r.row = pitch - 3;
	r.pin = r.par = 2 + pitch;
	r.map = r.club = 2 + 2 * pitch;
	r.lie = 2 + 3 * pitch;
	r.shape = 2 + 4 * pitch;
	r.book = r.act = h - pitch;
	r.wind = r.nav = r.act - pitch;
	r.meter = r.nav - pitch;
	return r;
}
/* Palm keeps these as constants to fit the Dana code segment. */
#define row_height(s) layout((s)->h).row
#define BOX_H r.row
#define PAR_Y r.par
#define MAP_Y r.map
#define WIND_Y r.wind
#define BOOK_Y r.book
#define PIN_Y r.pin
#define CLUB_Y r.club
#define LIE_Y r.lie
#define SHAPE_Y r.shape
#define METER_Y r.meter
#define NAV_Y r.nav
#define ACT_Y r.act
#else
#define row_height(s) 13
#define BOX_H 13
#define PAR_Y 16
#define MAP_Y 30
#define WIND_Y 127
#define BOOK_Y 143
#define PIN_Y 17
#define CLUB_Y 32
#define LIE_Y 47
#define SHAPE_Y 62
#define METER_Y DANA_METER_Y
#define NAV_Y 125
#define ACT_Y 143
#endif

static const char dirs[8][3] = { "N", "NW", "W", "SW", "S", "SE", "E", "NE" };

static int16_t SEC_DANA append(char *to, const char *from)
{
	int16_t n = 0;
	while (from[n]) { to[n] = from[n]; n++; }
	to[n] = 0;
	return n;
}

static uint8_t SEC_DANA same(const char *a, const char *b)
{
	while (*a && *a == *b) { a++; b++; }
	return *a == *b;
}

static void SEC_DANA face(Surface *s)
{
	ui_fill(s, 0, 0, s->lw, s->lh, UIC_PAPER);
	ui_bevel(s, 0, 0, s->lw, s->lh, UIC_WHITE, UIC_PAPER_DK);
}

/* The same raised buttons and recessed readouts as the main panel. */
static void SEC_DANA box(Surface *s, int16_t x, int16_t y, int16_t w, const char *t, uint8_t active)
{
	int16_t h = row_height(s), n = 0, room = (w - 4) / UI_CHAR;
	uint8_t reverse = active && s->depth == 1;
	while (n < room && t[n]) n++;
	ui_fill(s, x, y, w, h, reverse ? UIC_BLACK : active ? UIC_BRASS : s->depth < 8 ? UIC_WHITE : UIC_TITLE);
	ui_bevel(s, x, y, w, h, s->depth < 8 || !active ? UIC_INK : UIC_BRASS_LT,
	         s->depth < 8 || active ? UIC_BRASS_DK : UIC_WHITE);
#ifdef PAR_CE
	if (h >= 28 && w == RAIL_IN && active && n <= 5) {
		Surface big = *s;
		big.scale = 2;
		gfx_text(&big, x + w / 2 - n * UI_CHAR, y + (h - 16) / 2, t, n, UIC_INK);
		return;
	}
#endif
	ui_ctext(s, x + w / 2, y + (h - 7) / 2, t, n, reverse ? UIC_WHITE : s->depth < 8 || active ? UIC_INK : UIC_PAPER, -1);
}

static void SEC_DANA well(Surface *s, int16_t y, const char *t, uint8_t active)
{
	box(s, 2, y, RAIL_IN, t, active);
}

#ifdef PAR_CE
/* A title above the value on taller displays. */
static void readout(Surface *s, int16_t y, const char *label, const char *value, uint8_t active)
{
	int16_t h = layout(s->h).row, n = 0;
	Surface big = *s;
	well(s, y, "", active);
	while (n < 11 && label[n]) n++;
	ui_ctext(s, 48, y + (h - 26) / 2, label, n, active ? UIC_BRASS_DK : UIC_TEXT_HI, -1);
	n = 0;
	while (n < 11 && value[n]) n++;
	if (n <= 5) {
		big.scale = 2;
		gfx_text(&big, 48 - n * UI_CHAR, y + (h - 26) / 2 + 11, value, n, active ? UIC_INK : UIC_PAPER);
	} else ui_ctext(s, 48, y + (h - 26) / 2 + 15, value, n, active ? UIC_INK : UIC_PAPER, -1);
}

/* A north arrow and a yardstick fit above and below shorter holes. */
static void map_key(Surface *s, const RenderMap *m)
{
	int16_t i, y, w, n, yards = 100;
	char t[10];
	if (m->top < 30) return;
	y = (m->top - 21) / 2;
	ui_ctext(s, 48, y, "N", 1, UIC_TEXT_HI, -1);
	for (i = 0; i < 7; i++)
		ui_fill(s, 48 - i, y + 10 + i, 2 * i + 1, 1, UIC_BRASS);
	ui_fill(s, 47, y + 17, 3, 5, UIC_BRASS);
	while (yards > 1 && ((fixed)yards << 16) / m->ypp > 76) yards /= 2;
	w = (int16_t)(((fixed)yards << 16) / m->ypp);
	y = s->h - m->top + (m->top - 16) / 2;
	ui_fill(s, 48 - w / 2, y + 2, w, 1, UIC_BRASS);
	for (i = 0; i < 3; i++)
		ui_fill(s, 48 - w / 2 + i * w / 2, y, 1, 5, UIC_BRASS);
	n = play_num(t, yards);
	n += append(t + n, " yd");
	ui_ctext(s, 48, y + 9, t, n, UIC_TEXT_HI, -1);
}
#endif

static uint8_t SEC_DANA green_practice(const Play *p)
{
	return p->round && p->round->mode == MODE_GREEN;
}

static uint8_t SEC_DANA can_card(const Play *p)
{
	return p->round && !MODE_PRACTICE(p->round->mode);
}

static Surface SEC_DANA map_surface(const Surface *left)
{
	Surface s = *left;
#ifdef PAR_CE
	Rail r = layout(left->h);
#endif
	s.bits += MULU16(MAP_Y, s.rowBytes);
	s.h = s.lh = WIND_Y - MAP_Y - 1;
	s.fullview = 1;
	return s;
}

static uint8_t SEC_DANA can_book(uint8_t state, uint8_t view, uint8_t cpu)
{
	return state == PS_AIM && view != PLAY_CARD && !cpu;
}

static void SEC_DANA left_labels(Surface *s, const Play *p)
{
#ifdef PAR_CE
	Rail r = layout(s->h);
#endif
	const Hole *h = p->rv.hole;
	char t[20];
	int16_t n;

	play_num(t + append(t, "Hole "), h->number);
#ifdef PAR_CE
	if (BOX_H >= 28) readout(s, 2, "Hole", t + 5, 0);
	else
#endif
	well(s, 2, t, 0);
	n = append(t, "Par ");
	n += play_num(t + n, h->par);
	n += append(t + n, " ");
	n += play_num(t + n, h->tees[h->tee].yards);
	append(t + n, "y");
#ifdef PAR_CE
	if (BOX_H >= 28) {
		t[5] = 0;
		readout(s, PAR_Y, t, t + 6, 0);
	} else
#endif
	well(s, PAR_Y, t, 0);
	n = append(t, "Wind ");
	if (p->wind_mph) {
		uint8_t dir = (uint8_t)(((uint16_t)(p->wind_dir - ANG_90 + 4096) >> 13) & 7);
		n += append(t + n, dirs[dir]);
		n += append(t + n, " ");
	}
	n += play_num(t + n, p->wind_mph);
#ifdef PAR_CE
	if (BOX_H >= 28) {
		append(t + n, " mph");
		readout(s, WIND_Y, "Wind", t + 5, 0);
	} else
#endif
	well(s, WIND_Y, t, 0);
	ui_fill(s, 2, BOOK_Y, RAIL_IN, BOX_H, UIC_PAPER);
	if (can_book(p->state, p->view, p->cpu)) {
		box(s, 2, BOOK_Y, 44, "Book", 1);
		box(s, 50, BOOK_Y, 44, "Menu", 1);
	}
}

static vec2 SEC_DANA map_target(const Play *p, uint16_t carry)
{
	fixed r = (fixed)carry << 16;
	if (p->target_set) return p->target;
	if (p->club == CLUB_PT) r = p->range;
	return vec2_make(p->rv.ball.x + fix_mulq14(r, icos(p->aim)),
	                 p->rv.ball.y + fix_mulq14(r, isin(p->aim)));
}

static void SEC_DANA locate(const RenderMap *m, const BallPt *p, int16_t *x, int16_t *y)
{
	*x = (int16_t)(m->left + ((fixed)p->x * 4096) / m->ypp);
	*y = (int16_t)(m->top + (m->length - (fixed)p->y * 4096) / m->ypp);
}

static void SEC_DANA trace(Surface *s, const RenderMap *m, const BallPt *from, const BallPt *to,
                           int16_t *lo, int16_t *hi)
{
	int16_t x0, y0, x1, y1, dx, dy, n, i;
	locate(m, from, &x0, &y0);
	locate(m, to, &x1, &y1);
	dx = x1 - x0;
	dy = y1 - y0;
	n = dx < 0 ? -dx : dx;
	if (dy > n || -dy > n) n = dy < 0 ? -dy : dy;
	if (n > 400) return;
	if (y0 < *lo) *lo = y0;
	if (y1 < *lo) *lo = y1;
	if (y0 > *hi) *hi = y0;
	if (y1 > *hi) *hi = y1;
	if (!n) {
		gfx_fill(s, x0, y0, 1, 1, UIC_WHITE);
		return;
	}
	for (i = 0; i <= n; i++)
		gfx_fill(s, x0 + (int16_t)((int32_t)dx * i / n),
		         y0 + (int16_t)((int32_t)dy * i / n), 1, 1, UIC_WHITE);
}

/* Restore the old marker before drawing points over that part of the trail. */
static void SEC_BALL unmark(DanaPanels *d, Surface *s)
{
	uint8_t i;
	if (!d->marker_count) return;
	for (i = 0; i < 3; i++) {
		uint8_t *q = s->bits + MULU16(d->marker_y + i, s->rowBytes) + d->marker_first;
		uint8_t k;
		for (k = 0; k < d->marker_count; k++) q[k] = d->marker_bytes[i * 3 + k];
	}
	d->marker_count = 0;
}

static void SEC_DANA mark(DanaPanels *d, Surface *s, const BallPt *p)
{
	int16_t x, y, first, last;
	uint8_t i;
	locate(&d->map, p, &x, &y);
	if (x <= 0 || y <= 0 || x + 1 >= s->w || y + 1 >= s->h) return;
	first = (int16_t)(((uint16_t)(x - 1) << s->lg) >> 3);
	last = (int16_t)(((uint16_t)(x + 1) << s->lg) >> 3);
	d->marker_first = (uint8_t)first;
	d->marker_count = (uint8_t)(last - first + 1);
	d->marker_y = y - 1;
	for (i = 0; i < 3; i++) {
		const uint8_t *q = s->bits + MULU16(y - 1 + i, s->rowBytes) + first;
		uint8_t k;
		for (k = 0; k < d->marker_count; k++) d->marker_bytes[i * 3 + k] = q[k];
	}
	gfx_fill(s, x - 1, y - 1, 3, 3, UIC_BLACK);
	gfx_fill(s, x, y, 1, 1, UIC_WHITE);
}

static int SEC_DANA left_map(DanaPanels *d, Surface *pane, const Play *p, const vec2 *target)
{
	Surface cache = *pane;
	uint16_t len = (uint16_t)((pane->w << pane->lg) >> 3), y;
	uint8_t reused = d->map_cache && d->hole == p->rv.hole &&
	                 d->hole_number == p->rv.hole->number && d->tee == p->rv.hole->tee;

	if (d->keep_map && !d->map_cache) {
#ifdef __palmos__
		UInt32 free, largest;
		MemHeapFreeBytes(0, &free, &largest);
		if (largest >= MULU16(len, pane->h) + 32768UL)
			d->map_cache = MemPtrNew(MULU16(len, pane->h));
#else
		d->map_cache = malloc(MULU16(len, pane->h));
#endif
	}
	if (!d->map_cache) return render_target_map(pane, &p->rv, &d->map, target, NULL) == 0;
	cache.bits = d->map_cache;
	cache.rowBytes = len;
	if (!reused && render_side_map_base(&cache, &p->rv, &d->map) < 0) {
		dana_drop(d);
		return 0;
	}
	for (y = 0; y < pane->h; y++) {
		uint8_t *to = pane->bits + MULU16(y, pane->rowBytes);
		const uint8_t *from = cache.bits + MULU16(y, len);
#ifdef __palmos__
		MemMove(to, from, len);
#else
		memcpy(to, from, len);
#endif
	}
	render_side_map_markers(pane, &p->rv, &d->map, target);
	return 1;
}

static uint8_t SEC_DANA left_draw(DanaPanels *d, Surface *s, const Play *p, uint16_t carry)
{
	const Hole *h = p->rv.hole;
	int16_t point = -1;
	uint8_t change = can_book(d->state, d->view, d->cpu) != can_book(p->state, p->view, p->cpu);
#ifdef PAR_CE
	Rail r = layout(s->h);
#endif
	Surface pane = map_surface(s);
	vec2 target = map_target(p, carry);
	uint8_t base = !d->map_ready || h != d->hole || h->number != d->hole_number ||
	               h->tee != d->tee || d->ball.x != p->rv.ball.x || d->ball.y != p->rv.ball.y ||
	               d->target.x != target.x || d->target.y != target.y || d->pin != p->rv.pin ||
	               d->map_stroke != p->stroke || d->map_player != p->cur;

	if (p->state >= PS_FLY && p->have_shot && p->shot.n)
		point = p->state == PS_FLY ? p->shown : p->shot.n - 1;
	if (point < 0) point = -1;
	if (point < d->shown) base = 1;
	if (base) {
		face(s);
		d->map_ready = left_map(d, &pane, p, &target);
#ifdef PAR_CE
		if (d->map_ready && s->h >= 180) map_key(&pane, &d->map);
#endif
		d->marker_count = 0;
		d->shown = -1;
		d->hole = h;
		d->hole_number = h->number;
		d->tee = h->tee;
		d->ball = p->rv.ball;
		d->target = target;
		d->pin = p->rv.pin;
		d->map_stroke = p->stroke;
		d->map_player = p->cur;
	}
	if (base || change || d->wind != p->wind_mph || d->direction != p->wind_dir) {
		left_labels(s, p);
		d->map_y = 0;
		d->map_h = s->h;
	} else {
		if (point == d->shown) return 0;
		d->map_h = 0;
	}
	if (d->map_ready && point >= 0 && point < p->shot.n && point > d->shown) {
		int16_t i = d->shown < 1 ? 1 : d->shown + 1;
		int16_t lo = d->marker_count ? d->marker_y : pane.h;
		int16_t hi = d->marker_count ? d->marker_y + 2 : -1;
		unmark(d, &pane);
		for (; i <= point; i++) trace(&pane, &d->map, &p->shot.path[i - 1], &p->shot.path[i], &lo, &hi);
		if (p->shot.result != SHOT_HOLED || point < p->shot.n - 1)
			mark(d, &pane, &p->shot.path[point]);
		d->shown = point;
		if (!d->map_h) {
			if (d->marker_count) {
				if (d->marker_y < lo) lo = d->marker_y;
				if (d->marker_y + 2 > hi) hi = d->marker_y + 2;
			}
			if (lo < 0) lo = 0;
			if (hi >= pane.h) hi = pane.h - 1;
			if (hi >= lo) {
				d->map_y = MAP_Y + lo;
				d->map_h = hi - lo + 1;
			}
		}
	}
	d->wind = p->wind_mph;
	d->direction = p->wind_dir;
	return d->map_h ? DANA_LEFT : 0;
}

static int16_t SEC_UI meter_x(int16_t pos)
{
	#if defined(PAR_CE) && defined(SH3)
	return (int16_t)(6 + (int32_t)pos * (DANA_RAIL_W - 13) / (MTR_W * 16));
#else
	return (int16_t)(4 + (int32_t)pos * (DANA_RAIL_W - 8) / (MTR_W * 16));
#endif
}

#if defined(PAR_CE) && defined(SH3)
/* Leave both ends of the snap and pace marks visible as the cursor passes. */
static void grey_track(Surface *s, const Play *p, const Rail *rail, int16_t mark, int16_t power)
{
	int16_t y = rail->meter, h = rail->row, i;
	int16_t snap = meter_x(MTR_SNAP * 16);
	int16_t goal = p->club == CLUB_PT ? meter_x((MTR_SNAP + p->putt_tick) * 16) : snap;

	ui_fill(s, 2, y, RAIL_IN, h, UIC_BLACK);
	ui_bevel(s, 2, y, RAIL_IN, h, UIC_WHITE, UIC_WHITE);
	if (power > snap) ui_fill(s, snap, y + 5, power - snap, h - 10, UIC_PAPER_DK);
	for (i = 1; i <= 4; i++)
		ui_fill(s, snap + (meter_x(MTR_W * 16) - snap) * i / 4, y + 1, 1, 3, UIC_WHITE);
	ui_fill(s, goal - 1, y + 1, 3, h - 2, UIC_WHITE);
	ui_fill(s, goal - 3, y + 1, 7, 2, UIC_WHITE);
	ui_fill(s, goal - 3, y + h - 3, 7, 2, UIC_WHITE);
	if (p->state == PS_AIM) return;
	if (mark < 6) mark = 6;
	if (mark > 89) mark = 89;
	ui_fill(s, mark - 3, y + 3, 7, h - 6, UIC_BLACK);
	ui_fill(s, mark - 2, y + 4, 5, h - 8, UIC_WHITE);
	ui_fill(s, mark - 1, y + 5, 3, h - 10, UIC_BLACK);
}
#endif

static void SEC_UI meter(Surface *s, const Play *p)
{
#ifdef PAR_CE
	Rail r = layout(s->h);
#endif
	int16_t snap = meter_x(MTR_SNAP * 16);
	int16_t mark_x = meter_x(p->mpos), power_x = meter_x(p->state == PS_UP ? p->mpos : p->turn);
#if defined(PAR_CE) && defined(SH3)
	if (p->state == PS_AIM) power_x = snap;
	grey_track(s, p, &r, mark_x, power_x);
#else
	int16_t split = mark_x < snap ? snap : mark_x;
#ifdef PAR_CE
	int16_t i;
	if (p->state == PS_AIM) mark_x = power_x = split = snap;
#endif
	ui_fill(s, 2, METER_Y, RAIL_IN, BOX_H, UIC_TITLE);
	ui_bevel(s, 2, METER_Y, RAIL_IN, BOX_H, UIC_INK, UIC_WHITE);
	ui_fill(s, 3, METER_Y + 3, RAIL_IN - 2, BOX_H - 6, UIC_BLACK);
	if (split > snap) ui_fill(s, snap, METER_Y + 4, split - snap, BOX_H - 8, UIC_BRASS);
	if (power_x > split) ui_fill(s, split, METER_Y + 4, power_x - split, BOX_H - 8, UIC_BRASS_LT);
#ifdef PAR_CE
	if (BOX_H > 13)
		for (i = 1; i <= 4; i++)
			ui_fill(s, snap + (92 - snap) * i / 4, METER_Y + 2, 1, 4, UIC_PAPER);
#endif
	ui_fill(s, snap, METER_Y + 2, 1, BOX_H - 4, UIC_TEXT_HI);
	if (p->club == CLUB_PT) {
		int16_t pace = meter_x((MTR_SNAP + p->putt_tick) * 16);
		if (s->depth < 8) {
			ui_fill(s, pace, METER_Y + BOX_H - 5, 1, 4, UIC_WHITE);
			ui_fill(s, pace - 1, METER_Y + BOX_H - 2, 3, 1, UIC_WHITE);
		} else ui_fill(s, pace, METER_Y + BOX_H - 5, 1, 4, UIC_TEE);
	}
#endif
#ifdef PAR_CE
	if (p->state == PS_AIM) return;
	if (BOX_H > 13) {
		char t[14];
		int16_t span = (MTR_W - MTR_SNAP) * 16;
		int16_t at = (p->state == PS_UP ? p->mpos : p->turn) - MTR_SNAP * 16;
		int16_t n = append(t, "Power ");
		n += play_num(t + n, at > 0 ? ((int32_t)at * 100 + span / 2) / span : 0);
		append(t + n, "%");
		if (BOX_H >= 28) readout(s, NAV_Y, "Power", t + 6, 0);
		else well(s, NAV_Y, t, 0);
	}
#endif
#if !defined(PAR_CE) || !defined(SH3)
	if (s->depth < 8) {
		/* Keep the marker inside the well at either end of the track. */
		if (mark_x < 5) mark_x = 5;
		if (mark_x > DANA_RAIL_W - 6) mark_x = DANA_RAIL_W - 6;
		ui_fill(s, mark_x - 2, METER_Y + 2, 5, BOX_H - 4, UIC_WHITE);
		ui_fill(s, mark_x - 1, METER_Y + 3, 3, BOX_H - 6, UIC_BLACK);
	} else ui_fill(s, mark_x, METER_Y + 2, 1, BOX_H - 4, UIC_WHITE);
#endif
}

static int16_t SEC_DANA wrap(Surface *s, int16_t y, const char *t)
{
	char line[12];
	int16_t n, space, i;
	while (*t) {
		space = 0;
		for (n = 0; n < 11 && t[n]; n++)
			if (t[n] == ' ') space = n;
		if (t[n] && t[n] != ' ' && space) n = space;
		for (i = 0; i < n; i++) line[i] = t[i];
		line[n] = 0;
		well(s, y, line, 0);
		y += row_height(s) + 1;
		t += n;
		while (*t == ' ') t++;
	}
	return y;
}

static uint8_t SEC_DANA card_back(const Play *p)
{
#ifdef PAR_CE
	if (p->geo.fullview && p->geo.h >= 180) return p->card == CARD_BOOK || p->card == CARD_VIEW;
#endif
	return p->card == CARD_CLUB || p->card == CARD_BOOK || p->card == CARD_STATS || p->card == CARD_VIEW;
}

#ifdef PAR_CE
static uint16_t target_yards(const Play *p)
{
	if (p->view == PLAY_MAP && p->state == PS_AIM && !p->cpu)
		return (uint16_t)((vec2_len(vec2_sub(p->target, p->rv.ball)) + FIX_HALF) >> 16);
	return p->target_set ? (uint16_t)((p->target_range + FIX_HALF) >> 16) : 0;
}

static void shot_details(Surface *s, const Rail *r, const Play *p, uint16_t carry)
{
	char t[20];
	uint16_t target = p->view == PLAY_MAP ? 0 : target_yards(p);
	int16_t n, y = r->shape + r->pin - 2;
	const char *label = target ? "Target" : p->club == CLUB_PT ? "Range" : "Carry";
	if (p->club == CLUB_PT) {
		n = append(t, "Pace ");
		n += play_num(t + n, (p->putt_tick * 100 + (MTR_W - MTR_SNAP) / 2) / (MTR_W - MTR_SNAP));
		append(t + n, "%");
		well(s, r->shape, t, 0);
	}
	n = append(t, label);
	t[n++] = ' ';
	if (!target && p->club == CLUB_PT) {
		n += play_num(t + n, (p->range >> 16) * 3);
		append(t + n, "ft");
	} else {
		n += play_num(t + n, target ? target : carry);
		append(t + n, "y");
	}
	if (r->row >= 28) readout(s, y, label, t + (target ? 7 : 6), 0);
	else well(s, y, t, 0);
	if (p->view == PLAY_MAP && p->state == PS_AIM && !p->cpu) {
		n = append(t, "Aim ");
		n += play_num(t + n, target_yards(p));
		append(t + n, "y");
		if (r->row >= 28) readout(s, r->meter, "Aim", t + 4, 0);
		else well(s, r->meter, t, 0);
	} else if (p->state == PS_AIM) meter(s, p);
}
#endif

static void SEC_DANA right_body(Surface *s, const Play *p, const char *action, uint16_t distance, uint16_t carry)
{
#ifdef PAR_CE
	Rail r = layout(s->h);
#endif
	char t[18];
	int16_t n;
	uint8_t aim = p->state == PS_AIM && !p->cpu;
	uint8_t swing = p->state == PS_UP || p->state == PS_DOWN;

	face(s);
	if (p->view == PLAY_CARD) {
		const char *title = p->card == CARD_CLUB ? "Clubs" : p->card == CARD_BOOK ? "Yardage" :
		                    p->card == CARD_STATS ? "Round stats" : p->board ? "Leaders" : "Scorecard";
		well(s, 2, title, 0);
		if (p->round) {
			uint8_t player = p->card == CARD_STATS ? p->stat_player : p->cur;
			well(s, PIN_Y, p->round->pl[player].name, 0);
		}
#ifdef PAR_CE
		if (BOX_H > 13 && p->rv.hole) wrap(s, CLUB_Y, p->rv.hole->name);
#endif
		if (card_back(p)) well(s, NAV_Y, p->card == CARD_BOOK ? "Map" : "Back", 1);
#ifdef PAR_CE
		if (BOX_H > 13 && p->card == CARD_BOOK) return;
#endif
		well(s, ACT_Y, "Select", 1);
		return;
	}
	play_num(t + append(t, "Shot "), p->stroke);
#ifdef PAR_CE
	if (BOX_H >= 28) readout(s, 2, "Shot", t + 5, 0);
	else
#endif
	well(s, 2, t, 0);
	if (p->state >= PS_RESULT) {
		int16_t y = wrap(s, CLUB_Y, p->msg1);
		wrap(s, y + 5, p->msg2);
		if (p->state == PS_RESULT && p->mishit && p->shot.result == SHOT_OK &&
		    !p->shot.lip && p->club != CLUB_PT) well(s, NAV_Y, "Mis-hit", 0);
		if (action) well(s, ACT_Y, action, 1);
		return;
	}
	n = append(t, p->club == CLUB_PT ? "Cup " : "Pin ");
	if (p->club == CLUB_PT && !distance) n += append(t + n, "<1");
	else n += play_num(t + n, distance);
	append(t + n, p->club == CLUB_PT ? " ft" : "y");
#ifdef PAR_CE
	if (BOX_H >= 28) {
		readout(s, PIN_Y, p->club == CLUB_PT ? "Cup" : "Pin", t + 4, 0);
		readout(s, CLUB_Y, "Club", ball_club_name(p->club), aim && p->view == PLAY_SCENE && p->lie != LIE_GREEN);
		readout(s, LIE_Y, "Lie", ball_lie_name(p->lie), 0);
	} else
#endif
	{
		well(s, PIN_Y, t, 0);
#ifdef PAR_CE
		if (BOX_H > 13 && (!p->target_set || p->view == PLAY_MAP))
			append(t + append(t, "Club "), ball_club_name(p->club));
		else
#endif
		{
			n = append(t, ball_club_name(p->club));
			if (p->club != CLUB_PT) {
				n += append(t + n, " ");
				play_num(t + n, carry);
			}
		}
		well(s, CLUB_Y, t, aim && p->view == PLAY_SCENE && p->lie != LIE_GREEN);
		well(s, LIE_Y, ball_lie_name(p->lie), 0);
	}
#ifdef PAR_CE
	if (BOX_H > 13) shot_details(s, &r, p, carry);
#endif
	if (p->club != CLUB_PT) well(s, SHAPE_Y, ball_shape_name(p->shape), aim && p->view == PLAY_SCENE);
	if (swing) {
		meter(s, p);
		well(s, ACT_Y, p->state == PS_UP ? "Power" : "Snap", 1);
	} else if (aim && p->view == PLAY_SCENE) {
#ifdef PAR_CE
		if (BOX_H > 13 && !can_card(p) && !green_practice(p)) well(s, NAV_Y, "Map", 1);
		else
#endif
		box(s, 2, NAV_Y, 44, "Map", 1);
		if (can_card(p)) box(s, 50, NAV_Y, 44, "Card", 1);
		if (green_practice(p)) box(s, 50, NAV_Y, 44, p->round->repeat ? "Rpt+" : "Rpt", 1);
		well(s, ACT_Y, p->club == CLUB_PT ? "Putt" : "Swing", 1);
	} else if (aim) {
#ifdef PAR_CE
		if (BOX_H > 13) box(s, 2, NAV_Y, can_card(p) ? 44 : RAIL_IN, p->map_near ? "Hole" : "Near", 1);
#endif
		if (can_card(p)) box(s, 50, NAV_Y, 44, "Card", 1);
		well(s, ACT_Y, "Back", 1);
	}
}

static uint8_t SEC_DANA right_draw(DanaPanels *d, Surface *s, const Play *p, uint16_t distance, uint16_t carry)
{
	const char *action = play_dana_action(p);
	uint8_t repeat = green_practice(p) && p->round->repeat;
	uint8_t swing = p->state == PS_UP || p->state == PS_DOWN;
	uint8_t changed = DANA_RIGHT;
	uint8_t new_body = !d->right_ready || d->view != p->view || d->state != p->state ||
	                   d->club != p->club || d->lie != p->lie || d->shape != p->shape ||
	                   d->stroke != p->stroke || d->player != p->cur || d->repeat != repeat ||
	                   (p->view == PLAY_CARD && (d->card != p->card || d->board != p->board ||
	                    (p->card == CARD_STATS && d->card_player != p->stat_player))) ||
	                   d->cpu != p->cpu || d->action != action || d->distance != distance ||
	                   d->carry != carry || !same(d->msg1, p->msg1) || !same(d->msg2, p->msg2);
#ifdef PAR_CE
	if (p->view == PLAY_MAP && d->map_near != p->map_near) new_body = 1;
	d->map_near = p->map_near;
	if (d->target_yards != target_yards(p) || (p->club == CLUB_PT && d->putt_tick != p->putt_tick))
		new_body = 1;
	d->target_yards = target_yards(p);
#endif
	if (new_body) {
		right_body(s, p, action, distance, carry);
		d->view = p->view;
		d->state = p->state;
		d->club = p->club;
		d->lie = p->lie;
		d->shape = p->shape;
		d->stroke = p->stroke;
		d->player = p->cur;
		d->repeat = repeat;
		d->cpu = p->cpu;
		d->action = action;
		d->card = p->card;
		d->board = p->board;
		d->card_player = p->stat_player;
		d->distance = distance;
		d->carry = carry;
		append(d->msg1, p->msg1);
		append(d->msg2, p->msg2);
		d->right_ready = 1;
	} else if (swing && (d->meter != p->mpos || d->turn != p->turn || d->putt_tick != p->putt_tick)) {
		meter(s, p);
		changed = DANA_METER;
	} else return 0;
	d->meter = p->mpos;
	d->turn = p->turn;
	d->putt_tick = p->putt_tick;
	return changed;
}

void dana_drop(DanaPanels *d)
{
	if (d->map_cache) {
#ifdef __palmos__
		MemPtrFree(d->map_cache);
#else
		free(d->map_cache);
#endif
		d->map_cache = NULL;
	}
	d->keep_map = 0;
}

void dana_reset(DanaPanels *d)
{
	dana_drop(d);
	d->keep_map = 1;
	d->map_ready = d->right_ready = d->marker_count = 0;
	d->state = d->view = d->cpu = 0;
	d->shown = -1;
}

uint8_t dana_draw(DanaPanels *d, Surface *left, Surface *right, const Play *p)
{
	uint16_t carry = ball_shape_carry(p->club, p->lie, p->shape);
	uint8_t changed;
#ifdef PAR_CE
	Rail r;
#endif
	if (p->left_layout) {
		Surface *swap = left;
		left = right;
		right = swap;
	}
#ifdef PAR_CE
	r = layout(right->h);
	if (d->pane_h != left->h) dana_reset(d);
	d->pane_h = left->h;
	d->meter_y = r.meter;
	d->meter_h = (r.row > 13 ? r.nav - r.meter : 0) + r.row;
#endif
	if (d->pane_lg != left->lg || d->pane_stride != left->rowBytes) dana_reset(d);
	if (d->left_dest != left->bits) d->map_ready = 0;
	if (d->right_dest != right->bits) d->right_ready = 0;
	d->pane_lg = left->lg;
	d->pane_stride = left->rowBytes;
	d->left_dest = left->bits;
	d->right_dest = right->bits;
	changed = left_draw(d, left, p, carry);
	changed |= right_draw(d, right, p, play_dana_distance(p), carry);
	if (p->left_layout)
		changed = (changed & DANA_METER) | ((changed & DANA_LEFT) << 1) | ((changed & DANA_RIGHT) >> 1);
	return changed;
}

#define ON_ROW(top) (y >= (top) && y < (top) + BOX_H)

int dana_tap(const DanaPanels *d, Play *p, uint8_t pane, int16_t x, int16_t y, uint32_t now)
{
#ifdef PAR_CE
	Rail r = layout(d->pane_h);
#endif
	if (x < 2 || x >= DANA_RAIL_W - 2) return 0;
	if (p->left_layout) pane ^= DANA_LEFT | DANA_RIGHT;
	if (pane == DANA_LEFT && can_book(p->state, p->view, p->cpu)) {
		if (ON_ROW(BOOK_Y)) {
			if (x >= 50) return PL_BACK;
			if (x >= 46) return 0;
			if (p->view == PLAY_SCENE) play_key(p, KEY_MAP, now);
			return play_key(p, KEY_UP, now);
		}
		if (d->map_ready && y >= MAP_Y && y < WIND_Y - 1) {
			vec2 point;
			point.x = fix_muli(d->map.ypp, x - d->map.left) + d->map.ypp / 2;
			point.y = d->map.length - fix_muli(d->map.ypp, y - MAP_Y - d->map.top) - d->map.ypp / 2;
			return play_dana_aim(p, point);
		}
	}
	if (pane == DANA_RIGHT) {
		if (p->view == PLAY_CARD && ON_ROW(NAV_Y) && card_back(p))
			return play_key(p, p->card == CARD_VIEW ? KEY_CARD : KEY_BACK, now);
#ifdef PAR_CE
		if (BOX_H > 13 && p->view == PLAY_CARD && p->card == CARD_BOOK) return 0;
#endif
		if (ON_ROW(ACT_Y) || ((p->state == PS_UP || p->state == PS_DOWN) && ON_ROW(METER_Y)))
			return play_key(p, KEY_SELECT, now);
		if (p->state != PS_AIM || p->cpu || p->view == PLAY_CARD) return 0;
		if (ON_ROW(CLUB_Y) && p->view == PLAY_SCENE) return play_dana_clubs(p);
		if (ON_ROW(SHAPE_Y) && p->view == PLAY_SCENE && p->club != CLUB_PT)
			return play_key(p, KEY_SHAPE, now);
		if (ON_ROW(NAV_Y)) {
#ifdef PAR_CE
			if (BOX_H > 13 && p->view == PLAY_MAP && (x < 46 || !can_card(p)))
				return play_key(p, KEY_DOWN, now);
			if (BOX_H > 13 && !can_card(p) && !green_practice(p) && p->view == PLAY_SCENE)
				return play_key(p, KEY_MAP, now);
#endif
			if (x < 46 && p->view == PLAY_SCENE) return play_key(p, KEY_MAP, now);
			if (x >= 50 && (can_card(p) || (green_practice(p) && p->view == PLAY_SCENE)))
				return play_key(p, KEY_CARD, now);
		}
	}
	return 0;
}
