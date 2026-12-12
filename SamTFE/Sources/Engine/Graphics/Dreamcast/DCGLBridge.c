/* Dreamcast: bridge between Serious Engine's OpenGL function table and GLdc.
 *
 * The engine never calls OpenGL directly. It fills a table of function
 * pointers (pglClear, pglBindTexture, ...) by name, like wglGetProcAddress.
 * GLdc is a static library with no GetProcAddress, so this file maps names to
 * GLdc's functions. It is plain C and includes only GLdc's headers, so GLdc's
 * GL types never meet the engine's own gl_types.h.
 *
 * Only functions the engine actually calls are listed (found by grepping for
 * pgl* in the engine). A few of them are missing from GLdc and get small
 * stand-ins below.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glkos.h>
#include "../../Base/Dreamcast/DCPhaseTiming.h"

extern int dbgio_printf(const char *fmt, ...);
extern int dc_bOptSmallGLLists;
extern int dc_bOptSmallGLImmediate;
extern int dc_bVerboseLog;
extern void DCTexture_ReportMainMemory(void);

/* Only the vendored segmented GLdc provides this hook. */
extern void APIENTRY glKosReleaseFrameScratch(void) __attribute__((weak));

void DCGL_ReleaseFrameScratch(void)
{
  if (glKosReleaseFrameScratch) glKosReleaseFrameScratch();
}

/* per-frame work counters for the timing line (DCGL_MemoryReport) */
static unsigned _ctDrawCalls = 0, _ctDrawVerts = 0, _ctBinds = 0;

/* ------------------------------------------------------------------------ */
/* Texture bookkeeping for glGetTexLevelParameteriv (not in GLdc).           */
/* The engine asks for level-0 size/format of the bound texture to account   */
/* for texture memory.                                                       */
/* ------------------------------------------------------------------------ */
typedef struct {
  GLuint name;
  GLint width, height, internalFormat;  /* as the ENGINE sees it (original size) */
  GLint upWidth, upHeight;               /* size actually uploaded (>= 8x8) */
} DCTexInfo;

static DCTexInfo *_atiTextures = NULL;
static int _ctTextures = 0, _ctTexturesAllocated = 0;
static GLuint _uiBoundTexture = 0;

static DCTexInfo *FindTexInfo(GLuint name, int bCreate)
{
  int i;
  for (i = 0; i < _ctTextures; i++) {
    if (_atiTextures[i].name == name) return &_atiTextures[i];
  }
  if (!bCreate) return NULL;
  if (_ctTextures == _ctTexturesAllocated) {
    _ctTexturesAllocated = _ctTexturesAllocated ? _ctTexturesAllocated * 2 : 256;
    _atiTextures = (DCTexInfo *) realloc(_atiTextures, _ctTexturesAllocated * sizeof(DCTexInfo));
  }
  _atiTextures[_ctTextures].name = name;
  _atiTextures[_ctTextures].width = 0;
  _atiTextures[_ctTextures].height = 0;
  _atiTextures[_ctTextures].internalFormat = GL_RGB;
  _atiTextures[_ctTextures].upWidth = 0;
  _atiTextures[_ctTextures].upHeight = 0;
  return &_atiTextures[_ctTextures++];
}

/* GLdc bug workaround. In OpenGL, binding a texture name that doesn't exist
   (never generated, or deleted) creates the texture. GLdc tries to, but a
   shadowed variable in its glBindTexture leaves the texture unit pointing at
   NULL, and its assert then fails (or, without the assert, it reads and
   frees garbage - heap corruption). Serious Engine does this all the time:
   it deletes textures and binds the same name again before re-uploading.
   So create the texture object first: glGenTextures always hands out the
   lowest free name, so generate names until we get the one wanted, then give
   back the extras. */
/* GLdc has a fixed table of texture names (MAX_TEXTURE_COUNT in its
   config.h: 1088, name 0 reserved) and asserts when it runs out. Serious
   Engine takes a name per texture, per animation frame and per lightmap in
   the cache, so a big level can use them all up. Count the names alive here,
   refuse new ones near the end (a texture without a name draws plain, which
   beats a crash), and let the lightmap cache give names back first
   (ShadowMap.cpp asks DCGL_TextureNamesLow()). */
#define DCGL_MAX_TEXTURE_NAMES 1087
#define DCGL_TEXTURE_NAMES_SPARE 8
int DCGL_ctLiveTextures = 0;
static int _ctRefusedTextures = 0;

int DCGL_TextureNamesLow(void)
{
  return DCGL_ctLiveTextures > DCGL_MAX_TEXTURE_NAMES - 96;
}

static void APIENTRY dc_glGenTextures(GLsizei n, GLuint *textures)
{
  GLsizei i;
  for (i = 0; i < n; i++) {
    if (DCGL_ctLiveTextures >= DCGL_MAX_TEXTURE_NAMES - DCGL_TEXTURE_NAMES_SPARE) {
      if (_ctRefusedTextures++ == 0) {
        dbgio_printf("SSDC: out of GL texture names (%d in use) - new textures will draw plain\n",
                     DCGL_ctLiveTextures);
      }
      textures[i] = 0;
      continue;
    }
    glGenTextures(1, &textures[i]);
    DCGL_ctLiveTextures++;
  }
}

