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

#include "Engine/StdH.h"

#include <Engine/Brushes/Brush.h>
#include <Engine/Brushes/BrushTransformed.h>
#include <Engine/Entities/ShadingInfo.h>
#include <Engine/Templates/BSP_internal.h>
#include <Engine/Base/ListIterator.inl>
#include <Engine/Templates/DynamicArray.cpp>
#include <Engine/Templates/StaticArray.cpp>
#include <Engine/Math/Float.h>
#include <Engine/Entities/Entity.h>
#include <Engine/Templates/Selection.cpp>

template class CStaticArray<CBrushPolygonEdge>;
template class CStaticArray<CBrushPolygon>;
template class CStaticArray<long>;

#ifdef PLATFORM_DREAMCAST
const CMappingDefinition CBrushMapping::bpt_mdIdentity;
CBrushMapping::SharedMapping *CBrushMapping::bpt_apMappings[MappingBucketCount];

CBrushMapping::SharedMapping **CBrushMapping::FindMapping(const CMappingDefinition &mapping)
{
  static_assert(sizeof(mapping) == 6 * sizeof(FLOAT), "Brush mappings must have no padding");
  const auto *bytes = reinterpret_cast<const UBYTE *>(&mapping);
  uint32_t hash = 2166136261u;
  for (unsigned i = 0; i < sizeof(mapping); ++i) hash = (hash ^ bytes[i]) * 16777619u;
  SharedMapping **entry = &bpt_apMappings[hash % MappingBucketCount];
  while (*entry && memcmp(&(*entry)->definition, &mapping, sizeof(mapping)) != 0) {
    entry = &(*entry)->next;
  }
  return entry;
}

void CBrushMapping::ReleaseMapping()
{
  SharedMapping *old = bpt_psmMapping;
  if (old && --old->references == 0) {
    *FindMapping(old->definition) = old->next;
    delete old;
  }
  bpt_psmMapping = nullptr;
}

void CBrushMapping::SetMapping(const CMappingDefinition &mapping)
{
  if (&mapping == &GetMapping()) return;
  SharedMapping *shared = nullptr;
  if (memcmp(&mapping, &bpt_mdIdentity, sizeof(mapping)) != 0) {
    SharedMapping **entry = FindMapping(mapping);
    if (!*entry) *entry = new SharedMapping{mapping, nullptr, 0};
    shared = *entry;
    ++shared->references;
  }
  ReleaseMapping();
  bpt_psmMapping = shared;
}

struct CBrushTextureRef::SharedTexture {
  CTextureObject object;
  SharedTexture *next = nullptr;
  INDEX references = 0;
  bool interned = false;
};

CBrushTextureRef::SharedTexture *CBrushTextureRef::btr_apTextures[BucketCount];

CBrushTextureRef::SharedTexture **CBrushTextureRef::FindTexture(const CTextureObject &texture)
{
  const uintptr_t key = reinterpret_cast<uintptr_t>(texture.ao_AnimData);
  SharedTexture **entry = &btr_apTextures[(key >> 2) % BucketCount];
  while (*entry) {
    const CTextureObject &stored = (*entry)->object;
    if (stored.ao_AnimData == texture.ao_AnimData &&
        stored.ao_iCurrentAnim == texture.ao_iCurrentAnim &&
        stored.ao_iLastAnim == texture.ao_iLastAnim &&
        stored.ao_ulFlags == texture.ao_ulFlags &&
        memcmp(&stored.ao_tmAnimStart, &texture.ao_tmAnimStart, sizeof(TIME)) == 0) {
      break;
    }
    entry = &(*entry)->next;
  }
  return entry;
}

void CBrushTextureRef::Assign(SharedTexture *texture)
{
  if (btr_texture == texture) return;
  if (texture) ++texture->references;
  if (btr_texture && --btr_texture->references == 0) {
    if (btr_texture->interned) *FindTexture(btr_texture->object) = btr_texture->next;
    delete btr_texture;
  }
  btr_texture = texture;
}

void CBrushTextureRef::SetTexture(CTextureObject &texture)
{
  if (!texture.GetData()) {
    Assign(nullptr);
    return;
  }

  // Scene rendering only reads these objects. A brush that changes its texture
  // obtains the corresponding animation state without changing other brushes.
  SharedTexture **entry = FindTexture(texture);
  if (!*entry) {
    *entry = new SharedTexture;
    (*entry)->object.Copy(texture);
    (*entry)->interned = true;
  }
  Assign(*entry);
}

void CBrushTextureRef::SetData(CAnimData *data)
{
  if (data == nullptr) {
    Assign(nullptr);
    return;
  }
  CTextureObject texture;
  texture.SetData(data);
  SetTexture(texture);
}

void CBrushTextureRef::SetMutableData(CAnimData *data)
{
  if (!data) {
    Assign(nullptr);
    return;
  }
  // Field brush textures are set in the renderer. Keep the texture object at
  // a stable address when it is already owned by this polygon.
  if (!btr_texture || btr_texture->interned || btr_texture->references > 1) {
    Assign(new SharedTexture);
  }
  btr_texture->object.SetData(data);
}

void CBrushTextureRef::SetData_t(const CTFileName &filename)
{
  CTextureObject texture;
  texture.SetData_t(filename);
  SetTexture(texture);
}

CAnimData *CBrushTextureRef::GetData() const
{
  return btr_texture ? btr_texture->object.GetData() : nullptr;
}

const CTFileName &CBrushTextureRef::GetName() const
{
  static const CTFileName empty(CTString(""));
  return btr_texture ? btr_texture->object.GetName() : empty;
}

CTextureObject *CBrushTextureRef::GetTextureObject() const
{
  return btr_texture ? &btr_texture->object : nullptr;
}

