/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast stand-in for Engine/GameAgent/GameAgent.cpp (internet master
// server browsing). There's no online play on the Dreamcast build, so these
// are empty - the server list just stays empty. Local single player uses the
// engine's loopback "network" and doesn't touch any of this.

#include "Engine/StdH.h"
#include <Engine/Base/CTString.h>
#include <Engine/GameAgent/GameAgent.h>

CTString ga_strServer = "";
CTString ga_strMSLegacy = "";
BOOL ga_bMSLegacy = FALSE;

void GameAgent_ServerInit(void) {}
void GameAgent_ServerEnd(void) {}
void GameAgent_ServerUpdate(void) {}
void GameAgent_ServerStateChanged(void) {}
void GameAgent_EnumTrigger(BOOL bInternet) {}
void GameAgent_EnumUpdate(void) {}
void GameAgent_EnumCancel(void) {}