static void EnsureTextureExists(GLuint texture)
{
  static GLuint aTemp[1024];
  int ctTemp = 0;
  if (texture == 0 || glIsTexture(texture)) return;
  for (;;) {
    GLuint id = 0;
    glGenTextures(1, &id);
    if (id == texture) { DCGL_ctLiveTextures++; break; }
    if (id == 0 || id > texture || ctTemp == 1024) {
      /* can't get there (shouldn't happen); give up without binding garbage */
      if (id != 0) glDeleteTextures(1, &id);
      printf("DCGL: could not create texture name %u\n", (unsigned) texture);
      break;
    }
    aTemp[ctTemp++] = id;
  }
  if (ctTemp > 0) glDeleteTextures(ctTemp, aTemp);
}

static void APIENTRY dc_glBindTexture(GLenum target, GLuint texture)
{
  _ctBinds++;
  if (target == GL_TEXTURE_2D) _uiBoundTexture = texture;
  EnsureTextureExists(texture);
  glBindTexture(target, texture);
}

/* Mipmaps: the engine uploads a full mip chain for every texture, but the
   PowerVR can only mipmap square textures and GLdc rejects the rest (logging
   an error per level). For now only level 0 is uploaded and mipmap filters are
   turned into their plain equivalents. Saves ~25% of texture RAM as well. */
/* bytes per pixel of client data, or 0 if we don't know the format */
static int BytesPerPixel(GLenum format, GLenum type)
{
  if (type != GL_UNSIGNED_BYTE) return 0;
  switch (format) {
    case GL_RGBA:            return 4;
    case GL_RGB:             return 3;
    case GL_LUMINANCE_ALPHA: return 2;
    case GL_LUMINANCE:
    case GL_ALPHA:
    case GL_INTENSITY:       return 1;
    default:                 return 0;
  }
}

/* The PowerVR's smallest texture is 8x8 and GLdc rejects anything smaller.
   Serious Engine has tiny textures (1x1, 2x2, 4x4 - fog/haze tables, flat
   colors), so replicate their texels up to 8 in each small dimension. Texture
   coordinates are normalized, so the result looks exactly the same. */
#define DC_MIN_TEX 8
static unsigned char *_pubUpscaleBuffer = NULL;
static size_t _slUpscaleBuffer = 0;

static const GLvoid *UpscaleTiny(const GLvoid *data, GLsizei w, GLsizei h, int bpp,
                                 GLsizei *pw, GLsizei *ph)
{
  GLsizei nw = w < DC_MIN_TEX ? DC_MIN_TEX : w;
  GLsizei nh = h < DC_MIN_TEX ? DC_MIN_TEX : h;
  size_t needed = (size_t) nw * nh * bpp;
  GLsizei x, y;
  if (needed > _slUpscaleBuffer) {
    _pubUpscaleBuffer = (unsigned char *) realloc(_pubUpscaleBuffer, needed);
    _slUpscaleBuffer = needed;
  }
  for (y = 0; y < nh; y++) {
    const unsigned char *src = (const unsigned char *) data + (size_t)(y * h / nh) * w * bpp;
    unsigned char *dst = _pubUpscaleBuffer + (size_t) y * nw * bpp;
    for (x = 0; x < nw; x++) {
      memcpy(dst + (size_t) x * bpp, src + (size_t)(x * w / nw) * bpp, bpp);
    }
  }
  *pw = nw;
  *ph = nh;
  return _pubUpscaleBuffer;
}

static void APIENTRY dc_glTexImage2D(GLenum target, GLint level, GLint internalFormat,
                                     GLsizei width, GLsizei height, GLint border,
                                     GLenum format, GLenum type, const GLvoid *data)
{
  GLsizei upw = width, uph = height;
  if (level > 0) {
    return;
  }
  if ((width < DC_MIN_TEX || height < DC_MIN_TEX) && data != NULL) {
    int bpp = BytesPerPixel(format, type);
    if (bpp == 0) {
      printf("DCGL: can't enlarge %dx%d texture (format 0x%x, type 0x%x)\n",
             (int) width, (int) height, (unsigned) format, (unsigned) type);
    } else {
      data = UpscaleTiny(data, width, height, bpp, &upw, &uph);
    }
  }
  if (target == GL_TEXTURE_2D) {
    DCTexInfo *pti = FindTexInfo(_uiBoundTexture, 1);
    pti->width = width;
    pti->height = height;
    pti->internalFormat = internalFormat;
    pti->upWidth = upw;
    pti->upHeight = uph;
  }
  glTexImage2D(target, level, internalFormat, upw, uph, border, format, type, data);
}

static void APIENTRY dc_glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                                        GLsizei width, GLsizei height, GLenum format, GLenum type,
                                        const GLvoid *data)
{
  DCTexInfo *pti;
  if (level > 0) {
    return;  /* no mip levels exist, see dc_glTexImage2D */
  }
  /* a texture we enlarged: redo the whole upload (they are tiny anyway) */
  pti = FindTexInfo(_uiBoundTexture, 0);
  if (pti != NULL && (pti->upWidth != pti->width || pti->upHeight != pti->height)) {
    if (xoffset == 0 && yoffset == 0 && width == pti->width && height == pti->height) {
      dc_glTexImage2D(target, 0, pti->internalFormat, width, height, 0, format, type, data);
    }
    return;
  }
  glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, data);
}

