#pragma once

#include <stdint.h>

typedef uint16_t half_float_t;

/*
 *
 * Right this will take some explaining. This vertex matches one of the 64 byte vertex
 * structures that the PVR supports, with the following "adjustments" (aka, abuse of free bytes)

 * There are 8 unused bytes anyway, and we steal the 4 bytes of the offset color alpha channel
 * which we don't really need.

 * glSecondaryColor doesn't support an alpha channel, and it's unusual that you would need it
 * for the offset color. It's much more useful as a cache-friendly space for something else
 *
 * Normal is stored as X + Y, packed into half floats. Z is reconstructed (as normals should have a length of 1)
 */
typedef struct {
    uint32_t flags;
    float xyz[3];
    float uv[2];
    float w;
    uint32_t nxyz;
    float argb[4];
    half_float_t st[2];
    float offset_rgb[3];
} __attribute__ ((aligned (32))) Vertex;

/* Serious Sam Dreamcast port (GLDC_COMPACT_VERTICES): the frame's polygon
 * lists hold 32-byte records instead of 64-byte Vertex. A draw is still
 * generated, lit and clipped as Vertex in a scratch buffer, then packed into
 * this form, which is the PowerVR's packed-colour textured vertex (flags,
 * x, y, z, u, v, base colour, offset colour). The offset-colour word holds
 * w until submission - the PowerVR ignores it while specular is off, which
 * GLdc never turns on. Headers and tile-clip commands are 32 bytes too.
 * Halves the RAM of the lists and the data copied to the PowerVR. */
typedef struct {
    uint32_t flags;
    float xyz[3];
    float uv[2];
    uint32_t argb;   /* packed A8R8G8B8 */
    float w;
} __attribute__ ((aligned (32))) CompactVertex;

#ifdef GLDC_COMPACT_VERTICES
#ifndef GLDC_SEGMENTED_LISTS
#error "GLDC_COMPACT_VERTICES needs GLDC_SEGMENTED_LISTS"
#endif
typedef CompactVertex ListVertex;
#else
typedef Vertex ListVertex;
#endif
