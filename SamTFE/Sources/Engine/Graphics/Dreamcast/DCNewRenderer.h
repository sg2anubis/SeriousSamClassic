/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// "newrenderer" (DCOPTS): NewRenderer draws a level's static world.
// See DCNewRenderer.cpp.
#ifndef SE_INCL_DCNEWRENDERER_H
#define SE_INCL_DCNEWRENDERER_H

class CWorld;
class CEntity;
class CTFileName;
class CAnyProjection3D;
class CDrawPort;
class CBrushSector;

void DCNR_WorldLoaded(CWorld *pwo, const CTFileName &fnmWorld);
void DCNR_WorldCleared(CWorld *pwo);
BOOL DCNR_IsActive(const CWorld *pwo);
BOOL DCNR_SkipBrushPolygon(CEntity *penBrush);
// the renderer added a polygon of this sector: NewRenderer draws it too
void DCNR_MarkSector(const CBrushSector *pbsc);
void DCNR_SetView(const CWorld *pwo, CAnyProjection3D &prProjection, CDrawPort &dp, BOOL bBackground);

#endif
