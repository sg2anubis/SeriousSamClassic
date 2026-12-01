/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast replacement for Base/SDL/SDLInput.cpp.
//
// Each Dreamcast controller is exposed to the engine as a joystick:
//   Axis X / Axis Y  = analog stick
//   Axis Z / Axis R  = left / right analog triggers (0..1)
//   Button 0..15     = the KOS button bits (see table below; names start at 0:
//                      A=0 B=1 X=2 Y=3 Start=4 Up=5 Down=6 Left=7 Right=8)
//   Button 16 / 17   = left / right trigger pressed (digital)
// so player controls can be bound with the normal Controls menu / .ctl files
// ("Joy 1 Axis X", "Joy 1 Button 3"...).
//
// There is no mouse. Keyboard key *names* are still registered so existing
// control files parse; Dreamcast keyboard support can be added later.

#include <string.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <kos/dbgio.h>
#include <stdio.h>

#include <Engine/Base/Timer.h>
#include <Engine/Base/Input.h>
#include <Engine/Base/Translation.h>
#include <Engine/Base/KeyNames.h>
#include <Engine/Math/Functions.h>
#include <Engine/Graphics/ViewPort.h>
#include <Engine/Base/Console.h>
#include <Engine/Base/Synchronization.h>
#include <Engine/Base/Dreamcast/DCEvents.h>
#include <Engine/Base/Shell.h>
#include <Engine/Base/ErrorReporting.h>
#ifdef PLATFORM_DREAMCAST
extern "C" int dc_bVerboseLog;  // DCPosix.cpp: "verbose" in DCOPTS.TXT
#endif

extern INDEX inp_ctJoysticksAllowed;
extern INDEX inp_bAllowPrescan;

// globals the SDL input file defines (declared as shell variables elsewhere)
INDEX inp_iMButton4Dn = 0x20040;
INDEX inp_iMButton4Up = 0x20000;
INDEX inp_iMButton5Dn = 0x10020;
INDEX inp_iMButton5Up = 0x10000;
INDEX inp_bMsgDebugger = FALSE;
INDEX inp_bForceJoystickPolling = 1;   // always read the pads
INDEX inp_bAutoDisableJoysticks = 0;
CTCriticalSection csInput;

// name that is not translated (international)
#define INTNAME(str) str, ""
// name that is translated
#define TRANAME(str) str, "ETRS" str

struct KeyConversion {
  INDEX kc_iKID;
  const char *kc_strName;
  const char *kc_strNameTrans;
};