void CBrushTriangleVertices::Clear()
{
  if (!IsInline()) delete[] btv_vertices;
  btv_vertices = nullptr;
  btv_countOrIndices = 0;
}

void CBrushTriangleVertices::New(INDEX count)
{
  ASSERT(count >= 0 && Count() == 0);
  if (count == 0) return;
  btv_vertices = new CBrushVertex *[count];
  btv_countOrIndices = count;
}

CBrushTriangleVertices &CBrushTriangleVertices::operator=(const CBrushTriangleVertices &other)
{
  if (this == &other) return *this;
  CBrushTriangleVertices copy;
  if (other.IsInline()) {
    copy.btv_firstIndices = other.btv_firstIndices;
    copy.btv_countOrIndices = other.btv_countOrIndices;
  } else if (other.Count() > 0) {
    copy.New(other.Count());
    memcpy(copy.btv_vertices, other.btv_vertices, other.HeapBytes());
  }
  MoveArray(copy);
  return *this;
}

void CBrushTriangleVertices::MoveArray(CBrushTriangleVertices &other)
{
  if (this == &other) return;
  Clear();
  if (other.IsInline()) {
    btv_firstIndices = other.btv_firstIndices;
  } else {
    btv_vertices = other.btv_vertices;
  }
  btv_countOrIndices = other.btv_countOrIndices;
  other.btv_vertices = nullptr;
  other.btv_countOrIndices = 0;
}

void CBrushTriangleVertices::Read_t(CTStream &stream, CStaticArray<CBrushVertex> &vertices, INDEX count)
{
  ASSERT(Count() == 0);
  if (count < 0 || count > stream.GetStreamSize() / SLONG(sizeof(INDEX))) {
    ThrowF_t(TRANS("Invalid brush triangle vertex count: %d"), int(count));
  }
  if (count == 0) return;
  const bool pack = count <= InlineLimit && ULONG(vertices.Count()) <= VertexIndexMask + 1;
  ULONG indices[2] = {};
  if (!pack) New(count);
  for (INDEX index = 0; index < count; ++index) {
    INDEX vertex;
    stream >> vertex;
    if (vertex < 0 || vertex >= vertices.Count()) {
      ThrowF_t(TRANS("Invalid brush triangle vertex: %d"), int(vertex));
    }
    if (pack) {
      indices[index / 2] |= ULONG(vertex) << ((index & 1) * 14);
    } else {
      btv_vertices[index] = &vertices[vertex];
    }
  }
  if (pack) {
    btv_firstIndices = indices[0];
    btv_countOrIndices = indices[1] | InlineVertices | (ULONG(count) << 28);
  }
}

void CBrushTriangleElements::Clear()
{
  if (bte_ctElements > 0) delete[] bte_piElements;
  bte_piElements = nullptr;
  bte_ctElements = 0;
}

void CBrushTriangleElements::New(INDEX count)
{
  ASSERT(count >= 0 && bte_ctElements == 0);
  if (count == 0) return;
  bte_piElements = new INDEX[count];
  bte_ctElements = count;
}

void CBrushTriangleElements::Copy(const INDEX *elements, INDEX count)
{
  INDEX *copy = count > 0 ? new INDEX[count] : nullptr;
  if (copy) memcpy(copy, elements, count * sizeof(INDEX));
  Clear();
  bte_piElements = copy;
  bte_ctElements = count;
}

void CBrushTriangleElements::operator=(const CBrushTriangleElements &other)
{
  if (this == &other) return;
  if (other.bte_ctElements < 0) {
    Clear();
    bte_piElements = other.bte_piElements;
    bte_ctElements = other.bte_ctElements;
  } else {
    Copy(other.bte_piElements, other.bte_ctElements);
  }
}

void CBrushTriangleElements::MoveArray(CBrushTriangleElements &other)
{
  if (this == &other) return;
  Clear();
  bte_piElements = other.bte_piElements;
  bte_ctElements = other.bte_ctElements;
  other.bte_piElements = nullptr;
  other.bte_ctElements = 0;
}

INDEX &CBrushTriangleElements::operator[](INDEX index)
{
  ASSERT(index >= 0 && index < Count());
  if (bte_ctElements < 0) Copy(bte_piElements, Count());
  return const_cast<INDEX *>(bte_piElements)[index];
}
#endif

void CBrushVertex::SetPreciseRelative(const DOUBLE3D &position)
{
#ifdef PLATFORM_DREAMCAST
  const FLOAT3D approximate = DOUBLEtoFLOAT(position);
  bvx_preciseRelative.Set(position.vector, approximate.vector);
  bvx_vRelative = approximate;
#else
  bvx_vdPreciseRelative = position;
#endif
}

DOUBLE3D CBrushVertex::GetPreciseRelative() const
{
#ifdef PLATFORM_DREAMCAST
  DOUBLE3D position;
  bvx_preciseRelative.Get(bvx_vRelative.vector, position.vector);
  return position;
#else
  return bvx_vdPreciseRelative;
#endif
}

void CBrushPlane::SetPreciseRelative(const DOUBLEplane3D &plane)
{
#ifdef PLATFORM_DREAMCAST
  const FLOATplane3D approximate = DOUBLEtoFLOAT(plane);
  const DOUBLE precise[4] = {plane(1), plane(2), plane(3), plane.Distance()};
  const FLOAT base[4] = {approximate(1), approximate(2), approximate(3), approximate.Distance()};
  bpl_preciseRelative.Set(precise, base);
  bpl_plRelative = approximate;
#else
  bpl_pldPreciseRelative = plane;
#endif
}

DOUBLEplane3D CBrushPlane::GetPreciseRelative() const
{
#ifdef PLATFORM_DREAMCAST
  const FLOATplane3D &approximate = bpl_plRelative;
  const FLOAT base[4] = {approximate(1), approximate(2), approximate(3), approximate.Distance()};
  DOUBLE precise[4];
  bpl_preciseRelative.Get(base, precise);
  DOUBLEplane3D plane;
  plane(1) = precise[0];
  plane(2) = precise[1];
  plane(3) = precise[2];
  plane.Distance() = precise[3];
  return plane;
#else
  return bpl_pldPreciseRelative;
#endif
}