static void APIENTRY dc_glTexParameteri(GLenum target, GLenum pname, GLint param)
{
  if (pname == GL_TEXTURE_MIN_FILTER) {
    switch (param) {
      case GL_NEAREST_MIPMAP_NEAREST:
      case GL_NEAREST_MIPMAP_LINEAR: param = GL_NEAREST; break;
      case GL_LINEAR_MIPMAP_NEAREST:
      case GL_LINEAR_MIPMAP_LINEAR:  param = GL_LINEAR;  break;
      default: break;
    }
  }
  glTexParameteri(target, pname, param);
}

static void APIENTRY dc_glDeleteTextures(GLsizei n, const GLuint *textures)
{
  int i;
  for (i = 0; i < n; i++) {
    if (textures[i] != 0 && glIsTexture(textures[i])) DCGL_ctLiveTextures--;
    DCTexInfo *pti = FindTexInfo(textures[i], 0);
    if (pti != NULL) {
      *pti = _atiTextures[--_ctTextures];  /* swap-remove */
    }
  }
  glDeleteTextures(n, (GLuint *) textures);  /* GLdc's prototype isn't const */
}

#ifndef GL_TEXTURE_COMPRESSED_ARB
#define GL_TEXTURE_COMPRESSED_ARB 0x86A1
#endif
#ifndef GL_TEXTURE_INTERNAL_FORMAT
#define GL_TEXTURE_INTERNAL_FORMAT 0x1003
#endif
#ifndef GL_TEXTURE_WIDTH
#define GL_TEXTURE_WIDTH 0x1000
#endif
#ifndef GL_TEXTURE_HEIGHT
#define GL_TEXTURE_HEIGHT 0x1001
#endif
#ifndef GL_TEXTURE_GREEN_SIZE
#define GL_TEXTURE_GREEN_SIZE 0x805D
#endif

static void APIENTRY dc_glGetTexLevelParameteriv(GLenum target, GLint level, GLenum pname, GLint *params)
{
  DCTexInfo *pti = FindTexInfo(_uiBoundTexture, 0);
  switch (pname) {
    case GL_TEXTURE_WIDTH:           *params = pti ? (pti->width  >> level) : 0; break;
    case GL_TEXTURE_HEIGHT:          *params = pti ? (pti->height >> level) : 0; break;
    case GL_TEXTURE_INTERNAL_FORMAT: *params = pti ? pti->internalFormat : GL_RGB; break;
    /* the PowerVR stores 16-bit texels - report that, so the engine uploads
       16-bit textures and doesn't waste RAM on 32-bit copies */
    case GL_TEXTURE_GREEN_SIZE:      *params = 5; break;
    case GL_TEXTURE_COMPRESSED_ARB:  *params = 0; break;
    default:                         *params = 0; break;
  }
}

/* ------------------------------------------------------------------------ */
/* Other functions GLdc doesn't have                                         */
/* ------------------------------------------------------------------------ */
static void APIENTRY dc_glArrayElement(GLint i) { (void) i; }  /* debug strip drawing only */
static void APIENTRY dc_glClearStencil(GLint s) { (void) s; }  /* no stencil on the PVR */
static void APIENTRY dc_glClipPlane(GLenum plane, const GLdouble *equation)
{
  /* user clip planes (mirrors) aren't supported by the PowerVR */
  (void) plane; (void) equation;
}
static void APIENTRY dc_glGetTexEnviv(GLenum target, GLenum pname, GLint *params)
{
  (void) target; (void) pname;
  *params = GL_MODULATE;
}


/* ------------------------------------------------------------------------ */
/* Scissor handling                                                          */
/* ------------------------------------------------------------------------ */
/* The engine keeps GL_SCISSOR_TEST on all the time, usually with a rect that
   covers the whole screen. GLdc then clips every triangle in software
   (apply_exact_scissor_clip), which is slow and buggy (see below). So the
   test is only really enabled when the rect is smaller than the screen. */
static GLboolean _bScissorWanted = GL_FALSE;   /* what the engine asked for */
static GLboolean _bScissorOn = GL_FALSE;       /* what GLdc currently has */
static GLboolean _bScissorBig = GL_FALSE;      /* rect is a 3D view (letterbox) */
static GLint _aiScissor[4] = {0, 0, 640, 480};

/* Big rects (the letterboxed 3D view in cutscenes) are drawn without GLdc's
   per-triangle software clip: see dc_glDrawArrays. Only the PowerVR's own
   tile clip (32x32 pixel tiles) applies then, so the rect is shrunk to whole
   tiles - the picture loses at most 31 pixels at an edge that isn't on a
   tile boundary (a 60-pixel letterbox bar becomes 64), and nothing leaks
   into the bars. 480 is 15 tiles, so GL and PowerVR row boundaries match. */