static const KeyConversion _akcKeys[] = {
// reserved for 'no-key-pressed'
  { KID_NONE, TRANAME("None")},

// numbers row
  { KID_1               ,      INTNAME("1")},
  { KID_2               ,      INTNAME("2")},
  { KID_3               ,      INTNAME("3")},
  { KID_4               ,      INTNAME("4")},
  { KID_5               ,      INTNAME("5")},
  { KID_6               ,      INTNAME("6")},
  { KID_7               ,      INTNAME("7")},
  { KID_8               ,      INTNAME("8")},
  { KID_9               ,      INTNAME("9")},
  { KID_0               ,      INTNAME("0")},
  { KID_MINUS           ,  INTNAME("-")},
  { KID_EQUALS          , INTNAME("=")},
                            
// 1st alpha row            
  { KID_Q               , INTNAME("Q")},
  { KID_W               , INTNAME("W")},
  { KID_E               , INTNAME("E")},
  { KID_R               , INTNAME("R")},
  { KID_T               , INTNAME("T")},
  { KID_Y               , INTNAME("Y")},
  { KID_U               , INTNAME("U")},
  { KID_I               , INTNAME("I")},
  { KID_O               , INTNAME("O")},
  { KID_P               , INTNAME("P")},
  { KID_LBRACKET        , INTNAME("[")},
  { KID_RBRACKET        , INTNAME("]")},
  { KID_BACKSLASH       ,  INTNAME("\\")},

// 2nd alpha row            
  { KID_A               ,   INTNAME("A")},
  { KID_S               ,   INTNAME("S")},
  { KID_D               ,   INTNAME("D")},
  { KID_F               ,   INTNAME("F")},
  { KID_G               ,   INTNAME("G")},
  { KID_H               ,   INTNAME("H")},
  { KID_J               ,   INTNAME("J")},
  { KID_K               ,   INTNAME("K")},
  { KID_L               ,   INTNAME("L")},
  { KID_SEMICOLON       ,   INTNAME(";")},
  { KID_APOSTROPHE      ,       INTNAME("'")},

// 3rd alpha row
  { KID_Z               ,   INTNAME("Z")},
  { KID_X               ,   INTNAME("X")},
  { KID_C               ,   INTNAME("C")},
  { KID_V               ,   INTNAME("V")},
  { KID_B               ,   INTNAME("B")},
  { KID_N               ,   INTNAME("N")},
  { KID_M               ,   INTNAME("M")},
  { KID_COMMA           ,   INTNAME(",")},
  { KID_PERIOD          ,   INTNAME(".")},
  { KID_SLASH           ,   INTNAME("/")},

// row with F-keys                     
  { KID_F1              ,   INTNAME("F1")},
  { KID_F2              ,   INTNAME("F2")},
  { KID_F3              ,   INTNAME("F3")},
  { KID_F4              ,   INTNAME("F4")},
  { KID_F5              ,   INTNAME("F5")},
  { KID_F6              ,   INTNAME("F6")},
  { KID_F7              ,   INTNAME("F7")},
  { KID_F8              ,   INTNAME("F8")},
  { KID_F9              ,   INTNAME("F9")},
  { KID_F10             ,  INTNAME("F10")},
  { KID_F11             ,  INTNAME("F11")},
  { KID_F12             ,  INTNAME("F12")},
                            
// extra keys               
  { KID_ESCAPE          ,   TRANAME("Escape")},
  { KID_TILDE           ,            TRANAME("Tilde")},
  { KID_BACKSPACE       ,     TRANAME("Backspace")},
  { KID_TAB             ,      TRANAME("Tab")},
  { KID_CAPSLOCK        ,  TRANAME("Caps Lock")},
  { KID_ENTER           ,   TRANAME("Enter")},
  { KID_SPACE           ,    TRANAME("Space")},
                                            
// modifier keys                            
  { KID_LSHIFT          , TRANAME("Left Shift")},
  { KID_RSHIFT          , TRANAME("Right Shift")},
  { KID_LCONTROL        , TRANAME("Left Control")},
  { KID_RCONTROL        , TRANAME("Right Control")},
  { KID_LALT            , TRANAME("Left Alt")},
  { KID_RALT            , TRANAME("Right Alt")},
                            
// navigation keys          
  { KID_ARROWUP         ,       TRANAME("Arrow Up")},
  { KID_ARROWDOWN       ,     TRANAME("Arrow Down")},
  { KID_ARROWLEFT       ,     TRANAME("Arrow Left")},
  { KID_ARROWRIGHT      ,    TRANAME("Arrow Right")},
  { KID_INSERT          ,   TRANAME("Insert")},
  { KID_DELETE          ,   TRANAME("Delete")},
  { KID_HOME            ,     TRANAME("Home")},
  { KID_END             ,      TRANAME("End")},
  { KID_PAGEUP          ,    TRANAME("Page Up")},
  { KID_PAGEDOWN        ,     TRANAME("Page Down")},
  { KID_PRINTSCR        , TRANAME("Print Screen")},
  { KID_SCROLLLOCK      ,   TRANAME("Scroll Lock")},
  { KID_PAUSE           ,    TRANAME("Pause")},
                            
// numpad numbers           
  { KID_NUM0            , INTNAME("Num 0")},
  { KID_NUM1            , INTNAME("Num 1")},
  { KID_NUM2            , INTNAME("Num 2")},
  { KID_NUM3            , INTNAME("Num 3")},
  { KID_NUM4            , INTNAME("Num 4")},
  { KID_NUM5            , INTNAME("Num 5")},
  { KID_NUM6            , INTNAME("Num 6")},
  { KID_NUM7            , INTNAME("Num 7")},
  { KID_NUM8            , INTNAME("Num 8")},
  { KID_NUM9            , INTNAME("Num 9")},
  { KID_NUMDECIMAL      , INTNAME("Num .")},
                            
// numpad gray keys         
  { KID_NUMLOCK         ,     INTNAME("Num Lock")},
  { KID_NUMSLASH        ,   INTNAME("Num /")},
  { KID_NUMMULTIPLY     , INTNAME("Num *")},
  { KID_NUMMINUS        ,    INTNAME("Num -")},
  { KID_NUMPLUS         ,     INTNAME("Num +")},
  { KID_NUMENTER        ,    TRANAME("Num Enter")},

// mouse buttons
  { KID_MOUSE1          , TRANAME("Mouse Button 1")},
  { KID_MOUSE2          , TRANAME("Mouse Button 2")},
  { KID_MOUSE3          , TRANAME("Mouse Button 3")},
  { KID_MOUSE4          , TRANAME("Mouse Button 4")},
  { KID_MOUSE5          , TRANAME("Mouse Button 5")},
  { KID_MOUSEWHEELUP    , TRANAME("Mouse Wheel Up")},
  { KID_MOUSEWHEELDOWN  , TRANAME("Mouse Wheel Down")},

// 2nd mouse buttons
  { KID_2MOUSE1         , TRANAME("2nd Mouse Button 1")},
  { KID_2MOUSE2         , TRANAME("2nd Mouse Button 2")},
  { KID_2MOUSE3         , TRANAME("2nd Mouse Button 3")},

};