// set new absolute position for the vertex
void CBrushVertex::SetAbsolutePosition(const DOUBLE3D &vAbsolute)
{
  // get its brush entity
  CEntity *pen = bvx_pbscSector->bsc_pbmBrushMip->bm_pbrBrush->br_penEntity;
  if (pen==NULL) {
    ASSERT(FALSE);
    return;
  }
  // back-transform to relative coordinates
  DOUBLE3D vRelative = vAbsolute-FLOATtoDOUBLE(pen->en_plPlacement.pl_PositionVector);
  vRelative *= FLOATtoDOUBLE(!pen->GetRotationMatrix());

  // remember new coordinates
  SetPreciseRelative(vRelative);
  bvx_vAbsolute = DOUBLEtoFLOAT(vAbsolute);
#ifndef PLATFORM_DREAMCAST
  bvx_vRelative = DOUBLEtoFLOAT(vRelative);
  if(bvx_pwvxWorking!=NULL)
  {
    bvx_pwvxWorking->wvx_vRelative = bvx_vRelative;
  }
#endif
}

/*
 * Calculate bounding box of this polygon.
 */
void CBrushPolygon::CalculateBoundingBox(void)
{
  // NOTE: vertices are already transformed to absolute space
  // discard portal-sector links to this polygon
  extern BOOL _bDontDiscardLinks;
  if (!(bpo_pbscSector->bsc_ulTempFlags&BSCTF_PRELOADEDLINKS)&&!_bDontDiscardLinks) {
    bpo_rsOtherSideSectors.Clear();
  }

  // clear the bounding box
  bpo_boxBoundingBox = FLOATaabbox3D();
  // for all edges in polygon
  {FOREACHINSTATICARRAY(bpo_abpePolygonEdges, CBrushPolygonEdge, itbpe) {
    // add the edges vertices to the bounding box
    bpo_boxBoundingBox |= itbpe->GetEdge()->bed_pbvxVertex0->bvx_vAbsolute;
    bpo_boxBoundingBox |= itbpe->GetEdge()->bed_pbvxVertex1->bvx_vAbsolute;
  }}
}


/* Create a BSP polygon from this polygon. */
#ifdef PLATFORM_DREAMCAST
void CBrushPolygon::CreateBSPPolygon(BSPPolygon<DOUBLE, 3> &bspo,
                                     const CStaticArray<DOUBLE3D> &absoluteVertices,
                                     const CStaticArray<DOUBLEplane3D> &absolutePlanes)
#else
void CBrushPolygon::CreateBSPPolygon(BSPPolygon<DOUBLE, 3> &bspo)
#endif
{
  ASSERT(GetFPUPrecision()==FPT_53BIT);
  CBrushPolygon &brpo = *this;

  // set the plane of the bsp polygon
  const INDEX planeIndex = brpo.bpo_pbscSector->bsc_abplPlanes.Index(brpo.bpo_pbplPlane);
#ifdef PLATFORM_DREAMCAST
  ((DOUBLEplane3D &)bspo) = absolutePlanes[planeIndex];
#else
  ((DOUBLEplane3D &)bspo) = *brpo.bpo_pbplPlane->bpl_ppldPreciseAbsolute;
#endif
  bspo.bpo_ulPlaneTag = (size_t)planeIndex;

  // create the array of edges in the bsp polygon
  INDEX ctEdges = brpo.bpo_abpePolygonEdges.Count();
  bspo.bpo_abedPolygonEdges.New(ctEdges);

  // for all edges in the polygon
  bspo.bpo_abedPolygonEdges.Lock();
  {for(INDEX iEdge=0; iEdge<ctEdges; iEdge++){
    CBrushPolygonEdge &brped = brpo.bpo_abpePolygonEdges[iEdge];
    BSPEdge<DOUBLE, 3>  &bed = bspo.bpo_abedPolygonEdges[iEdge];
    // create the bsp edge in the bsp polygon
#ifdef PLATFORM_DREAMCAST
    CBrushVertex *first, *second;
    brped.GetVertices(first, second);
    const auto &vertices = brpo.bpo_pbscSector->bsc_abvxVertices;
    bed.bed_vVertex0 = absoluteVertices[first - vertices.sa_Array];
    bed.bed_vVertex1 = absoluteVertices[second - vertices.sa_Array];
#else
    brped.GetVertexCoordinatesPreciseAbsolute(bed.bed_vVertex0, bed.bed_vVertex1);
#endif
  }}
  bspo.bpo_abedPolygonEdges.Unlock();
}

#ifndef PLATFORM_DREAMCAST
void CBrushPolygon::CreateBSPPolygon(BSPPolygon<FLOAT, 3> &bspo)
{
  ASSERT(GetFPUPrecision()==FPT_53BIT);
  CBrushPolygon &brpo = *this;

  // set the plane of the bsp polygon
  ((FLOATplane3D &)bspo) = DOUBLEtoFLOAT(*brpo.bpo_pbplPlane->bpl_ppldPreciseAbsolute);
  bspo.bpo_ulPlaneTag = (size_t)brpo.bpo_pbscSector->bsc_abplPlanes.Index(brpo.bpo_pbplPlane);

  // create the array of edges in the bsp polygon
  INDEX ctEdges = brpo.bpo_abpePolygonEdges.Count();
  bspo.bpo_abedPolygonEdges.New(ctEdges);

  // for all edges in the polygon
  bspo.bpo_abedPolygonEdges.Lock();
  {for(INDEX iEdge=0; iEdge<ctEdges; iEdge++){
    CBrushPolygonEdge &brped = brpo.bpo_abpePolygonEdges[iEdge];
    BSPEdge<FLOAT, 3>  &bed = bspo.bpo_abedPolygonEdges[iEdge];
    // create the bsp edge in the bsp polygon
    Vector<DOUBLE, 3> v0, v1;
    brped.GetVertexCoordinatesPreciseAbsolute(v0, v1);
    bed.bed_vVertex0 = DOUBLEtoFLOAT(v0);
    bed.bed_vVertex1 = DOUBLEtoFLOAT(v1);
  }}
  bspo.bpo_abedPolygonEdges.Unlock();
}
#endif