static void ApplyScissorRect(void)
{
  GLint x0 = _aiScissor[0], y0 = _aiScissor[1];
  GLint x1 = x0 + _aiScissor[2], y1 = y0 + _aiScissor[3];
  _bScissorBig = (_aiScissor[2] >= 320 && _aiScissor[3] >= 200);
  if (_bScissorBig) {
    GLint sx0 = (x0 <= 0) ? 0 : ((x0 + 31) & ~31);
    GLint sy0 = (y0 <= 0) ? 0 : ((y0 + 31) & ~31);
    GLint sx1 = (x1 >= 640) ? 640 : (x1 & ~31);
    GLint sy1 = (y1 >= 480) ? 480 : (y1 & ~31);
    if (sx1 > sx0 && sy1 > sy0) {
      glScissor(sx0, sy0, sx1 - sx0, sy1 - sy0);
      return;
    }
    _bScissorBig = GL_FALSE;
  }
  glScissor(_aiScissor[0], _aiScissor[1], _aiScissor[2], _aiScissor[3]);
}

static void UpdateScissor(void)
{
  GLboolean bFull = _aiScissor[0] <= 0 && _aiScissor[1] <= 0 &&
                    _aiScissor[0] + _aiScissor[2] >= 640 &&
                    _aiScissor[1] + _aiScissor[3] >= 480;
  GLboolean bOn = _bScissorWanted && !bFull;
  if (bOn != _bScissorOn) {
    _bScissorOn = bOn;
    if (bOn) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
  }
}

static void APIENTRY dc_glScissor(GLint x, GLint y, GLsizei w, GLsizei h)
{
  _aiScissor[0] = x; _aiScissor[1] = y; _aiScissor[2] = w; _aiScissor[3] = h;
  ApplyScissorRect();
  UpdateScissor();
}

static void APIENTRY dc_glEnable(GLenum cap)
{
  if (cap == GL_SCISSOR_TEST) { _bScissorWanted = GL_TRUE; UpdateScissor(); return; }
  glEnable(cap);
}

static void APIENTRY dc_glDisable(GLenum cap)
{
  if (cap == GL_SCISSOR_TEST) { _bScissorWanted = GL_FALSE; UpdateScissor(); return; }
  glDisable(cap);
}

static GLboolean APIENTRY dc_glIsEnabled(GLenum cap)
{
  if (cap == GL_SCISSOR_TEST) return _bScissorWanted;
  return glIsEnabled(cap);
}

/* GLdc bug workaround: with a scissor rect active, GLdc clips the primitives
   of a draw call in place, and a primitive that grows (a quad becomes two
   triangles, a clipped triangle becomes several) overwrites the next ones
   before they are read - that's what cut the menu text off after 2-3 letters.
   One primitive per call is safe, because GLdc copies it before writing.
   Only done while a real (smaller than screen) rect is active, so it costs
   nothing in normal rendering. */

/* Big (letterbox) rects: GLdc only clips GL_TRIANGLES and GL_QUADS in
   software, so each primitive goes as a GL_TRIANGLE_STRIP instead (a quad
   0,1,2,3 is the strip 0,1,3,2 - what GLdc makes of quads anyway). No
   software clip, no overwrite bug, and the PowerVR tile clip set up in
   ApplyScissorRect still applies. Cutscene frames spent ~100 ms in GLdc
   with every triangle clipped in software. */
static GLuint _DCIndex(GLenum type, const GLvoid *indices, GLsizei i)
{
  if (type == GL_UNSIGNED_INT)  return ((const GLuint *) indices)[i];
  if (type == GL_UNSIGNED_BYTE) return ((const GLubyte *) indices)[i];
  return ((const GLushort *) indices)[i];
}

static void APIENTRY dc_glDrawArrays(GLenum mode, GLint first, GLsizei count)
{
  _ctDrawCalls++; _ctDrawVerts += (unsigned) count;
  if (_bScissorOn && (mode == GL_QUADS || mode == GL_TRIANGLES)) {
    GLsizei n = (mode == GL_QUADS) ? 4 : 3;
    GLsizei i;
    if (_bScissorBig) {
      for (i = 0; i + n <= count; i += n) {
        if (n == 3) {
          glDrawArrays(GL_TRIANGLE_STRIP, first + i, 3);
        } else {
          GLuint aidx[4];
          aidx[0] = first + i;     aidx[1] = first + i + 1;
          aidx[2] = first + i + 3; aidx[3] = first + i + 2;
          glDrawElements(GL_TRIANGLE_STRIP, 4, GL_UNSIGNED_INT, aidx);
        }
      }
      return;
    }
    for (i = 0; i + n <= count; i += n) glDrawArrays(mode, first + i, n);
    return;
  }
  glDrawArrays(mode, first, count);
}

