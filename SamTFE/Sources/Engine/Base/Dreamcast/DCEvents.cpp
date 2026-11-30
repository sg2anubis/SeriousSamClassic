/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast replacement for Base/SDL/SDLEvents.cpp.
//
// Polls the first controller through the KallistiOS maple API and turns button
// presses/releases into WM_KEYDOWN / WM_KEYUP messages, so the existing menu
// code works unchanged. In-game movement/look goes through CInput instead
// (DCInput.cpp), which reads the analog stick and triggers directly.

#include <string.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <arch/arch.h>

#include <Engine/Base/Types.h>
#include <Engine/Base/Assert.h>
#include <Engine/Base/Dreamcast/DCEvents.h>

// controller button -> key code
struct ButtonKey {
  uint32_t bk_ulButton;
  int      bk_iKey;
};

static const ButtonKey _aButtonKeys[] = {
  { CONT_DPAD_UP,    VK_UP     },
  { CONT_DPAD_DOWN,  VK_DOWN   },
  { CONT_DPAD_LEFT,  VK_LEFT   },
  { CONT_DPAD_RIGHT, VK_RIGHT  },
  { CONT_A,          VK_RETURN },
  { CONT_B,          VK_ESCAPE },
  { CONT_START,      VK_ESCAPE },
  { CONT_X,          VK_BACK   },
  { CONT_Y,          VK_DELETE },
};
static const int _ctButtonKeys = sizeof(_aButtonKeys) / sizeof(_aButtonKeys[0]);

// small ring buffer of pending messages
#define MSG_QUEUE_SIZE 32
static MSG _amsgQueue[MSG_QUEUE_SIZE];
static int _iQueueHead = 0;
static int _iQueueTail = 0;

static uint32_t _ulPrevButtons = 0;
static uint32_t _ulCurButtons = 0;


static void QueueMessage(UINT message, WPARAM wParam)
{
  const int iNext = (_iQueueTail + 1) % MSG_QUEUE_SIZE;
  if (iNext == _iQueueHead) {
    return;  // queue full - drop the event rather than overwrite
  }
  MSG &msg = _amsgQueue[_iQueueTail];
  memset(&msg, 0, sizeof(msg));
  msg.message = message;
  msg.wParam = wParam;
  _iQueueTail = iNext;
}


static void PollController(void)
{
  maple_device_t *pdev = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
  if (pdev == NULL) {
    _ulCurButtons = 0;
  } else {
    cont_state_t *pstate = (cont_state_t *) maple_dev_status(pdev);
    _ulCurButtons = (pstate != NULL) ? pstate->buttons : 0;
  }

  // Sega's standard soft reset: hold A+B+X+Y and press Start -> back to the
  // Dreamcast menu (Software Creation Standards 4.1.2, "Required")
  const uint32_t ulReset = CONT_A | CONT_B | CONT_X | CONT_Y | CONT_START;
  if ((_ulCurButtons & ulReset) == ulReset && (_ulPrevButtons & ulReset) != ulReset) {
    arch_menu();
  }

  const uint32_t ulChanged = _ulCurButtons ^ _ulPrevButtons;
  if (ulChanged != 0) {
    for (int i = 0; i < _ctButtonKeys; i++) {
      const ButtonKey &bk = _aButtonKeys[i];
      if (ulChanged & bk.bk_ulButton) {
        const BOOL bDown = (_ulCurButtons & bk.bk_ulButton) != 0;
        QueueMessage(bDown ? WM_KEYDOWN : WM_KEYUP, (WPARAM) bk.bk_iKey);
      }
    }
  }
  _ulPrevButtons = _ulCurButtons;
}


BOOL PeekMessage(MSG *msg, void *hwnd, UINT wMsgFilterMin,
                 UINT wMsgFilterMax, UINT wRemoveMsg)
{
  ASSERT(msg != NULL);
  ASSERT(wRemoveMsg == PM_REMOVE);

  // only poll hardware once the queue has drained, so one press = one event
  if (_iQueueHead == _iQueueTail) {
    PollController();
  }
  if (_iQueueHead == _iQueueTail) {
    // The front end only re-checks its state (e.g. "no game running -> open
    // the main menu") while handling a message. A PC gets a constant stream
    // of mouse moves; an idle Dreamcast pad sends nothing. So hand out one
    // WM_NULL per frame (every other call, so the caller's
    // "while (PeekMessage())" loop still ends).
    static BOOL bNullSent = FALSE;
    bNullSent = !bNullSent;
    if (bNullSent) {
      memset(msg, 0, sizeof(*msg));
      msg->message = WM_NULL;
      return TRUE;
    }
    return FALSE;
  }
  *msg = _amsgQueue[_iQueueHead];
  _iQueueHead = (_iQueueHead + 1) % MSG_QUEUE_SIZE;
  return TRUE;
}


void TranslateMessage(MSG *msg) {}
void DispatchMessage(MSG *msg) {}


SHORT GetKeyState(int vk)
{
  // A acts as the left "mouse" button in menus, B as the right one
  uint32_t ulMask = 0;
  if (vk == VK_LBUTTON) {
    ulMask = CONT_A;
  } else if (vk == VK_RBUTTON) {
    ulMask = CONT_B;
  } else {
    for (int i = 0; i < _ctButtonKeys; i++) {
      if (_aButtonKeys[i].bk_iKey == vk) {
        ulMask |= _aButtonKeys[i].bk_ulButton;
      }
    }
  }
  return (_ulCurButtons & ulMask) ? (SHORT) 0x8000 : (SHORT) 0;
}


SHORT GetAsyncKeyState(int vk)
{
  return GetKeyState(vk);
}


BOOL GetCursorPos(LPPOINT lpPoint)
{
  // no mouse cursor on Dreamcast - menus are driven by the d-pad
  ASSERT(lpPoint != NULL);
  lpPoint->x = 0;
  lpPoint->y = 0;
  return TRUE;
}


BOOL ScreenToClient(void *hWnd, LPPOINT lpPoint) { return TRUE; }
int ShowCursor(BOOL yes) { return yes ? 0 : -1; }
BOOL IsIconic(void *hWnd) { return FALSE; }