void CBrushPolygon::CreateBSPPolygonNonPrecise(BSPPolygon<DOUBLE, 3> &bspo)
{
  CBrushPolygon &brpo = *this;

  // offset for epsilon testing
  const DOUBLE fOffset = -0.01;

  // set the plane of the bsp polygon
  ((DOUBLEplane3D &)bspo) = FLOATtoDOUBLE(brpo.bpo_pbplPlane->bpl_plAbsolute);
  bspo.bpo_ulPlaneTag = (size_t)brpo.bpo_pbscSector->bsc_abplPlanes.Index(brpo.bpo_pbplPlane);
  // calculate offset for points
  DOUBLE3D vOffset = FLOATtoDOUBLE(((FLOAT3D&)brpo.bpo_pbplPlane->bpl_plAbsolute))*-fOffset;
  // offset the plane
  bspo.Offset(fOffset);

  // create the array of edges in the bsp polygon
  INDEX ctEdges = brpo.bpo_abpePolygonEdges.Count();
  bspo.bpo_abedPolygonEdges.New(ctEdges);

  // for all edges in the polygon
  bspo.bpo_abedPolygonEdges.Lock();
  {for(INDEX iEdge=0; iEdge<ctEdges; iEdge++){
    CBrushPolygonEdge &brped = brpo.bpo_abpePolygonEdges[iEdge];
    BSPEdge<DOUBLE, 3>  &bed = bspo.bpo_abedPolygonEdges[iEdge];
    // create the offseted bsp edge in the bsp polygon
    FLOAT3D v0, v1;
    brped.GetVertexCoordinatesAbsolute(v0, v1);
    bed.bed_vVertex0 = FLOATtoDOUBLE(v0)+vOffset;
    bed.bed_vVertex1 = FLOATtoDOUBLE(v1)+vOffset;
  }}
  bspo.bpo_abedPolygonEdges.Unlock();
}

void CBrushPolygon::CreateBSPPolygonNonPrecise(BSPPolygon<FLOAT, 3> &bspo)
{
  CBrushPolygon &brpo = *this;

  // offset for epsilon testing
  const FLOAT fOffset = -0.01f;

  // set the plane of the bsp polygon
  ((FLOATplane3D &)bspo) = brpo.bpo_pbplPlane->bpl_plAbsolute;
  bspo.bpo_ulPlaneTag = (size_t)brpo.bpo_pbscSector->bsc_abplPlanes.Index(brpo.bpo_pbplPlane);
  // calculate offset for points
  FLOAT3D vOffset = ((FLOAT3D&)brpo.bpo_pbplPlane->bpl_plAbsolute)*-fOffset;
  // offset the plane
  bspo.Offset(fOffset);

  // create the array of edges in the bsp polygon
  INDEX ctEdges = brpo.bpo_abpePolygonEdges.Count();
  bspo.bpo_abedPolygonEdges.New(ctEdges);

  // for all edges in the polygon
  bspo.bpo_abedPolygonEdges.Lock();
  {for(INDEX iEdge=0; iEdge<ctEdges; iEdge++){
    CBrushPolygonEdge &brped = brpo.bpo_abpePolygonEdges[iEdge];
    BSPEdge<FLOAT, 3>  &bed = bspo.bpo_abedPolygonEdges[iEdge];
    // create the offseted bsp edge in the bsp polygon
    FLOAT3D v0, v1;
    brped.GetVertexCoordinatesAbsolute(v0, v1);
    bed.bed_vVertex0 = v0+vOffset;
    bed.bed_vVertex1 = v1+vOffset;
  }}
  bspo.bpo_abedPolygonEdges.Unlock();
}

/*
 * Select adjacent polygons with same color as this one.
 */
void CBrushPolygon::SelectSimilarByColor(CBrushPolygonSelection &selbpoSimilar)
{
  // if this polygon is not selected
  if (!IsSelected(BPOF_SELECTED)) {
    // select this polygon
    selbpoSimilar.Select(*this);
  }

  // for all other unselected walls in brush mip that have same color
  FOREACHINDYNAMICARRAY(bpo_pbscSector->bsc_pbmBrushMip->bm_abscSectors, CBrushSector, itbsc) {
    FOREACHINSTATICARRAY(itbsc->bsc_abpoPolygons, CBrushPolygon, itbpoOther) {
      if ((!(itbpoOther->bpo_ulFlags&BPOF_PORTAL)||(itbpoOther->bpo_ulFlags&(BPOF_TRANSLUCENT|BPOF_TRANSPARENT))) &&
          !itbpoOther->IsSelected(BPOF_SELECTED) &&
          itbpoOther->bpo_colColor == bpo_colColor) {
        // if the other polygon touches this one
        if (TouchesInAnySector(*itbpoOther)) {
          // recursively select the other polygon
          itbpoOther->SelectSimilarByColor(selbpoSimilar);
        }
      }
    }
  }
}

/*
 * Select adjacent polygons with same texture as this one.
 */