static void APIENTRY dc_glDrawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid *indices)
{
  _ctDrawCalls++; _ctDrawVerts += (unsigned) count;
  if (_bScissorOn && (mode == GL_QUADS || mode == GL_TRIANGLES)) {
    GLsizei n = (mode == GL_QUADS) ? 4 : 3;
    GLsizei isz = (type == GL_UNSIGNED_INT) ? 4 : (type == GL_UNSIGNED_BYTE) ? 1 : 2;
    GLsizei i;
    if (_bScissorBig) {
      for (i = 0; i + n <= count; i += n) {
        GLuint aidx[4];
        aidx[0] = _DCIndex(type, indices, i);
        aidx[1] = _DCIndex(type, indices, i + 1);
        if (n == 3) {
          aidx[2] = _DCIndex(type, indices, i + 2);
        } else {
          aidx[2] = _DCIndex(type, indices, i + 3);
          aidx[3] = _DCIndex(type, indices, i + 2);
        }
        glDrawElements(GL_TRIANGLE_STRIP, n, GL_UNSIGNED_INT, aidx);
      }
      return;
    }
    for (i = 0; i + n <= count; i += n) {
      glDrawElements(mode, n, type, (const GLubyte *) indices + (size_t) i * isz);
    }
    return;
  }
  glDrawElements(mode, count, type, indices);
}

/* ------------------------------------------------------------------------ */
/* Name -> function table (kept sorted by name for bsearch)                  */
/* ------------------------------------------------------------------------ */
typedef struct { const char *name; void *fn; } DCGLEntry;
// GLdc has no glReadPixels: it asserts and halts the game. The engine reads
// pixels for two things: lens flare visibility (one depth value per flare)
// and screenshots / savegame thumbnails. Depth reads come back as "nearest"
// (0) so flares count as hidden; colour reads leave the caller's buffer as it
// is (the engine fills it with grey first).
static void dc_glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h,
                            GLenum format, GLenum type, GLvoid *pixels)
{
  (void)x; (void)y;
  if (pixels == NULL || w <= 0 || h <= 0) return;
  if (format == GL_DEPTH_COMPONENT && type == GL_FLOAT) {
    float *pf = (float *)pixels;
    for (GLsizei i = 0; i < w * h; i++) pf[i] = 0.0f;
  }
}

/* Time spent inside GLdc's draw calls (it transforms, clips and queues each
   vertex on the CPU) and texture uploads (lightmaps, twiddling on the CPU),
   for the timing line: tells "the engine is slow" from "GLdc is slow". */
#include <arch/timer.h>
uint64_t DCGL_usIndexedDraw = 0;
uint64_t DCPhase_us[DC_PHASE_COUNT], DCPhase_glUs[DC_PHASE_COUNT];
unsigned DCPhase_depth[DC_PHASE_COUNT];
extern int dc_bOptProfilePhases;
extern int dc_iModelBudgetMode;
unsigned DCMove_counts[DC_MOVE_COUNTER_COUNT];
extern void DCVisRayReport(void);
static uint64_t _usGLDrawStart = 0, _usGLUpload = 0;
static unsigned long _ulUploadBytes = 0;

static void APIENTRY dc_glDrawArrays_timed(GLenum mode, GLint first, GLsizei count)
{
  uint64_t us = timer_us_gettime64();
  dc_glDrawArrays(mode, first, count);
  DCGL_usIndexedDraw += timer_us_gettime64() - us;
}
static void APIENTRY dc_glDrawElements_timed(GLenum mode, GLsizei count, GLenum type, const GLvoid *indices)
{
  uint64_t us = timer_us_gettime64();
  dc_glDrawElements(mode, count, type, indices);
  DCGL_usIndexedDraw += timer_us_gettime64() - us;
}
#if defined(DC_GLDC_BRUSH_TRIAL)
extern int dc_bOptProfile;
extern int dc_bOptBrushStrips;
extern int dc_bOptDirectBrushes;
void glKosSetBrushBatch(GLboolean active, GLboolean direct);
void glKosReportBrushBatches(unsigned frames);

void DCGL_DrawBrushElements(GLsizei count, GLenum type, const GLvoid *indices, GLboolean direct)
{
  if (dc_bOptProfile || dc_bOptBrushStrips || dc_bOptDirectBrushes) {
    glKosSetBrushBatch(GL_TRUE, direct && dc_bOptDirectBrushes && !_bScissorOn);
    dc_glDrawElements_timed(GL_TRIANGLES, count, type, indices);
    glKosSetBrushBatch(GL_FALSE, GL_FALSE);
  } else {
    dc_glDrawElements_timed(GL_TRIANGLES, count, type, indices);
  }
}
#endif

static void APIENTRY dc_glTexImage2D_timed(GLenum target, GLint level, GLint internalFormat,
    GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *data)
{
  uint64_t us = timer_us_gettime64();
  dc_glTexImage2D(target, level, internalFormat, width, height, border, format, type, data);
  _usGLUpload += timer_us_gettime64() - us;
  _ulUploadBytes += (unsigned long) width * height * 4;
}
static void APIENTRY dc_glTexSubImage2D_timed(GLenum target, GLint level, GLint xoffset, GLint yoffset,
    GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *data)
{
  uint64_t us = timer_us_gettime64();
  dc_glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, data);
  _usGLUpload += timer_us_gettime64() - us;
  _ulUploadBytes += (unsigned long) width * height * 4;
}

#define E(n)       { #n, (void *) &n }
#define S(n, impl) { #n, (void *) &impl }

