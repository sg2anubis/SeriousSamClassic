/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast replacement for Base/SDL/SDLEvents.h.
//
// The game and menu code is written against a small Win32-style message API
// (PeekMessage, WM_KEYDOWN, VK_RETURN...). SDLEvents.h emulated it on top of
// SDL; this emulates it on top of the KallistiOS maple (controller/keyboard)
// API, with no SDL anywhere.
//
// Key codes follow SDL's convention: printable keys and a few control keys use
// their ASCII value (so menu code comparing against 'a' or '\r' keeps working),
// everything else lives above bit 30 so it can never collide with a character.

#ifndef SE_INCL_DCEVENTS_H
#define SE_INCL_DCEVENTS_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Types.h>

typedef struct SSAM_DC_MSG {
  UINT   message;
  WPARAM wParam;
  LPARAM lParam;
  UWORD  unicode;
} MSG, *PMSG;

#define PM_REMOVE 37337

// message ids (Win32 values, all distinct)
#define WM_NULL           0x0000
#define WM_ACTIVATE       0x0006
#define WM_SETFOCUS       0x0007
#define WM_KILLFOCUS      0x0008
#define WM_PAINT          0x000F
#define WM_CLOSE          0x0010
#define WM_QUIT           0x0012
#define WM_ERASEBKGND     0x0014
#define WM_ACTIVATEAPP    0x001C
#define WM_CANCELMODE     0x001F
#define WM_KEYDOWN        0x0100
#define WM_KEYUP          0x0101
#define WM_CHAR           0x0102
#define WM_SYSKEYDOWN     0x0104
#define WM_COMMAND        0x0111
#define WM_SYSCOMMAND     0x0112
#define WM_MOUSEFIRST     0x0200
#define WM_MOUSEMOVE      0x0200
#define WM_LBUTTONDOWN    0x0201
#define WM_LBUTTONUP      0x0202
#define WM_LBUTTONDBLCLK  0x0203
#define WM_RBUTTONDOWN    0x0204
#define WM_RBUTTONUP      0x0205
#define WM_RBUTTONDBLCLK  0x0206
#define WM_MOUSEWHEEL     0x020A
#define WM_MOUSELAST      0x020A

BOOL PeekMessage(MSG *msg, void *hwnd, UINT wMsgFilterMin,
                 UINT wMsgFilterMax, UINT wRemoveMsg);
void TranslateMessage(MSG *msg);
void DispatchMessage(MSG *msg);

// key codes
#define DCK_SPECIAL(n)    (0x40000000 | (n))

#define VK_BACK           0x08
#define VK_TAB            0x09
#define VK_RETURN         0x0D
#define VK_ESCAPE         0x1B
#define VK_SPACE          0x20
#define VK_DELETE         0x7F

// console key; the shared front-end code checks it under its SDL name
#define SDLK_BACKQUOTE    '`'

#define VK_F1             DCK_SPECIAL(1)
#define VK_F2             DCK_SPECIAL(2)
#define VK_F3             DCK_SPECIAL(3)
#define VK_F4             DCK_SPECIAL(4)
#define VK_F5             DCK_SPECIAL(5)
#define VK_F6             DCK_SPECIAL(6)
#define VK_F7             DCK_SPECIAL(7)
#define VK_F8             DCK_SPECIAL(8)
#define VK_F9             DCK_SPECIAL(9)
#define VK_F10            DCK_SPECIAL(10)
#define VK_F11            DCK_SPECIAL(11)
#define VK_F12            DCK_SPECIAL(12)
#define VK_UP             DCK_SPECIAL(20)
#define VK_DOWN           DCK_SPECIAL(21)
#define VK_LEFT           DCK_SPECIAL(22)
#define VK_RIGHT          DCK_SPECIAL(23)
#define VK_PRIOR          DCK_SPECIAL(24)
#define VK_NEXT           DCK_SPECIAL(25)
#define VK_HOME           DCK_SPECIAL(26)
#define VK_END            DCK_SPECIAL(27)
#define VK_INSERT         DCK_SPECIAL(28)
#define VK_PAUSE          DCK_SPECIAL(29)
#define VK_SNAPSHOT       DCK_SPECIAL(30)
#define VK_CAPITAL        DCK_SPECIAL(31)
#define VK_NUMLOCK        DCK_SPECIAL(32)
#define VK_SCROLL         DCK_SPECIAL(33)
#define VK_LSHIFT         DCK_SPECIAL(40)
#define VK_RSHIFT         DCK_SPECIAL(41)
#define VK_SHIFT          VK_LSHIFT
#define VK_LCONTROL       DCK_SPECIAL(42)
#define VK_RCONTROL       DCK_SPECIAL(43)
#define VK_CONTROL        VK_RCONTROL
#define VK_LMENU          DCK_SPECIAL(44)
#define VK_RMENU          DCK_SPECIAL(45)
#define VK_MENU           VK_LMENU
#define VK_NUMPAD0        DCK_SPECIAL(50)
#define VK_NUMPAD1        DCK_SPECIAL(51)
#define VK_NUMPAD2        DCK_SPECIAL(52)
#define VK_NUMPAD3        DCK_SPECIAL(53)
#define VK_NUMPAD4        DCK_SPECIAL(54)
#define VK_NUMPAD5        DCK_SPECIAL(55)
#define VK_NUMPAD6        DCK_SPECIAL(56)
#define VK_NUMPAD7        DCK_SPECIAL(57)
#define VK_NUMPAD8        DCK_SPECIAL(58)
#define VK_NUMPAD9        DCK_SPECIAL(59)
#define VK_MULTIPLY       DCK_SPECIAL(60)
#define VK_ADD            DCK_SPECIAL(61)
#define VK_SEPARATOR      DCK_SPECIAL(62)
#define VK_SUBTRACT       DCK_SPECIAL(63)
#define VK_DECIMAL        DCK_SPECIAL(64)
#define VK_DIVIDE         DCK_SPECIAL(65)

// "mouse buttons" - the menus use these for click/back
#define VK_LBUTTON        1
#define VK_RBUTTON        2
#define VK_MBUTTON        3

BOOL IsIconic(void *hWnd);
SHORT GetKeyState(int vk);
SHORT GetAsyncKeyState(int vk);
BOOL GetCursorPos(LPPOINT lpPoint);
BOOL ScreenToClient(void *hWnd, LPPOINT lpPoint);
int ShowCursor(BOOL yes);

#define LOWORD(x) (x & 0x0000FFFF)
#define HIWORD(x) ((x >> 16) & 0x0000FFFF)

// Dreamcast controller -> menu key mapping (see DCEvents.cpp):
//   D-pad      -> arrow keys        A     -> Enter (select)
//   B          -> Escape (back)     Start -> Escape (open/close menu)
//   X          -> Backspace         Y     -> Delete

#endif /* include-once blocker. */