void CBrushPolygon::SelectSimilarByTexture(
  CBrushPolygonSelection &selbpoSimilar, INDEX iTexture)
{
  // if this polygon is not selected
  if (!IsSelected(BPOF_SELECTED)) {
    // select this polygon
    selbpoSimilar.Select(*this);
  }

  // for all other unselected walls in brush mip that have same texture
  FOREACHINDYNAMICARRAY(bpo_pbscSector->bsc_pbmBrushMip->bm_abscSectors, CBrushSector, itbsc) {
    FOREACHINSTATICARRAY(itbsc->bsc_abpoPolygons, CBrushPolygon, itbpoOther) {
      if ((!(itbpoOther->bpo_ulFlags&BPOF_PORTAL)||(itbpoOther->bpo_ulFlags&(BPOF_TRANSLUCENT|BPOF_TRANSPARENT))) &&
          !itbpoOther->IsSelected(BPOF_SELECTED) &&
          itbpoOther->bpo_abptTextures[iTexture].bpt_toTexture.GetData()
          == bpo_abptTextures[iTexture].bpt_toTexture.GetData()) {
        // if the other polygon touches this one
        if (TouchesInAnySector(*itbpoOther)) {
          // recursively select the other polygon
          itbpoOther->SelectSimilarByTexture(selbpoSimilar, iTexture);
        }
      }
    }
  }
}

/*
 * Select all polygons in sector with same texture as this one.
 */
void CBrushPolygon::SelectByTextureInSector(CBrushPolygonSelection &selbpoSimilar, INDEX iTexture)
{
  // for all other unselected walls in sector that have same texture
  FOREACHINSTATICARRAY(bpo_pbscSector->bsc_abpoPolygons, CBrushPolygon, itbpo) {
    if ((!(itbpo->bpo_ulFlags&BPOF_PORTAL)||(itbpo->bpo_ulFlags&(BPOF_TRANSLUCENT|BPOF_TRANSPARENT)))&&
        !itbpo->IsSelected(BPOF_SELECTED) &&
        itbpo->bpo_abptTextures[iTexture].bpt_toTexture.GetData()
        == bpo_abptTextures[iTexture].bpt_toTexture.GetData())
    {
      // select this polygon
      selbpoSimilar.Select(*itbpo);
    }
  }
}

/*
 * Select all polygons in sector with same color as this one.
 */
void CBrushPolygon::SelectByColorInSector(CBrushPolygonSelection &selbpoSimilar)
{
  // for all other unselected walls in sector that have same color
  FOREACHINSTATICARRAY(bpo_pbscSector->bsc_abpoPolygons, CBrushPolygon, itbpo) {
    if ((!(itbpo->bpo_ulFlags&BPOF_PORTAL)||(itbpo->bpo_ulFlags&(BPOF_TRANSLUCENT|BPOF_TRANSPARENT))) &&
        !itbpo->IsSelected(BPOF_SELECTED) &&
        itbpo->bpo_colColor == bpo_colColor)
    {
      // select this polygon
      selbpoSimilar.Select(*itbpo);
    }
  }
}

/* Clear the object. */
#ifdef PLATFORM_DREAMCAST
struct CBrushPolygonTextureSet::Entry {
  CBrushPolygonTexture textures[3];
  Entry *next = nullptr;
  ULONG hash = 0; // zero denotes editable storage, outside the shared table
  unsigned refs = 1;

  Entry() = default;
  Entry(const CBrushPolygonTexture *source)
  {
    for (INDEX layer = 0; layer < 3; ++layer) textures[layer] = source[layer];
  }
};

CBrushPolygonTextureSet::Entry *CBrushPolygonTextureSet::bts_apEntries[BucketCount];

CBrushPolygonTextureSet::CBrushPolygonTextureSet(const CBrushPolygonTextureSet &other)
{
  *this = other;
}

CBrushPolygonTextureSet &CBrushPolygonTextureSet::operator=(const CBrushPolygonTextureSet &other)
{
  if (this == &other) return *this;
  Entry *entry = other.bts_entry;
  if (entry) {
    if (entry->hash) ++entry->refs;
    else entry = new Entry(entry->textures);
  }
  Release();
  bts_entry = entry;
  return *this;
}

CBrushPolygonTextureSet::~CBrushPolygonTextureSet()
{
  Release();
}

const CBrushPolygonTexture &CBrushPolygonTextureSet::operator[](INDEX layer) const
{
  ASSERT(layer >= 0 && layer < 3);
  static const CBrushPolygonTexture empty;
  return bts_entry ? bts_entry->textures[layer] : empty;
}

CBrushPolygonTexture &CBrushPolygonTextureSet::Edit(INDEX layer)
{
  ASSERT(layer >= 0 && layer < 3);
  if (!bts_entry) {
    bts_entry = new Entry;
  } else if (bts_entry->hash) {
    Entry *editable = new Entry(bts_entry->textures);
    Release();
    bts_entry = editable;
  }
  return bts_entry->textures[layer];
}

void CBrushPolygonTextureSet::Release()
{
  Entry *entry = bts_entry;
  bts_entry = nullptr;
  if (!entry || --entry->refs) return;
  if (entry->hash) {
    Entry **link = &bts_apEntries[entry->hash & (BucketCount - 1)];
    while (*link != entry) link = &(*link)->next;
    *link = entry->next;
  }
  delete entry;
}