static const DCGLEntry _aEntries[] = {
  S(glActiveTexture, glActiveTextureARB),
  E(glActiveTextureARB),
  E(glAlphaFunc),
  S(glArrayElement, dc_glArrayElement),
  E(glBegin),
  S(glBindTexture, dc_glBindTexture),
  E(glBlendFunc),
  E(glClear),
  E(glClearColor),
  E(glClearDepth),
  S(glClearStencil, dc_glClearStencil),
  E(glClientActiveTextureARB),
  S(glClipPlane, dc_glClipPlane),
  E(glColor4f),
  E(glColor4ubv),
  E(glColorMask),
  E(glColorPointer),
  E(glCullFace),
  S(glDeleteTextures, dc_glDeleteTextures),
  E(glDepthFunc),
  E(glDepthMask),
  E(glDepthRange),
  S(glDisable, dc_glDisable),
  E(glDisableClientState),
  S(glDrawArrays, dc_glDrawArrays_timed),
  E(glDrawBuffer),
  S(glDrawElements, dc_glDrawElements_timed),
  S(glEnable, dc_glEnable),
  E(glEnableClientState),
  E(glEnd),
  E(glFinish),
  E(glFrontFace),
  E(glFrustum),
  S(glGenTextures, dc_glGenTextures),
  E(glGetError),
  E(glGetFloatv),
  E(glGetIntegerv),
  E(glGetString),
  S(glGetTexEnviv, dc_glGetTexEnviv),
  S(glGetTexLevelParameteriv, dc_glGetTexLevelParameteriv),
  E(glHint),
  S(glIsEnabled, dc_glIsEnabled),
  E(glLoadIdentity),
  E(glLoadMatrixf),
  E(glMatrixMode),
  E(glMultMatrixf),
  E(glNormalPointer),
  E(glOrtho),
  E(glPixelStorei),
  E(glPointSize),
  E(glPolygonMode),
  E(glPolygonOffset),
  S(glReadPixels, dc_glReadPixels),
  E(glScalef),
  S(glScissor, dc_glScissor),
  E(glShadeModel),
  E(glTexCoord2f),
  E(glTexCoordPointer),
  E(glTexEnvf),
  E(glTexEnvi),
  S(glTexImage2D, dc_glTexImage2D_timed),
  S(glTexParameteri, dc_glTexParameteri),
  S(glTexSubImage2D, dc_glTexSubImage2D_timed),
  E(glTranslatef),
  E(glVertex2f),
  E(glVertex3f),
  E(glVertexPointer),
  E(glViewport),
};

static int CompareEntry(const void *key, const void *entry)
{
  return strcmp((const char *) key, ((const DCGLEntry *) entry)->name);
}

void *DCGL_GetProcAddress(const char *name)
{
  const DCGLEntry *pe = (const DCGLEntry *) bsearch(name, _aEntries,
    sizeof(_aEntries) / sizeof(_aEntries[0]), sizeof(_aEntries[0]), CompareEntry);
  return pe ? pe->fn : NULL;
}

/* sanity check for the sort order, run once at startup */
int DCGL_CheckTable(void)
{
  size_t i;
  for (i = 1; i < sizeof(_aEntries) / sizeof(_aEntries[0]); i++) {
    if (strcmp(_aEntries[i-1].name, _aEntries[i].name) >= 0) {
      printf("DCGL: table not sorted at %s\n", _aEntries[i].name);
      return 0;
    }
  }
  return 1;
}

static int _bGLInitialized = 0;

void DCGL_Init(void)
{
  if (!_bGLInitialized) {
    if (dc_bOptSmallGLLists || dc_bOptSmallGLImmediate) {
      GLdcConfig config;
      glKosInitConfig(&config);
      // GLdc can grow all three lists in 256-entry increments. Avoid
      // reserving large geometry buffers during menus and level loading.
      if (dc_bOptSmallGLLists) {
        config.initial_op_capacity = 1024;
        config.initial_tr_capacity = 1024;
        config.initial_pt_capacity = 256;
      }
      if (dc_bOptSmallGLImmediate) config.initial_immediate_capacity = 256;
      glKosInitEx(&config);
    } else {
      glKosInit();
    }
    _bGLInitialized = 1;
  }
}

static int _bGLInitialized;   /* defined below */

/* free / used texture memory in KB, for the loading log */
void DCGL_TextureMemoryKB(int *piFree, int *piUsed)
{
  GLint iFree = 0, iUsed = 0;
  if (_bGLInitialized) {
    glGetIntegerv(GL_FREE_TEXTURE_MEMORY_KOS, &iFree);
    glGetIntegerv(GL_USED_TEXTURE_MEMORY_KOS, &iUsed);
  }
  *piFree = (int)(iFree / 1024);
  *piUsed = (int)(iUsed / 1024);
}

/* frame counter, read by the watchdog thread in SeriousSam.cpp */
volatile unsigned int DCGL_ctFrames = 0;

#ifdef DC_MEMGUARD
void DCGuardCheckQuarantine(void);
void DCHeapCheck(const char *strWhere, unsigned long ulCaller);
#endif

