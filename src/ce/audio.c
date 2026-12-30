/* PlaySound keeps the WAV pointer until playback ends. Keep all the clips
 * in memory so swing presses don't have to wait for the card. */
#include "platform.h"
#include "audio.h"
#include "front.h"
#include "sound.h"
#include <mmsystem.h>

#define RATE 11025
#define BIRD1 SND_COUNT
#define BIRD2 (SND_COUNT + 1)
#define CLIPS (SND_COUNT + 2)

static UInt8 *wave[CLIPS];
static UInt8 mode, pending, current;
static Boolean chirping;
static DWORD ends, chirp;
static const UInt16 sample[CLIPS] = {
	0, 0, 0, 2001, 2002, 2003, 2004, 2005, 2006, 2007, 2008,
	0, 0, 0, 0, 0, 0, 2012, 2013, 2014, 0, 0, 2009, 2010
};

static UInt8 *make_wave(UInt32 n)
{
	UInt32 padded = n + (n & 1);
	UInt8 *p = MemPtrNew(44 + padded);
	if (!p) return NULL;
	/* PCM, unsigned 8-bit mono. CE targets are little endian. */
	memcpy(p, "RIFF    WAVEfmt ", 16);
	*(UInt32 *)(p + 4) = 36 + padded;
	*(UInt32 *)(p + 16) = 16;
	*(UInt16 *)(p + 20) = 1;
	*(UInt16 *)(p + 22) = 1;
	*(UInt32 *)(p + 24) = RATE;
	*(UInt32 *)(p + 28) = RATE;
	*(UInt16 *)(p + 32) = 1;
	*(UInt16 *)(p + 34) = 8;
	memcpy(p + 36, "data", 4);
	*(UInt32 *)(p + 40) = n;
	if (n & 1) p[44 + n] = 0;
	return p;
}

static void notes(UInt8 id, UInt16 ms, UInt16 a, UInt16 b, UInt16 c, UInt16 d)
{
	UInt16 freq[4];
	unsigned n = RATE * ms / 1000, i, j, count = d ? 4 : c ? 3 : b ? 2 : 1;
	UInt8 *p = wave[id] = make_wave(n * count);
	if (!p) return;
	freq[0] = a;
	freq[1] = b;
	freq[2] = c;
	freq[3] = d;
	p += 44;
	for (i = 0; i < count; i++) {
		unsigned phase = 0;
		for (j = 0; j < n; j++) {
			int amp = (n - j) * 26 / n;
			*p++ = (UInt8)(phase < RATE / 2 ? 128 + amp : 128 - amp);
			phase += freq[i];
			if (phase >= RATE) phase -= RATE;
		}
	}
}

UInt8 AudioOpen(void)
{
	int i;
	UInt16 size = 1;
	if (PrefGetAppPreferences('P386', 2, &mode, &size, true) == noPreferenceFound ||
	    size != 1 || mode >= SOUND_MODES) mode = SOUND_ON;
	for (i = 1; i < CLIPS; i++) {
		MemHandle h;
		const void *data;
		if (!sample[i] || !(h = DmGetResource('Snd8', sample[i]))) continue;
		data = MemHandleLock(h);
		wave[i] = make_wave(MemHandleSize(h));
		if (wave[i]) memcpy(wave[i] + 44, data, MemHandleSize(h));
		MemHandleUnlock(h);
		DmReleaseResource(h);
	}
	notes(SND_SWING, 14, 900, 0, 0, 0);
	notes(SND_CLICK, 10, 1600, 0, 0, 0);
	notes(SND_OOB, 190, 300, 220, 0, 0);
	notes(SND_HOLED, 110, 523, 659, 784, 1047);
	notes(SND_BIRDIE, 160, 392, 523, 659, 784);
	notes(SND_BOGEY, 210, 392, 370, 349, 0);
	notes(SND_MENU_MOVE, 8, 2000, 0, 0, 0);
	notes(SND_MENU_SELECT, 14, 1500, 0, 0, 0);
	notes(SND_CLUB_CHANGE, 12, 1150, 0, 0, 0);
	notes(SND_ACE, 140, 784, 1047, 1568, 2093);
	return mode;
}

void AudioClose(void)
{
	int i;
	PlaySoundW(NULL, NULL, 0);
	for (i = 1; i < CLIPS; i++)
		if (wave[i]) MemPtrFree(wave[i]);
}

void AudioSetMode(UInt8 setting)
{
	mode = setting;
	PrefSetAppPreferences('P386', 2, 1, &mode, 1, true);
	if (mode != SOUND_ON) {
		PlaySoundW(NULL, NULL, 0);
		current = pending = 0;
		chirping = false;
	}
}

static void start(UInt8 id, DWORD now)
{
	if (wave[id] && PlaySoundW((LPCWSTR)wave[id], NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT)) {
		current = id;
		ends = now + *(UInt32 *)(wave[id] + 40) * 1000 / RATE + 1;
	}
}

void AudioTick(Boolean birds, Boolean busy)
{
	DWORD now = GetTickCount();
	UInt8 id;
	if (current && (Int32)(now - ends) >= 0) current = 0;
	while ((id = snd_take()) != SND_NONE) {
		if (mode == SOUND_OFF || (mode == SOUND_FX && SND_IS_TUNE(id))) continue;
		/* Let the ball drop into the cup before playing the score. */
		if (current == SND_CUP && SND_IS_TUNE(id)) pending = id;
		else {
			pending = 0;
			start(id, now);
		}
	}
	if (pending && !current) {
		start(pending, now);
		pending = 0;
	}
	birds = birds && !busy && mode == SOUND_ON;
	if (birds && !chirping) chirp = now + 1500;
	chirping = birds;
	if (chirping && (Int32)(now - chirp) >= 0) {
		if (!current) start((UInt8)(BIRD1 + (now & 1)), now);
		chirp = now + 3000 + now % 6000;
	}
}

Int32 AudioWait(void)
{
	DWORD now = GetTickCount();
	Int32 wait;
	if (!pending && !chirping) return -1;
	wait = (Int32)((pending ? ends : chirp) - now);
	return wait > 0 ? wait : 1;
}