void CBrushPolygonTextureSet::Share(const CBrushPolygonTexture (&textures)[3])
{
  ULONG hash = 2166136261UL;
  auto hashBytes = [&](const void *value, size_t size) {
    const auto *bytes = static_cast<const UBYTE *>(value);
    for (size_t i = 0; i < size; ++i) hash = (hash ^ bytes[i]) * 16777619UL;
  };
  for (const auto &texture : textures) {
    const auto *object = texture.GetTextureObject();
    hashBytes(&object, sizeof(object));
    hashBytes(&texture.GetMapping(), sizeof(CMappingDefinition));
    hashBytes(texture.bpt_auProperties, sizeof(texture.bpt_auProperties));
  }
  if (!hash) hash = 1;
  Entry *&bucket = bts_apEntries[hash & (BucketCount - 1)];
  for (Entry *entry = bucket; entry; entry = entry->next) {
    if (entry->hash != hash) continue;
    bool equal = true;
    for (INDEX layer = 0; layer < 3; ++layer) {
      const auto &a = textures[layer];
      const auto &b = entry->textures[layer];
      if (a.GetTextureObject() != b.GetTextureObject() ||
          memcmp(&a.GetMapping(), &b.GetMapping(), sizeof(CMappingDefinition)) != 0 ||
          memcmp(a.bpt_auProperties, b.bpt_auProperties, sizeof(a.bpt_auProperties)) != 0) {
        equal = false;
        break;
      }
    }
    if (equal) {
      ++entry->refs;
      Release();
      bts_entry = entry;
      return;
    }
  }
  Entry *entry = new Entry(textures);
  Release();
  entry->next = bucket;
  entry->hash = hash;
  bucket = bts_entry = entry;
}
#endif

void CBrushPolygon::Clear(void)
{
  bpo_abpePolygonEdges.Clear();
  bpo_smShadowMap.Clear();
#ifdef PLATFORM_DREAMCAST
  bpo_abptTextures.Release();
#else
  bpo_abptTextures[0].Clear();
  bpo_abptTextures[1].Clear();
  bpo_abptTextures[2].Clear();
#endif
  DiscardShadingInfos();
};
// discard all cached shading info for models
void CBrushPolygon::DiscardShadingInfos(void)
{
  FORDELETELIST( CShadingInfo, si_lnInPolygon, bpo_lhShadingInfos, itsi) {
    itsi->si_penEntity->en_ulFlags &= ~ENF_VALIDSHADINGINFO;
    itsi->si_lnInPolygon.Remove();
    itsi->si_pbpoPolygon = NULL;
  }
}

/*
 * Copy polygon within same sector.
 */
void CBrushPolygon::CopyFromSameSector(CBrushPolygon &bpoOriginal)
{
  // copy simple data
  bpo_pbplPlane    = bpoOriginal.bpo_pbplPlane;
  bpo_colColor     = bpoOriginal.bpo_colColor;
  bpo_ulFlags      = bpoOriginal.bpo_ulFlags;
  BOOL bCopyMapping = TRUE;
  EditTexture(0).CopyTextureProperties( bpoOriginal.bpo_abptTextures[0], bCopyMapping);
  EditTexture(1).CopyTextureProperties( bpoOriginal.bpo_abptTextures[1], bCopyMapping);
  EditTexture(2).CopyTextureProperties( bpoOriginal.bpo_abptTextures[2], bCopyMapping);
  SetShadowMapping(bpoOriginal.GetShadowMapping());
  bpo_pbscSector   = bpoOriginal.bpo_pbscSector;

  // copy all edges
  bpo_abpePolygonEdges = bpoOriginal.bpo_abpePolygonEdges;
}

/* Copy polygon properties */
CBrushPolygon &CBrushPolygon::CopyProperties(CBrushPolygon &bpoOther, BOOL bCopyMapping) {
  bpo_ulFlags &= ~BPOF_MASK_FOR_COPYING;
  bpo_ulFlags |= (bpoOther.bpo_ulFlags&BPOF_MASK_FOR_COPYING);
  bpo_bppProperties = bpoOther.bpo_bppProperties;
  bpo_colShadow = bpoOther.bpo_colShadow;
  EditTexture(0).CopyTextureProperties( bpoOther.bpo_abptTextures[0], bCopyMapping);
  EditTexture(1).CopyTextureProperties( bpoOther.bpo_abptTextures[1], bCopyMapping);
  EditTexture(2).CopyTextureProperties( bpoOther.bpo_abptTextures[2], bCopyMapping);
  return *this;
};

/* Copy polygon properties without texture */
CBrushPolygon &CBrushPolygon::CopyPropertiesWithoutTexture(CBrushPolygon &bpoOther) {
  bpo_ulFlags &= ~BPOF_MASK_FOR_COPYING;
  bpo_ulFlags |= (bpoOther.bpo_ulFlags&BPOF_MASK_FOR_COPYING);
  bpo_bppProperties = bpoOther.bpo_bppProperties;
  bpo_colShadow = bpoOther.bpo_colShadow;
  return *this;
};

/* Copy polygon's textures */
CBrushPolygon &CBrushPolygon::CopyTextures(CBrushPolygon &bpoOther) {
  EditTexture(0).CopyTextureProperties( bpoOther.bpo_abptTextures[0], TRUE);
  EditTexture(1).CopyTextureProperties( bpoOther.bpo_abptTextures[1], TRUE);
  EditTexture(2).CopyTextureProperties( bpoOther.bpo_abptTextures[2], TRUE);
  return *this;
};

/*
 * Calculate area of the polygon.
 */
DOUBLE CBrushPolygon::CalculateArea(void)
{
  ASSERT(GetFPUPrecision()==FPT_53BIT);
  DOUBLE3D vArea = DOUBLE3D(0.0, 0.0, 0.0);
  // for each polygon edge
  {FOREACHINSTATICARRAY(bpo_abpePolygonEdges, CBrushPolygonEdge, itbpe) {
    DOUBLE3D v0, v1;
    itbpe->GetVertexCoordinatesPreciseRelative(v0, v1);
    // add the area of triangle that the edge closes with the origin
    vArea += v0*v1;
  }}
  const DOUBLE3D normal = bpo_pbplPlane->GetPreciseRelative();
  return (normal % vArea) / 2.0;
}