/* Memory report from the game thread every 10 s while frames are drawn.
   "in use" is what is really allocated now; "high-water" is how far the heap
   ever grew (what a 16 MB console must fit); the difference is free space
   left inside the heap (fragmentation or memory freed after a peak). */
#include <malloc.h>
#include <arch/timer.h>
extern long dc_slShadowCacheBytes;   /* GfxLibrary.cpp */
extern long dc_slSoundBytes;         /* SoundData.cpp */
extern long dc_slSoundSpuBytes;      /* DCAicaSound.c: sound RAM used */
extern void *mm_sbrk(unsigned long increment);
extern int dbgio_printf(const char *fmt, ...);
/* Where a frame's time goes, averaged over the 10 s between reports:
   game = game logic (timer handlers + GameMainLoop, measured in
   SeriousSam.cpp), swap = glKosSwapBuffers (GLdc sends the frame's polygons
   to the PowerVR and waits for the previous frame), draw = everything else
   (the engine preparing and issuing the frame on the CPU). */
uint64_t DCGL_usGame = 0;
static uint64_t _usSwap = 0, _usFramesStart = 0;
static unsigned _ctTimedFrames = 0;
static unsigned long long _ullDrawCalls = 0, _ullDrawVerts = 0, _ullBinds = 0;

#if defined(DC_PROFILE)
extern void DCProfile_Report(void);   /* GfxLibrary.cpp */
#endif

static void DCGL_TimingReport(uint64_t usNow)
{
#if defined(DC_PROFILE)
  DCProfile_Report();
#endif
  if (_ctTimedFrames > 0 && _usFramesStart != 0) {
    double dFrames = (double) _ctTimedFrames;
    double dFrameMs = (double)(usNow - _usFramesStart) / 1000.0 / dFrames;
    double dGameMs = (double) DCGL_usGame / 1000.0 / dFrames;
    double dSwapMs = (double) _usSwap / 1000.0 / dFrames;
    double dDrawMs = dFrameMs - dGameMs - dSwapMs;
    dbgio_printf("SSDC: frame %.1f ms = game %.1f + draw %.1f + swap/PowerVR %.1f; per frame %lu draw calls, %lu vertices, %lu texture binds\n",
                 dFrameMs, dGameMs, dDrawMs, dSwapMs,
                 (unsigned long)(_ullDrawCalls / _ctTimedFrames),
                 (unsigned long)(_ullDrawVerts / _ctTimedFrames),
                 (unsigned long)(_ullBinds / _ctTimedFrames));
    dbgio_printf("SSDC: of the draw time: GLdc draw calls %.1f ms, texture uploads %.1f ms (%lu KB) per frame\n",
                 (double) (DCGL_usIndexedDraw - _usGLDrawStart) / 1000.0 / dFrames, (double) _usGLUpload / 1000.0 / dFrames,
                 (unsigned long)(_ulUploadBytes / 1024 / _ctTimedFrames));
    if (dc_bOptProfilePhases || dc_iModelBudgetMode) {
      static const char *const names[DC_PHASE_COUNT] = {
        "timers", "events", "movers", "clip", "visibility", "models", "particles",
        "shadows", "hud", "model_unpack", "model_pack", "effect_mips", "filter_bitmap",
        "model_setup", "model_transform", "model_lights", "model_mip",
        "model_bounds", "model_sort", "clip_cache", "clip_brushes",
        "clip_nonzoning", "clip_models", "ray_cast", "ray_model_box", "targeting",
        "clip_zoning", "clip_project", "clip_model_test", "clip_narrow_model",
        "grid_find", "grid_move", "try_move", "scan_edges", "scan_line",
        "surface_stack", "edge_step", "edge_add", "edge_remove", "pass_portal",
        "model_entity", "model_view", "model_surfaces", "model_texture",
        "model_effect_update", "model_effect_mips", "model_shadow",
        "model_attachment", "model_weapon", "model_fog_haze"
      };
      for (int i = 0; i < DC_PHASE_COUNT; ++i) {
        if (dc_iModelBudgetMode && !DCPhase_us[i]) continue;
        dbgio_printf("SSDC: phase %s frames=%u total_us=%llu gldc_us=%llu\n",
          names[i], _ctTimedFrames, (unsigned long long)DCPhase_us[i],
          (unsigned long long)DCPhase_glUs[i]);
      }
    }
  }
#if defined(DC_GLDC_BRUSH_TRIAL)
  if (_ctTimedFrames && (dc_bOptProfile || dc_bOptBrushStrips || dc_bOptDirectBrushes)) {
    glKosReportBrushBatches(_ctTimedFrames);
  }
#endif
  if (dc_bOptProfilePhases && !dc_iModelBudgetMode) {
    dbgio_printf("SSDC: collision counters: passes=%u movers=%u attempts=%u retries=%u clips=%u\n",
      DCMove_counts[DC_MOVE_PASSES], DCMove_counts[DC_MOVE_ENTITIES],
      DCMove_counts[DC_MOVE_ATTEMPTS], DCMove_counts[DC_MOVE_RETRIES],
      DCMove_counts[DC_MOVE_WORLD_CLIPS]);
    dbgio_printf("SSDC: ai counters: events=%u touches=%u path_lookups=%u path_searches=%u path_nodes=%u marker_scan=%u\n",
      DCMove_counts[DC_MOVE_EVENTS], DCMove_counts[DC_MOVE_TOUCHES],
      DCMove_counts[DC_MOVE_PATH_LOOKUPS], DCMove_counts[DC_MOVE_PATH_SEARCHES],
      DCMove_counts[DC_MOVE_PATH_NODES], DCMove_counts[DC_MOVE_MARKER_SCAN]);
  }
  DCVisRayReport();
  memset(DCMove_counts, 0, sizeof(DCMove_counts));
  memset(DCPhase_us, 0, sizeof(DCPhase_us));
  memset(DCPhase_glUs, 0, sizeof(DCPhase_glUs));
  _usGLDrawStart = DCGL_usIndexedDraw;
  _usGLUpload = 0;
  _ulUploadBytes = 0;
  _usFramesStart = usNow;
  _ctTimedFrames = 0;
  DCGL_usGame = 0; _usSwap = 0;
  _ullDrawCalls = _ullDrawVerts = _ullBinds = 0;
}

