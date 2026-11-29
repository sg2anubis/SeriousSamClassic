/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

#include <Engine/StdH.h>
#include <Engine/Base/CTString.h>
#include <Engine/Base/ProgressHook.h>
#include <Engine/Network/Network.h>
#include <Engine/Network/CommunicationInterface.h>

static void (*_pLoadingHook_t)(CProgressHookInfo *pgli) = NULL;  // hook for loading/connecting
static CProgressHookInfo _phiLoadingInfo; // info passed to the hook
BOOL _bRunNetUpdates = FALSE;
static CTimerValue tvLastUpdate;
static BOOL  bTimeInitialized = FALSE;
extern FLOAT net_fSendRetryWait;

#ifdef PLATFORM_DREAMCAST
#include <malloc.h>
#include <kos/dbgio.h>
// print loading progress and free RAM to the serial console, so a slow load
// can be told apart from a hang and we can see where the 16 MB goes
static void DCLogProgress(FLOAT fCompleted)
{
  static CTString strLast;
  static INDEX iLastStep = -1;
  INDEX iStep = (INDEX)(fCompleted*20.0f);  // every 5%
  if (iStep==iLastStep && _phiLoadingInfo.phi_strDescription==strLast) return;
  iLastStep = iStep;
  strLast = _phiLoadingInfo.phi_strDescription;
  struct mallinfo mi = mallinfo();
  dbgio_printf("SSDC: loading '%s' %d%%  (heap used %d KB, free in heap %d KB)\n",
    (const char *)strLast, (int)(fCompleted*100.0f),
    (int)(mi.uordblks/1024), (int)(mi.fordblks/1024));
}
#endif

// set hook for loading/connecting
void SetProgressHook(void (*pHook)(CProgressHookInfo *pgli))
{
  _pLoadingHook_t = pHook;
}
// call loading/connecting hook
void SetProgressDescription(const CTString &strDescription)
{
  _phiLoadingInfo.phi_strDescription = strDescription;
}

void CallProgressHook_t(FLOAT fCompleted)
{
#ifdef PLATFORM_DREAMCAST
  DCLogProgress(fCompleted);
#endif
  if (_pLoadingHook_t!=NULL) {
    _phiLoadingInfo.phi_fCompleted = fCompleted;
    _pLoadingHook_t(&_phiLoadingInfo);

 
    if (!bTimeInitialized) {
      tvLastUpdate = _pTimer->GetHighPrecisionTimer();
      bTimeInitialized = TRUE;
    }
    CTimerValue tvNow = _pTimer->GetHighPrecisionTimer();
    if ((tvNow-tvLastUpdate) > CTimerValue(net_fSendRetryWait*1.1f)) {
		  if (_pNetwork->ga_IsServer) {
        // handle server messages
        _cmiComm.Server_Update();
		  } else {
			  // handle client messages
			  _cmiComm.Client_Update();
		  }
      tvLastUpdate = _pTimer->GetHighPrecisionTimer();
    }    

  }
}