// move edges from another polygon into this one
void CBrushPolygon::MovePolygonEdges(CBrushPolygon &bpoSource)
{
  ASSERT(bpo_pbplPlane==bpoSource.bpo_pbplPlane);
  INDEX ctEdgesThis = bpo_abpePolygonEdges.Count();
  INDEX ctEdgesSource = bpoSource.bpo_abpePolygonEdges.Count();
  // create an array to hold all edges
  CStaticArray<CBrushPolygonEdge> abpeNew;
  abpeNew.New(ctEdgesThis+ctEdgesSource);
  INDEX ibpeNew = 0;
  // copy edges of this polygon
  {for(INDEX ibpeThis=0; ibpeThis<ctEdgesThis; ibpeThis++) {
    abpeNew[ibpeNew] = bpo_abpePolygonEdges[ibpeThis];
    ibpeNew++;
  }}
  // copy edges of source polygon
  {for(INDEX ibpeSource=0; ibpeSource<ctEdgesSource; ibpeSource++) {
    abpeNew[ibpeNew] = bpoSource.bpo_abpePolygonEdges[ibpeSource];
    ibpeNew++;
  }}
  // use the new array of edges instead old one
  bpo_abpePolygonEdges.MoveArray(abpeNew);
}

/* Test if this edge touches another one. */
#define TOUCHEPSILON 0.001f
extern INDEX wed_bIgnoreTJunctions;