static void DCGL_MemoryReport(void)
{
  static uint64_t ullNext = 0;
  uint64_t ullNow = timer_ms_gettime64();
  if (ullNow < ullNext) return;
  ullNext = ullNow + 10000;
  DCGL_TimingReport(timer_us_gettime64());
  struct mallinfo mi = mallinfo();
  long slTop = (long)(unsigned long)mm_sbrk(0);
  long slLeft16 = ((long)0x8d000000L - slTop) / 1024;
  dbgio_printf("SSDC: memory: in use %d KB, free inside heap %d KB, high-water %ld KB %s 16 MB, lightmap cache %ld KB, sounds %ld KB (+%ld KB in sound RAM), GL textures %d of %d%s\n",
               mi.uordblks / 1024, mi.fordblks / 1024,
               slLeft16 < 0 ? -slLeft16 : slLeft16, slLeft16 < 0 ? "OVER" : "under",
               dc_slShadowCacheBytes / 1024, dc_slSoundBytes / 1024, dc_slSoundSpuBytes / 1024,
               DCGL_ctLiveTextures, DCGL_MAX_TEXTURE_NAMES,
               _ctRefusedTextures > 0 ? " - RAN OUT" : "");
#if defined(DC_SMALLPOOL)
  {
    /* small-block pool (DCSmallPool.c): mallinfo counts its chunks as in use */
    extern int dc_bOptSmallBlockPool, dc_iSmallPoolChunkKB;
    extern volatile uint32_t dc_smallPoolLive[8], dc_smallPoolChunks,
        dc_smallPoolPeakChunks, dc_smallPoolChunksFreed, dc_smallPoolFallbacks;
    extern size_t DCPoolFreeBytes(void);
    if (dc_bOptSmallBlockPool) {
      unsigned long ctLive = 0;
      for (int i = 0; i < 8; i++) ctLive += dc_smallPoolLive[i];
      dbgio_printf("SSDC: small-block pool: %lu blocks, %lu KB in %lu chunks (peak %lu, %lu freed), "
                   "%lu KB spare inside, %lu fallbacks\n",
                   ctLive, (unsigned long)dc_smallPoolChunks * (unsigned long)dc_iSmallPoolChunkKB, (unsigned long)dc_smallPoolChunks,
                   (unsigned long)dc_smallPoolPeakChunks, (unsigned long)dc_smallPoolChunksFreed,
                   (unsigned long)(DCPoolFreeBytes() / 1024), (unsigned long)dc_smallPoolFallbacks);
    }
  }
#endif
  {
    /* shared filenames (DCFilenamePool.cpp) */
    extern int dc_bOptSharedFilenames;
    extern unsigned dc_ctFilenamePoolEntries, dc_ctFilenamePoolRefs,
        dc_ctFilenamePoolBytes, dc_ctFilenamePoolTableBytes;
    if (dc_bOptSharedFilenames) {
      dbgio_printf("SSDC: shared filenames: %u names for %u uses, %u B + %u B table\n",
                   dc_ctFilenamePoolEntries, dc_ctFilenamePoolRefs,
                   dc_ctFilenamePoolBytes, dc_ctFilenamePoolTableBytes);
    }
  }
  if (dc_bVerboseLog) DCTexture_ReportMainMemory();
}

void DCGL_SwapBuffers(void)
{
  DCGL_ctFrames++;
  DCGL_MemoryReport();
#ifdef DC_MEMGUARD
  DCGuardCheckQuarantine();   /* catch writes to freed memory once per frame */
  DCHeapCheck("before frame swap", DCGL_ctFrames);
#endif
  _ullDrawCalls += _ctDrawCalls; _ullDrawVerts += _ctDrawVerts; _ullBinds += _ctBinds;
  _ctDrawCalls = _ctDrawVerts = _ctBinds = 0;
  _ctTimedFrames++;
  {
    uint64_t usBefore = timer_us_gettime64();
    glKosSwapBuffers();
    _usSwap += timer_us_gettime64() - usBefore;
  }
}
