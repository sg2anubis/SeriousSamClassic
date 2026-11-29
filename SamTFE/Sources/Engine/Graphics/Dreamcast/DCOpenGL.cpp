/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast replacement for Graphics/SDL/SDLOpenGL.cpp and SDLAdapter.cpp.
//
// There are no windows or pixel formats: GLdc renders straight to the
// 640x480 TV output. "Creating a context" just initializes GLdc once, and the
// engine's GL function table is filled from DCGLBridge.c.

#include <Engine/Engine.h>

extern "C" {
  void *DCGL_GetProcAddress(const char *name);
  int   DCGL_CheckTable(void);
  void  DCGL_Init(void);
}

static void FailFunction_t(const char *strName) {
  ThrowF_t(TRANS("Required function %s not found."), strName);
}

static void OGL_SetFunctionPointers_t(HINSTANCE hiOGL)
{
  const char *strName;
  #define DLLFUNCTION(dll, output, name, inputs, params, required) \
    strName = #name;  \
    p##name = (output (__stdcall*) inputs) DCGL_GetProcAddress(strName); \
    if( required && p##name == NULL) FailFunction_t(strName);
  #include "Engine/Graphics/gl_functions.h"
  #undef DLLFUNCTION
}

BOOL CGfxLibrary::InitDriver_OGL(BOOL init3dfx)
{
  // GLdc is linked in statically - nothing to load
  if (!DCGL_CheckTable()) {
    return FALSE;
  }
  return TRUE;
}

void CGfxLibrary::PlatformEndDriver_OGL(void)
{
  // GLdc stays up for the life of the program
  go_hglRC = NULL;
}

BOOL CGfxLibrary::CreateContext_OGL(HDC hdc)
{
  if (!SetupPixelFormat_OGL(hdc, TRUE)) return FALSE;
  DCGL_Init();
  go_hglRC = (void *) 1;  // any non-NULL value means "we have a context"
  // the PowerVR sorts by per-pixel depth internally; report 24 bits so the
  // engine picks its normal depth-bias settings
  gl_iCurrentDepth = 24;
  OGL_SetFunctionPointers_t(gl_hiDriver);
  return TRUE;
}

void *CGfxLibrary::OGL_GetProcAddress(const char *procname)
{
  return DCGL_GetProcAddress(procname);
}

BOOL CGfxLibrary::SetupPixelFormat_OGL(HDC hdc, BOOL bReport/*=FALSE*/)
{
  // fixed by the hardware: 16-bit RGB565 framebuffer, no stencil
  extern INDEX gap_iDepthBits;
  extern INDEX gap_iStencilBits;
  gap_iDepthBits = 24;
  gap_iStencilBits = 0;
  return TRUE;
}

// same as the SDL version
BOOL CGfxLibrary::SetCurrentViewport_OGL(CViewPort *pvp)
{
  if (gl_ulFlags & GLF_INITONNEXTWINDOW)
  {
    gl_ulFlags &= ~GLF_INITONNEXTWINDOW;
    pvp->CloseCanvas();
    pvp->OpenCanvas();
    if (!CreateContext_OGL((HDC) pvp->vp_hWnd)) return FALSE;
    gl_pvpActive = pvp;  // must be set BEFORE InitContext
    InitContext_OGL();
    gl_ulFlags |= GLF_HASACCELERATION;
    pvp->vp_ctDisplayChanges = gl_ctDriverChanges;
    return TRUE;
  }

  if (pvp->vp_ctDisplayChanges < gl_ctDriverChanges)
  {
    pvp->CloseCanvas();
    pvp->OpenCanvas();
    pvp->vp_ctDisplayChanges = gl_ctDriverChanges;
  }

  gl_pvpActive = pvp;
  return TRUE;
}

// was SDLAdapter.cpp
ULONG DetermineDesktopWidth(void)
{
  return 640;
}