// Dreamcast controller buttons, in the order the engine sees them
// ("Joy N Button 1" = first entry, ...)
static const uint32_t _aulPadButtons[] = {
  CONT_A, CONT_B, CONT_X, CONT_Y, CONT_START,
  CONT_DPAD_UP, CONT_DPAD_DOWN, CONT_DPAD_LEFT, CONT_DPAD_RIGHT,
  CONT_C, CONT_Z, CONT_D,
  CONT_DPAD2_UP, CONT_DPAD2_DOWN, CONT_DPAD2_LEFT, CONT_DPAD2_RIGHT,
};
static const INDEX _ctPadButtons = sizeof(_aulPadButtons) / sizeof(_aulPadButtons[0]);
// analog triggers as digital buttons (after the 16 above)
enum { DCBUTTON_LTRIG = 16, DCBUTTON_RTRIG = 17 };

// axis order inside one joystick's block of MAX_AXES_PER_JOYSTICK
enum { DCAXIS_STICK_X = 0, DCAXIS_STICK_Y, DCAXIS_LTRIG, DCAXIS_RTRIG, DCAXIS_COUNT };

static INDEX _ctPads = 0;

static cont_state_t *GetPadState(INDEX iPad)
{
  maple_device_t *pdev = maple_enum_type(iPad, MAPLE_FUNC_CONTROLLER);
  if (pdev == NULL) {
    return NULL;
  }
  return (cont_state_t *) maple_dev_status(pdev);
}


BOOL CInput::PlatformInit(void)
{
  return TRUE;
}


CInput::~CInput()
{
  _ctPads = 0;
}


BOOL CInput::PlatformSetKeyNames(void)
{
  for (INDEX iKey = 0; iKey < static_cast<INDEX>(ARRAYCOUNT(_akcKeys)); iKey++) {
    const KeyConversion &kc = _akcKeys[iKey];
    if (kc.kc_strName != NULL) {
      inp_strButtonNames[kc.kc_iKID] = kc.kc_strName;
      if (strlen(kc.kc_strNameTrans) == 0) {
        inp_strButtonNamesTra[kc.kc_iKID] = kc.kc_strName;
      } else {
        inp_strButtonNamesTra[kc.kc_iKID] = TranslateConst(kc.kc_strNameTrans, 4);
      }
    }
  }
  return TRUE;
}


LONG CInput::PlatformGetJoystickCount(void)
{
  _ctPads = 0;
  while (_ctPads < MAX_JOYSTICKS && maple_enum_type(_ctPads, MAPLE_FUNC_CONTROLLER) != NULL) {
    _ctPads++;
  }
  return _ctPads;
}


BOOL CInput::CheckJoystick(INDEX iJoy)
{
  CPrintF(TRANSV("  joy %d: Dreamcast controller\n"), iJoy + 1);
  if (GetPadState(iJoy) == NULL) {
    CPrintF("   ...not responding\n");
    return FALSE;
  }
  inp_abJoystickHasPOV[iJoy] = FALSE;  // d-pad is reported as buttons

  for (INDEX iAxis = 0; iAxis < MAX_AXES_PER_JOYSTICK; iAxis++) {
    ControlAxisInfo &cai = inp_caiAllAxisInfo[FIRST_JOYAXIS + iJoy*MAX_AXES_PER_JOYSTICK + iAxis];
    cai.cai_bExisting = (iAxis < DCAXIS_COUNT);
    cai.cai_slMin = (iAxis <= DCAXIS_STICK_Y) ? -128 : 0;
    cai.cai_slMax = (iAxis <= DCAXIS_STICK_Y) ?  127 : 255;
  }
  return TRUE;
}


void CInput::EnableInput(HWND hwnd)
{
  if (inp_bInputEnabled) return;

  // fixed 640x480 output
  inp_slScreenCenterX = 320;
  inp_slScreenCenterY = 240;
  inp_ptOldMousePos.x = 320;
  inp_ptOldMousePos.y = 240;
  memset(&inp_mscMouseSettings, 0, sizeof(MouseSpeedControl));

  inp_bInputEnabled = TRUE;
  inp_bPollJoysticks = FALSE;
}


void CInput::DisableInput(void)
{
  if (!inp_bInputEnabled) return;
  inp_bInputEnabled = FALSE;
  inp_bPollJoysticks = FALSE;
}


