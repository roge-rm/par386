/* Windows CE window and event loop. The Palm and CE builds share the game
 * controller, including the save format, draw-ahead work and shot timing. */
#include "platform.h"
#ifdef WIN32_PLATFORM_PSPC
#include <aygshell.h>
#endif

HWND ce_window;
static DWORD pen_after, key_after;
#define EvtFlushPenQueue() (pen_after = GetTickCount())
#define EvtFlushKeyQueue() (key_after = GetTickCount())
/* Give the message loop a turn after each slice of the next scene. */
#define EvtSysEventAvail(ignore) true
#define EvtEventAvail() true
#include "../palm/main.c"

static int ready;
static const WCHAR title[] = L"Par 386";
static HICON small_icon;

static void Quit(void)
{
	if (!gQuitting) {
		gQuitting = true;
		PostQuitMessage(0);
	}
}

static void FitWindow(HWND w)
{
#ifdef WIN32_PLATFORM_PSPC
	SHFullScreen(w, SHFS_HIDETASKBAR | SHFS_HIDESIPBUTTON | SHFS_HIDESTARTICON);
#else
	/* Keep the bottom row of buttons above the taskbar. */
	RECT area;
	if (SystemParametersInfo(SPI_GETWORKAREA, 0, &area, 0) &&
	    ((area.right - area.left >= 320 && area.bottom - area.top >= 320) ||
	     (area.right - area.left == 640 && area.bottom - area.top >= 160))) {
		MoveWindow(w, area.left, area.top, area.right - area.left, area.bottom - area.top, TRUE);
		return;
	}
#ifdef SH3
	/* The 360LX taskbar takes 26 pixels including its border. */
	MoveWindow(w, 0, 0, 640, 214, TRUE);
	return;
#endif
#endif
	MoveWindow(w, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), TRUE);
}

static UInt8 GameKey(WPARAM code)
{
	switch (code) {
	case VK_UP: case VK_PRIOR: return KEY_UP;
	case VK_DOWN: case VK_NEXT: return KEY_DOWN;
	case VK_LEFT: return KEY_LEFT;
	case VK_RIGHT: return KEY_RIGHT;
	case VK_RETURN: case VK_SPACE: return KEY_SELECT;
	case VK_BACK: case VK_ESCAPE: return KEY_BACK;
	case 'M': return KEY_MAP;
	case 'C': case 'S': return KEY_CARD;
	case 'H': return KEY_SHAPE;
	default: return KEY_NONE;
	}
}

static void KeyDown(WPARAM code, LPARAM flags)
{
	UInt8 key = GameKey(code);
	if (!key) return;
	if (flags & 0x40000000L) {
		if (key < KEY_UP || key > KEY_RIGHT) return;
		if (gPlaying && gPlay.view == PLAY_MAP) return;
	}
	if (gPlaying) PlayInput(false, 0, 0, key);
	else if (gFront.screen != SCR_PLAYER_NAME || (key >= KEY_UP && key <= KEY_RIGHT))
		Act(front_key(&gFront, key));
}

static LRESULT CALLBACK GameWindow(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
	PAINTSTRUCT paint;
	Int16 x, y;
	switch (msg) {
	case WM_GETICON:
		if (wp == ICON_SMALL && small_icon) return (LRESULT)small_icon;
		break;
	case WM_ACTIVATE:
		if (LOWORD(wp) != WA_INACTIVE) FitWindow(w);
		return 0;
	case WM_SETTINGCHANGE:
		if (ready) FitWindow(w);
		return 0;
	case WM_SIZE:
		if (ready && wp != SIZE_MINIMIZED && LOWORD(lp) && HIWORD(lp)) {
			Resized();
			InvalidateRect(w, NULL, TRUE);
		}
		return 0;
	case WM_PAINT:
		BeginPaint(w, &paint);
		if (ready && gS.bits) ScreenShowAll();
		EndPaint(w, &paint);
		return 0;
	case WM_LBUTTONDOWN:
		x = (Int16)LOWORD(lp);
		y = (Int16)HIWORD(lp);
		if (ready && ScreenPoint(&x, &y)) Tap(x, y);
		return 0;
	case WM_KEYDOWN:
		if (ready) KeyDown(wp, lp);
		return 0;
	case WM_CHAR:
		if (ready && !gPlaying && gFront.screen == SCR_PLAYER_NAME)
			Act(front_text(&gFront, (UInt16)wp));
		return 0;
	case WM_TIMER:
		if (!ready || wp != 1) break;
		if (gAnim) PlayFrame();
		if (gPlaying && gNext < 2 && CardWaiting()) NextPrep();
		return 0;
	case WM_CLOSE:
	case WM_DESTROY:
		Quit();
		return 0;
	}
	return DefWindowProc(w, msg, wp, lp);
}

static void GameLoop(void)
{
	MSG msg;
	Int32 wait, timer = -1;
	while (!gQuitting) {
		Sound();
		wait = gAnim || (gNext < 2 && CardWaiting()) ? 16 : AudioWait();
		if (wait != timer) {
			if (timer >= 0) KillTimer(ce_window, 1);
			if (wait >= 0 && !SetTimer(ce_window, 1, wait, NULL)) {
				MessageBox(ce_window, L"Could not start the game timer.", title, MB_OK);
				break;
			}
			timer = wait;
		}
		if (GetMessage(&msg, NULL, 0, 0) <= 0) break;
		/* Discard presses made while a new view was still drawing. */
		if (msg.message == WM_LBUTTONDOWN && (Int32)(msg.time - pen_after) < 0) continue;
		if (msg.message == WM_KEYDOWN && (Int32)(msg.time - key_after) < 0) continue;
		if (!gPlaying && gFront.screen == SCR_PLAYER_NAME) TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	if (timer >= 0) KillTimer(ce_window, 1);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPWSTR args, int show)
{
	static WNDCLASS wc;
	int status = 1;
	HWND other;
	DWORD style = WS_VISIBLE;
#ifndef SH3
	style |= WS_POPUP;
#endif

	wc.hInstance = instance;
	wc.lpfnWndProc = GameWindow;
	wc.lpszClassName = L"Par386";
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	other = FindWindow(wc.lpszClassName, NULL);
	if (other) {
		SetForegroundWindow(other);
		return 0;
	}
	wc.hIcon = LoadIcon(instance, MAKEINTRESOURCE(1));
	small_icon = (HICON)LoadImage(instance, MAKEINTRESOURCE(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
	if (!small_icon) small_icon = wc.hIcon;
	if (!RegisterClass(&wc)) return 1;
	ce_window = CreateWindowEx(0, wc.lpszClassName, title, style,
	                           0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
	                           NULL, NULL, instance, NULL);
	if (!ce_window) return 1;
	if (small_icon) SendMessage(ce_window, WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
	SetForegroundWindow(ce_window);
	FitWindow(ce_window);
	key_after = pen_after = GetTickCount();
	if (!storage_init()) {
		MessageBox(ce_window, L"Copy Par386.dat beside Par386.exe.", title, MB_OK);
	} else if (ScreenOpen() != errNone) {
		ScreenClose();
		MessageBox(ce_window, L"Could not open the game screen.", title, MB_OK);
	} else {
		GameStart();
		ready = 1;
		Redraw();
		GameLoop();
		ready = 0;
		GameStop();
		status = 0;
	}
	storage_close();
	DestroyWindow(ce_window);
	return status;
}
