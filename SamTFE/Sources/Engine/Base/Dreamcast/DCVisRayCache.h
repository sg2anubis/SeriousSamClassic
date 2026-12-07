/* Dreamcast-only cache for EnemyBase::IsVisible. */
#ifndef SE_INCL_DCVISRAYCACHE_H
#define SE_INCL_DCVISRAYCACHE_H

#ifdef PLATFORM_DREAMCAST
extern "C" int dc_bOptVisRayCache;
extern "C" ULONG dc_ulRayWorldGen;

enum DCVisRayStat {
  DC_VISRAY_CASTS, DC_VISRAY_HITS, DC_VISRAY_MISS_ENTRY,
  DC_VISRAY_MISS_TICK, DC_VISRAY_MISS_ENDPOINTS, DC_VISRAY_MISS_GENERATION,
  DC_VISRAY_MISS_SECTORS, DC_VISRAY_MISS_BYPASS, DC_VISRAY_STAT_COUNT
};
extern "C" ULONG dc_aulVisRayStats[DC_VISRAY_STAT_COUNT];

void DCVisRayWorldChanged();
BOOL DCBrushVisibility(const CEntity &caster, const CEntity &target,
                       const FLOAT3D &source, const FLOAT3D &destination);
#define DC_VISRAY_WORLD_CHANGED() DCVisRayWorldChanged()
#define DC_VISRAY_IF_ENABLED(caster, target, source, destination) \
  if (dc_bOptVisRayCache) return DCBrushVisibility(caster, target, source, destination)
#else
#define DC_VISRAY_WORLD_CHANGED() ((void)0)
#define DC_VISRAY_IF_ENABLED(caster, target, source, destination) ((void)0)
#endif

#endif