BOOL CBrushEdge::TouchesInSameSector(CBrushEdge &bedOther)
{
  // if they have some common vertices
  if (
    bed_pbvxVertex0==bedOther.bed_pbvxVertex0 ||
    bed_pbvxVertex0==bedOther.bed_pbvxVertex1 ||
    bed_pbvxVertex1==bedOther.bed_pbvxVertex0 ||
    bed_pbvxVertex1==bedOther.bed_pbvxVertex1) {
    // they touch
    return TRUE;
  // if they have no common vertices
  } else if( !wed_bIgnoreTJunctions) {
    // test if some vertex is on the other edge
    FLOAT fA0A1 = (bed_pbvxVertex0->bvx_vRelative-bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fB0B1 = (bedOther.bed_pbvxVertex0->bvx_vRelative-bedOther.bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fA0B0 = (bed_pbvxVertex0->bvx_vRelative-bedOther.bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fA0B1 = (bed_pbvxVertex0->bvx_vRelative-bedOther.bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fA1B0 = (bed_pbvxVertex1->bvx_vRelative-bedOther.bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fA1B1 = (bed_pbvxVertex1->bvx_vRelative-bedOther.bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fB0A0 = (bedOther.bed_pbvxVertex0->bvx_vRelative-bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fB0A1 = (bedOther.bed_pbvxVertex0->bvx_vRelative-bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fB1A0 = (bedOther.bed_pbvxVertex1->bvx_vRelative-bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fB1A1 = (bedOther.bed_pbvxVertex1->bvx_vRelative-bed_pbvxVertex1->bvx_vRelative).Length();

    return
      Abs(fB0B1-fA0B0-fA0B1)<TOUCHEPSILON||
      Abs(fB0B1-fA1B0-fA1B1)<TOUCHEPSILON||
      Abs(fA0A1-fB0A0-fB0A1)<TOUCHEPSILON||
      Abs(fA0A1-fB1A0-fB1A1)<TOUCHEPSILON;
  }
  return FALSE;
}
BOOL CBrushEdge::TouchesInAnySector(CBrushEdge &bedOther)
{
  // if they have some common vertices
  if (
    // they touch
    bed_pbvxVertex0->bvx_vRelative==bedOther.bed_pbvxVertex0->bvx_vRelative ||
    bed_pbvxVertex0->bvx_vRelative==bedOther.bed_pbvxVertex1->bvx_vRelative ||
    bed_pbvxVertex1->bvx_vRelative==bedOther.bed_pbvxVertex0->bvx_vRelative ||
    bed_pbvxVertex1->bvx_vRelative==bedOther.bed_pbvxVertex1->bvx_vRelative) {
    return TRUE;
  // if they have no common vertices
  } else if( !wed_bIgnoreTJunctions) {
    // test if some vertex is on the other edge
    FLOAT fA0A1 = (bed_pbvxVertex0->bvx_vRelative-bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fB0B1 = (bedOther.bed_pbvxVertex0->bvx_vRelative-bedOther.bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fA0B0 = (bed_pbvxVertex0->bvx_vRelative-bedOther.bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fA0B1 = (bed_pbvxVertex0->bvx_vRelative-bedOther.bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fA1B0 = (bed_pbvxVertex1->bvx_vRelative-bedOther.bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fA1B1 = (bed_pbvxVertex1->bvx_vRelative-bedOther.bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fB0A0 = (bedOther.bed_pbvxVertex0->bvx_vRelative-bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fB0A1 = (bedOther.bed_pbvxVertex0->bvx_vRelative-bed_pbvxVertex1->bvx_vRelative).Length();
    FLOAT fB1A0 = (bedOther.bed_pbvxVertex1->bvx_vRelative-bed_pbvxVertex0->bvx_vRelative).Length();
    FLOAT fB1A1 = (bedOther.bed_pbvxVertex1->bvx_vRelative-bed_pbvxVertex1->bvx_vRelative).Length();

    return
      Abs(fB0B1-fA0B0-fA0B1)<TOUCHEPSILON||
      Abs(fB0B1-fA1B0-fA1B1)<TOUCHEPSILON||
      Abs(fA0A1-fB0A0-fB0A1)<TOUCHEPSILON||
      Abs(fA0A1-fB1A0-fB1A1)<TOUCHEPSILON;
  }
  return FALSE;
}

/* Test if this polygon touches another one. */
BOOL CBrushPolygon::TouchesInAnySector(CBrushPolygon &bpoOther)
{
  INDEX ctEdgesThis  = bpo_abpePolygonEdges.Count();
  INDEX ctEdgesOther = bpoOther.bpo_abpePolygonEdges.Count();
  // for each edge in this polygon
  {for(INDEX ibpeThis=0; ibpeThis<ctEdgesThis; ibpeThis++) {
    CBrushEdge &bedThis = *bpo_abpePolygonEdges[ibpeThis].GetEdge();
    // for each edge in other polygon
    {for(INDEX ibpeOther=0; ibpeOther<ctEdgesOther; ibpeOther++) {
      CBrushEdge &bedOther = *bpoOther.bpo_abpePolygonEdges[ibpeOther].GetEdge();
      // if they touch
      if (bedThis.TouchesInAnySector(bedOther)) {
        // polygons touch
        return TRUE;
      }
    }}
  }}
  // if no two edges touch, the polygons don't touch
  return FALSE;
}
BOOL CBrushPolygon::TouchesInSameSector(CBrushPolygon &bpoOther)
{
  INDEX ctEdgesThis  = bpo_abpePolygonEdges.Count();
  INDEX ctEdgesOther = bpoOther.bpo_abpePolygonEdges.Count();
  // for each edge in this polygon
  {for(INDEX ibpeThis=0; ibpeThis<ctEdgesThis; ibpeThis++) {
    CBrushEdge &bedThis = *bpo_abpePolygonEdges[ibpeThis].GetEdge();
    // for each edge in other polygon
    {for(INDEX ibpeOther=0; ibpeOther<ctEdgesOther; ibpeOther++) {
      CBrushEdge &bedOther = *bpoOther.bpo_abpePolygonEdges[ibpeOther].GetEdge();
      // if they touch
      if (bedThis.TouchesInSameSector(bedOther)) {
        // polygons touch
        return TRUE;
      }
    }}
  }}
  // if no two edges touch, the polygons don't touch
  return FALSE;
}

// find minimum distance of a given point from the polygon edges
// see comp.graphics.algorithms.faq 1.02
FLOAT CBrushPolygon::GetDistanceFromEdges(const FLOAT3D &vC)
{
  INDEX ctEdges = bpo_abpePolygonEdges.Count();
  // start with infinite squared distance (all is calculated in squared distances!)
  FLOAT fMinD2 = +1E20f;
  // for each edge
  {for(INDEX ibpe=0; ibpe<ctEdges; ibpe++) {
    // for all edges in the polygon
    FOREACHINSTATICARRAY(bpo_abpePolygonEdges, CBrushPolygonEdge, itbpePolygonEdge) {
      // get edge vertices (edge direction is irrelevant here!)
      const FLOAT3D &vA = itbpePolygonEdge->GetEdge()->bed_pbvxVertex0->bvx_vAbsolute;
      const FLOAT3D &vB = itbpePolygonEdge->GetEdge()->bed_pbvxVertex1->bvx_vAbsolute;
      // compute general vectors needed
      FLOAT3D vAC = vC-vA;
      FLOAT3D vAB = vB-vA;
      // get parameter of the P - orthogonal projection of C onto AB
      FLOAT fR = (vAC%vAB)/(vAB%vAB);
      FLOAT fD2 = 0.0f;
      // if before A
      if (fR<0) {
        // get squared distance AC
        fD2 = vAC%vAC;
      // if after B
      } else if (fR>1) {
        // get squared distance BC
        FLOAT3D vBC = vC-vB;
        fD2 = vBC%vBC;
      // if between
      } else {
        // find PC
        FLOAT3D vBC = vC-vB;
        FLOAT3D vPC = vAC+(vBC-vAC)*fR;
        // get squared distance PC
        fD2 = vPC%vPC;
      }
      // update minimal squared distance
      if (fD2<fMinD2) {
        fMinD2=fD2;
      }
    }
  }}

  // return square root of the minimum squared distance
  return Sqrt(fMinD2);
}

CBrushPolygon &CBrushPolygon::CopyPolygon(CBrushPolygon &bp)
{
  bpo_pbplPlane=bp.bpo_pbplPlane;
  bpo_abpePolygonEdges.MoveArray(bp.bpo_abpePolygonEdges);
  bpo_apbvxTriangleVertices.MoveArray(bp.bpo_apbvxTriangleVertices);
  bpo_aiTriangleElements.MoveArray(bp.bpo_aiTriangleElements);
  CopyTextures(bp);
  bpo_colColor=bp.bpo_colColor;
  bpo_ulFlags=bp.bpo_ulFlags;
  bpo_colShadow=bp.bpo_colShadow;
  SetShadowMapping(bp.GetShadowMapping());
  bpo_bppProperties=bp.bpo_bppProperties;
  bpo_pspoScreenPolygon=NULL;
  bpo_boxBoundingBox=bp.bpo_boxBoundingBox;
  bpo_pbscSector=bp.bpo_pbscSector;
  bpo_rsOtherSideSectors.Clear();
  //bpo_lhShadingInfos; // don't copy or anything, it's a CListHead which must not be copied
  bpo_iInWorld=bp.bpo_iInWorld;
  return *this;
}


// get amount of memory used by this object
SLONG CBrushPolygon::GetUsedMemory(void)
{
  // basic size of class
  SLONG slUsedMemory = sizeof(CBrushPolygon);
  // add arrays
  slUsedMemory += bpo_abpePolygonEdges.sa_Count      * sizeof(CBrushPolygonEdge);
#ifdef PLATFORM_DREAMCAST
  slUsedMemory += bpo_apbvxTriangleVertices.HeapBytes();
#else
  slUsedMemory += bpo_apbvxTriangleVertices.sa_Count * sizeof(CBrushVertex*);
#endif
  slUsedMemory += bpo_aiTriangleElements.Count()     * sizeof(INDEX);
  slUsedMemory += bpo_rsOtherSideSectors.Count()     * sizeof(CRelationSrc);
  // done
  return slUsedMemory;
}
