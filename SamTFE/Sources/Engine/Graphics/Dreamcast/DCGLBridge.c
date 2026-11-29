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

/* ------------------------------------------------------------------------ */
/* Texture bookkeeping for glGetTexLevelParameteriv (not in GLdc).           */
/* The engine asks for level-0 size/format of the bound texture to account   */
/* for texture memory.                                                       */
/* ------------------------------------------------------------------------ */
typedef struct {
  GLuint name;
  GLint width, height, internalFormat;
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
  return &_atiTextures[_ctTextures++];
}

static void APIENTRY dc_glBindTexture(GLenum target, GLuint texture)
{
  if (target == GL_TEXTURE_2D) _uiBoundTexture = texture;
  glBindTexture(target, texture);
}

/* Mipmaps: the engine uploads a full mip chain for every texture, but the
   PowerVR can only mipmap square textures and GLdc rejects the rest (logging
   an error per level). For now only level 0 is uploaded and mipmap filters are
   turned into their plain equivalents. Saves ~25% of texture RAM as well. */
static void APIENTRY dc_glTexImage2D(GLenum target, GLint level, GLint internalFormat,
                                     GLsizei width, GLsizei height, GLint border,
                                     GLenum format, GLenum type, const GLvoid *data)
{
  if (level > 0) {
    return;
  }
  if (target == GL_TEXTURE_2D && level == 0) {
    DCTexInfo *pti = FindTexInfo(_uiBoundTexture, 1);
    pti->width = width;
    pti->height = height;
    pti->internalFormat = internalFormat;
  }
  glTexImage2D(target, level, internalFormat, width, height, border, format, type, data);
}

static void APIENTRY dc_glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                                        GLsizei width, GLsizei height, GLenum format, GLenum type,
                                        const GLvoid *data)
{
  if (level > 0) {
    return;  /* no mip levels exist, see dc_glTexImage2D */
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
/* Name -> function table (kept sorted by name for bsearch)                  */
/* ------------------------------------------------------------------------ */
typedef struct { const char *name; void *fn; } DCGLEntry;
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
  E(glDisable),
  E(glDisableClientState),
  E(glDrawArrays),
  E(glDrawBuffer),
  E(glDrawElements),
  E(glEnable),
  E(glEnableClientState),
  E(glEnd),
  E(glFinish),
  E(glFrontFace),
  E(glFrustum),
  E(glGenTextures),
  E(glGetError),
  E(glGetFloatv),
  E(glGetIntegerv),
  E(glGetString),
  S(glGetTexEnviv, dc_glGetTexEnviv),
  S(glGetTexLevelParameteriv, dc_glGetTexLevelParameteriv),
  E(glHint),
  E(glIsEnabled),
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
  E(glReadPixels),
  E(glScalef),
  E(glScissor),
  E(glShadeModel),
  E(glTexCoord2f),
  E(glTexCoordPointer),
  E(glTexEnvf),
  E(glTexEnvi),
  S(glTexImage2D, dc_glTexImage2D),
  S(glTexParameteri, dc_glTexParameteri),
  S(glTexSubImage2D, dc_glTexSubImage2D),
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
    glKosInit();
    _bGLInitialized = 1;
  }
}

void DCGL_SwapBuffers(void)
{
  glKosSwapBuffers();
}