void CInput::ClearRelativeMouseMotion(void)
{
  // no mouse
}


void CInput::GetInput(BOOL bPreScan)
{
  if (!inp_bInputEnabled) return;
  if (bPreScan && !inp_bAllowPrescan) return;

  if (!bPreScan) {
    memset(inp_ubButtonsBuffer, 0, sizeof(inp_ubButtonsBuffer));
  }

  // no mouse axes
  inp_caiAllAxisInfo[1].cai_fReading = 0.0f;
  inp_caiAllAxisInfo[2].cai_fReading = 0.0f;
  inp_caiAllAxisInfo[3].cai_fReading = 0.0f;

  if (inp_bPollJoysticks || inp_bForceJoystickPolling) {
    for (INDEX iJoy = 0; iJoy < MAX_JOYSTICKS; iJoy++) {
      if (inp_abJoystickOn[iJoy] && iJoy < inp_ctJoysticksAllowed) {
        if (!ScanJoystick(iJoy, bPreScan) && inp_bAutoDisableJoysticks) {
          CPrintF(TRANSV("Joystick %d failed, disabling it!\n"), iJoy + 1);
          inp_abJoystickOn[iJoy] = FALSE;
        }
      }
    }
  }

  inp_bLastPrescan = bPreScan;
}


BOOL CInput::ScanJoystick(INDEX iJoy, BOOL bPreScan)
{
  cont_state_t *pstate = GetPadState(iJoy);
  if (pstate == NULL) {
    return FALSE;  // unplugged
  }

  ControlAxisInfo *pcai = &inp_caiAllAxisInfo[FIRST_JOYAXIS + iJoy*MAX_AXES_PER_JOYSTICK];
  // stick: -128..127 -> -1..+1 (same convention as the SDL build: +Y is down)
  // squared response curve: small pushes turn slowly, full push turns fast
  // (a straight line made the stick twitchy around the centre)
  FLOAT fX = Clamp(FLOAT(pstate->joyx) / 127.0f, -1.0f, 1.0f);
  FLOAT fY = Clamp(FLOAT(pstate->joyy) / 127.0f, -1.0f, 1.0f);
  pcai[DCAXIS_STICK_X].cai_fReading = fX * Abs(fX);
  pcai[DCAXIS_STICK_Y].cai_fReading = fY * Abs(fY);
  // triggers: 0..255 -> 0..1 (rest position must read as 0, not -1)
  pcai[DCAXIS_LTRIG].cai_fReading = FLOAT(pstate->ltrig) / 255.0f;
  pcai[DCAXIS_RTRIG].cai_fReading = FLOAT(pstate->rtrig) / 255.0f;

  if (!bPreScan) {
    INDEX iButtonTotal = FIRST_JOYBUTTON + iJoy*MAX_BUTTONS_PER_JOYSTICK;
    for (INDEX iButton = 0; iButton < _ctPadButtons; iButton++) {
      inp_ubButtonsBuffer[iButtonTotal + iButton] =
        (pstate->buttons & _aulPadButtons[iButton]) ? 128 : 0;
    }
    // analog triggers also work as buttons (pressed past about a quarter),
    // so they can be bound to Fire/Jump: "Joy N Button 16" = L, 17 = R
    inp_ubButtonsBuffer[iButtonTotal + DCBUTTON_LTRIG] = (pstate->ltrig > 64) ? 128 : 0;
    inp_ubButtonsBuffer[iButtonTotal + DCBUTTON_RTRIG] = (pstate->rtrig > 64) ? 128 : 0;
    // log every change, so we can see what the game receives from the pad
    static uint32_t aulLastLogged[MAX_JOYSTICKS];
    const uint32_t ulNow = (pstate->buttons & 0xFFFF)
      | ((pstate->ltrig > 64) ? 0x10000u : 0u) | ((pstate->rtrig > 64) ? 0x20000u : 0u);
    if (ulNow != aulLastLogged[iJoy]) {
      aulLastLogged[iJoy] = ulNow;
      char ach[160];
      int ich = 0;
      for (INDEX iButton = 0; iButton < 18; iButton++) {
        if (inp_ubButtonsBuffer[iButtonTotal + iButton] && ich < 140) {
          ich += snprintf(ach + ich, sizeof(ach) - ich, " %d", (int)iButton);
        }
      }
      ach[ich] = 0;
      if (dc_bVerboseLog) dbgio_printf("SSDC: pad %d: raw %05lx, engine sees Joy %d Button(s):%s (KID %d+)\n",
                   (int)iJoy + 1, (unsigned long)ulNow, (int)iJoy + 1,
                   ich ? ach : " none", (int)iButtonTotal);
    }
  }
  return TRUE;
}
