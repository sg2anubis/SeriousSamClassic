#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>

#include "state.h"
#include "private.h"
#include "platform.h"

GLubyte ACTIVE_CLIENT_TEXTURE;

extern GLboolean AUTOSORT_ENABLED;

#define ITERATE(count) \
    GLuint i = count; \
    while(i--)


typedef GLuint (*IndexParseFunc)(const GLubyte* in);

static inline GLuint _parseUByteIndex(const GLubyte* in) {
    return (GLuint) *in;
}

static inline GLuint _parseUIntIndex(const GLubyte* in) {
    return *((GLuint*) in);
}

static inline GLuint _parseUShortIndex(const GLubyte* in) {
    return *((GLshort*) in);
}

GL_FORCE_INLINE GLsizei index_size(GLenum type) {
    switch(type) {
    case GL_UNSIGNED_BYTE: return sizeof(GLubyte);
    case GL_UNSIGNED_SHORT: return sizeof(GLushort);
    case GL_UNSIGNED_INT: return sizeof(GLuint);
    default: return sizeof(GLushort);
    }
}

GL_FORCE_INLINE IndexParseFunc _calcParseIndexFunc(GLenum type) {
    switch(type) {
    case GL_UNSIGNED_BYTE:
        return &_parseUByteIndex;
    break;
    case GL_UNSIGNED_INT:
        return &_parseUIntIndex;
    break;
    case GL_UNSIGNED_SHORT:
    default:
        break;
    }

    return &_parseUShortIndex;
}


/* There was a bug in this macro that shipped with Kos
 * which has now been fixed. But just in case...
 */
#undef mat_trans_single3_nodiv
#define mat_trans_single3_nodiv(x, y, z) { \
    register float __x __asm__("fr12") = (x); \
    register float __y __asm__("fr13") = (y); \
    register float __z __asm__("fr14") = (z); \
    __asm__ __volatile__( \
                          "fldi1 fr15\n" \
                          "ftrv  xmtrx, fv12\n" \
                          : "=f" (__x), "=f" (__y), "=f" (__z) \
                          : "0" (__x), "1" (__y), "2" (__z) \
                          : "fr15"); \
    x = __x; y = __y; z = __z; \
}


/* FIXME: Is this right? Shouldn't it be fr12->15? */
#undef mat_trans_normal3
#define mat_trans_normal3(x, y, z) { \
    register float __x __asm__("fr8") = (x); \
    register float __y __asm__("fr9") = (y); \
    register float __z __asm__("fr10") = (z); \
    __asm__ __volatile__( \
                          "fldi0 fr11\n" \
                          "ftrv  xmtrx, fv8\n" \
                          : "=f" (__x), "=f" (__y), "=f" (__z) \
                          : "0" (__x), "1" (__y), "2" (__z) \
                          : "fr11"); \
    x = __x; y = __y; z = __z; \
}

#ifdef GLDC_COMPACT_VERTICES
/* Serious Sam Dreamcast port: each draw is generated in this scratch buffer
 * as 64-byte Vertex records (header in slot 0 when needed), then packed into
 * the list as 32-byte CompactVertex records by packSubmission(). */
static AlignedVector DRAW_SCRATCH;
static GLboolean DRAW_SCRATCH_READY = GL_FALSE;

void _glReleaseDrawScratch(void) {
    if(!DRAW_SCRATCH_READY) return;
    aligned_vector_cleanup(&DRAW_SCRATCH);
    DRAW_SCRATCH_READY = GL_FALSE;
}
#endif

GL_FORCE_INLINE PolyHeader *_glSubmissionTargetHeader(SubmissionTarget* target) {
#if defined(GLDC_COMPACT_VERTICES)
    return (PolyHeader*) aligned_vector_at(&DRAW_SCRATCH, target->header_offset);
#elif defined(GLDC_SEGMENTED_LISTS)
    gl_assert(target->header_offset < target->block->size);
    return (PolyHeader*)&target->block->vertices[target->header_offset];
#else
    gl_assert(target->header_offset < aligned_vector_size(&target->output->vector));
    return aligned_vector_at(&target->output->vector, target->header_offset);
#endif
}

GL_INLINE_DEBUG Vertex* _glSubmissionTargetStart(SubmissionTarget* target) {
#if defined(GLDC_COMPACT_VERTICES)
    return (Vertex*) aligned_vector_at(&DRAW_SCRATCH, target->start_offset);
#elif defined(GLDC_SEGMENTED_LISTS)
    gl_assert(target->start_offset < target->block->size);
    return &target->block->vertices[target->start_offset];
#else
    gl_assert(target->start_offset < aligned_vector_size(&target->output->vector));
    return aligned_vector_at(&target->output->vector, target->start_offset);
#endif
}

Vertex* _glSubmissionTargetEnd(SubmissionTarget* target) {
    return _glSubmissionTargetStart(target) + target->count;
}

GL_FORCE_INLINE void genTriangles(Vertex* output, GLuint count) {
    Vertex* it = output + 2;

    GLuint i;
    for(i = 0; i < count; i += 3) {
        it->flags = GPU_CMD_VERTEX_EOL;
        it += 3;
    }
}

GL_FORCE_INLINE void genQuads(Vertex* output, GLuint count) {
    Vertex* pen = output + 2;
    Vertex* final = output + 3;
    GLuint i = count >> 2;
    while(i--) {
        PREFETCH(pen + 4);
        PREFETCH(final + 4);

        swapVertex(pen, final);
        final->flags = GPU_CMD_VERTEX_EOL;

        pen += 4;
        final += 4;
    }
}

GL_FORCE_INLINE void genTriangleStrip(Vertex* output, GLuint count) {
    output[count - 1].flags = GPU_CMD_VERTEX_EOL;
}

#define QUADSTRIP_COUNT(count) (((count) - 2) * 2)
static GL_NO_INLINE void genQuadStrip(Vertex* output, GLuint count) {
    Vertex* dst = output + QUADSTRIP_COUNT(count) - 1;
    Vertex* src = output + count;//(count - 1);

    for (; count > 2; count -= 2) {
        // Have to copy because of src/dst overlapping on first quad
		Vertex src1 = src[-1], src2 = src[-2], src3 = src[-3], src4 = src[-4];

        *dst   = src3;
        (*dst--).flags = GPU_CMD_VERTEX_EOL;
        *dst-- = src4;
        *dst-- = src1;
        *dst-- = src2;
        src -= 2;
    }
}

#define TRIFAN_COUNT(count) (((count) - 2) * 3)
static GL_NO_INLINE void genTriangleFan(Vertex* output, GLuint count) {
    Vertex* dst = output + TRIFAN_COUNT(count) - 1;
    Vertex* src = output + count - 1;

    // Triangles generated as {first vertex, prior vertex, current vertex}
    // e.g. {v1, v2, v3, v4} produces {v1, v2, v3}, {v1, v3, v4}
    for (; count > 2; count--) {
        *dst   = *src--;
        (*dst--).flags = GPU_CMD_VERTEX_EOL;
        *dst-- = *src;
        *dst-- = *output;
    }
}

#define POINTS_COUNT(count) ((count) * 4)
static GL_NO_INLINE void genPoints(Vertex* output, GLuint count) {
    Vertex* dst = output + POINTS_COUNT(count) - 1;
    Vertex* src = output + count - 1;
    float half_size = _glGetHalfPointSize();

    // Expands v to { v + (S/2,-S/2), v + (S/2,S/2), v + (-S/2,-S/2), (-S/2,S/2) }
    for (; count > 0; count--, src--) {
        *dst = *src;
        dst->flags = GPU_CMD_VERTEX_EOL;
        dst->xyz[0] -= half_size; dst->xyz[1] += half_size;
        dst--;

        *dst = *src;
        dst->xyz[0] += half_size; dst->xyz[1] += half_size;
        dst--;

        *dst = *src;
        dst->xyz[0] -= half_size; dst->xyz[1] -= half_size;
        dst--;

        *dst = *src;
        dst->xyz[0] += half_size; dst->xyz[1] -= half_size;
        dst--;
    }
}

// Heavily based on the pvrline example by jnmartin84
// Which is based on https://devcry.heiho.net/html/2017/20170820-opengl-line-drawing.html
static Vertex* draw_line(Vertex* dst, Vertex* v1, Vertex* v2) {
    Vertex ov1 = *v1;
    Vertex ov2 = *v2;
    // TODO don't copy unless dst might overlap v1/v2

	// Essentially "expands" a line into a quad by
    // 1) Calculating normal of the line from v1 to v2
	// 2) Scaling normal by the line width
	// 3) Offseting the endpoints wrt the scaled normal
    float dx = ov2.xyz[0] - ov1.xyz[0];
    float dy = ov2.xyz[1] - ov1.xyz[1];

    float inverse_mag = fast_rsqrt((dx*dx) + (dy*dy)) * _glGetHalfLineWidth();
    float nx = -dy * inverse_mag;
    float ny =  dx * inverse_mag;

    *dst = ov2;
    dst->flags = GPU_CMD_VERTEX_EOL;
    dst->xyz[0] -= nx;
    dst->xyz[1] -= ny;
    dst--;

    *dst = ov1;
    dst->xyz[0] -= nx;
    dst->xyz[1] -= ny;
    dst--;

    *dst = ov2;
    dst->xyz[0] += nx;
    dst->xyz[1] += ny;
    dst--;

    *dst = ov1;
    dst->xyz[0] += nx;
    dst->xyz[1] += ny;
    dst--;

    return dst;
}

#define LINES_COUNT(count) (((count) / 2) * 4)
static GL_NO_INLINE void genLines(Vertex* output, GLuint count) {
    Vertex* dst = output + LINES_COUNT(count) - 1;
    Vertex* src = output + count - 1;

    // Draws line using two vertices
    for (; count >= 2; count -= 2, src -= 2) {
        dst = draw_line(dst, src, src - 1);
    }
}

#define LINE_STRIP_COUNT(count) (((count) - 1) * 4)
static GL_NO_INLINE void genLineStrip(Vertex* output, GLuint count) {
    Vertex* dst = output + LINE_STRIP_COUNT(count) - 1;
    Vertex* src = output + count - 1;

    // Draws line using current and prior vertex
    for (; count > 1; count--, src--) {
        dst = draw_line(dst, src, src - 1);
    }
}

#define LINE_LOOP_COUNT(count) ((count) * 4)
static GL_NO_INLINE void genLineLoop(Vertex* output, GLuint count) {
    Vertex* dst = output + LINE_LOOP_COUNT(count) - 1;
    Vertex* src = output + count - 1;
	Vertex last = *src, first = *output;

    // Draws line using current and prior vertex
    for (; count > 1; count--, src--) {
        dst = draw_line(dst, src, src - 1);
    }

    // Connect first and last vertex
	draw_line(dst, &first, &last);
}

static void _readPositionData(const GLuint first, const GLuint count, Vertex* it) {
    const ReadAttributeFunc func = ATTRIB_LIST.vertex_func;
    const GLsizei vstride = ATTRIB_LIST.vertex.stride;
    const GLubyte* vptr = ((GLubyte*) ATTRIB_LIST.vertex.ptr + (first * vstride));

    ITERATE(count) {
        PREFETCH(vptr + vstride);
        func(vptr, (GLubyte*) it);
        it->flags = GPU_CMD_VERTEX;

        vptr += vstride;
        ++it;
    }
}

static void _readUVData(const GLuint first, const GLuint count, Vertex* it) {
    const ReadAttributeFunc func = ATTRIB_LIST.uv_func;
    const GLsizei uvstride = ATTRIB_LIST.uv.stride;
    const GLubyte* uvptr = ((GLubyte*) ATTRIB_LIST.uv.ptr + (first * uvstride));

    ITERATE(count) {
        PREFETCH(uvptr + uvstride);

        func(uvptr, (GLubyte*) it->uv);
        uvptr += uvstride;
        ++it;
    }
}

static void _readSTData(const GLuint first, const GLuint count, Vertex* it) {
    const ReadAttributeFunc func = ATTRIB_LIST.st_func;
    const GLsizei ststride = ATTRIB_LIST.st.stride;
    const GLubyte* stptr = ((GLubyte*) ATTRIB_LIST.st.ptr + (first * ststride));

    float temp[2];

    ITERATE(count) {
        PREFETCH(stptr + ststride);
        func(stptr, (GLubyte*) temp);
        stptr += ststride;

        it->st[0] = _glPackHalfFloat(temp[0]);
        it->st[1] = _glPackHalfFloat(temp[1]);

        ++it;
    }
}

static void _readNormalData(const GLuint first, const GLuint count, Vertex* it) {
    const ReadAttributeFunc func = ATTRIB_LIST.normal_func;
    const GLsizei nstride = ATTRIB_LIST.normal.stride;
    const GLubyte* nptr = ((GLubyte*) ATTRIB_LIST.normal.ptr + (first * nstride));

    GLfloat n[3];

    ITERATE(count) {
        func(nptr, (GLubyte*) n);
        nptr += nstride;

        if(_glIsNormalizeEnabled()) {
            float temp = n[0] * n[0] + n[1] * n[1] + n[2] * n[2];

            float ilength = MATH_fsrra(temp);
            n[0] *= ilength;
            n[1] *= ilength;
            n[2] *= ilength;
        }

        it->nxyz = _glPackNormal(n);
        ++it;
    }
}

static void _readDiffuseData(const GLuint first, const GLuint count, Vertex* it) {
    const ReadAttributeFunc func = ATTRIB_LIST.colour_func;
    const GLuint cstride = ATTRIB_LIST.colour.stride;
    const GLubyte* cptr = ((GLubyte*) ATTRIB_LIST.colour.ptr) + (first * cstride);

    ITERATE(count) {
        PREFETCH(cptr + cstride);
        func(cptr, (GLubyte*) it->argb);
        cptr += cstride;
        ++it;
    }
}

static void generateElements(
        SubmissionTarget* target, const GLsizei first, const GLuint count,
        const GLubyte* indices, const GLenum type) {

    const GLsizei istride = index_size(type);
    const IndexParseFunc IndexFunc = _calcParseIndexFunc(type);

    GLubyte* xyz;
    GLubyte* uv;
    GLubyte* bgra;
    GLubyte* st;
    GLubyte* nxyz;

    Vertex* output = _glSubmissionTargetStart(target);

    uint32_t i = first;
    uint32_t idx = 0;

    const ReadAttributeFunc pos_func = ATTRIB_LIST.vertex_func;
    const GLsizei vstride = ATTRIB_LIST.vertex.stride;

    const ReadAttributeFunc uv_func = ATTRIB_LIST.uv_func;
    const GLuint uvstride = ATTRIB_LIST.uv.stride;

    const ReadAttributeFunc st_func = ATTRIB_LIST.st_func;
    const GLuint ststride = ATTRIB_LIST.st.stride;

    const ReadAttributeFunc diffuse_func = ATTRIB_LIST.colour_func;
    const GLuint dstride = ATTRIB_LIST.colour.stride;

    const ReadAttributeFunc normal_func = ATTRIB_LIST.normal_func;
    const GLuint nstride = ATTRIB_LIST.normal.stride;

    float temp[3];

    for(; i < first + count; ++i) {
        idx = IndexFunc(indices + (i * istride));

        xyz = (GLubyte*) ATTRIB_LIST.vertex.ptr + (idx * vstride);
        uv = (GLubyte*) ATTRIB_LIST.uv.ptr + (idx * uvstride);
        bgra = (GLubyte*) ATTRIB_LIST.colour.ptr + (idx * dstride);
        st = (GLubyte*) ATTRIB_LIST.st.ptr + (idx * ststride);
        nxyz = (GLubyte*) ATTRIB_LIST.normal.ptr + (idx * nstride);

        pos_func(xyz, (GLubyte*) output);
        uv_func(uv, (GLubyte*) output->uv);
        diffuse_func(bgra, (GLubyte*) output->argb);
        st_func(st, (GLubyte*) temp);

        output->st[0] = _glPackHalfFloat(temp[0]);
        output->st[1] = _glPackHalfFloat(temp[1]);

        normal_func(nxyz, (GLubyte*) temp);
        output->nxyz = _glPackNormal(temp);

        output->flags = GPU_CMD_VERTEX;
        ++output;
    }
}

typedef struct {
    float x, y, z;
} Float3;

typedef struct {
    float u, v;
} Float2;

typedef struct {
    float a, r, g, b;
} Float4;

static const Float3 F3Z = {0.0f, 0.0f, 1.0f};
static const Float2 F2ZERO = {0.0f, 0.0f};
static const Float4 F4ZERO = {0.0f, 0.0f, 0.0f, 0.0f};

#ifdef GLDC_BRUSH_TRIAL
#define BRUSH_END_INDEX (UINT32_C(1) << 31)
#define INDEXED_TRIANGLE_CHUNK 510
extern int dc_bOptReuseIndexedDefaults;
#endif

GL_FORCE_INLINE void generateElementsFastPath(
        SubmissionTarget* target, const GLsizei first, const GLuint count,
        const GLubyte* indices, const GLenum type, GLboolean marked_ends) {

    Vertex* start = _glSubmissionTargetStart(target);

    const GLuint vstride = ATTRIB_LIST.vertex.stride;
    const GLuint uvstride = ATTRIB_LIST.uv.stride;
    const GLuint ststride = ATTRIB_LIST.st.stride;
    const GLuint dstride = ATTRIB_LIST.colour.stride;
    const GLuint nstride = ATTRIB_LIST.normal.stride;

    const GLsizei istride = index_size(type);
    const IndexParseFunc IndexFunc = _calcParseIndexFunc(type);

    /* Copy the pos, uv and color directly in one go */
    const GLubyte* pos = (ATTRIB_LIST.enabled & VERTEX_ENABLED_FLAG) ? ATTRIB_LIST.vertex.ptr : NULL;
    const GLubyte* uv  = (ATTRIB_LIST.enabled & UV_ENABLED_FLAG) ? ATTRIB_LIST.uv.ptr : NULL;
    const GLubyte* col = (ATTRIB_LIST.enabled & COLOR_ENABLED_FLAG) ? ATTRIB_LIST.colour.ptr : NULL;
    const GLubyte* st  = (ATTRIB_LIST.enabled & ST_ENABLED_FLAG) ? ATTRIB_LIST.st.ptr : NULL;
    const GLubyte* n   = (ATTRIB_LIST.enabled & NORMAL_ENABLED_FLAG) ? ATTRIB_LIST.normal.ptr : NULL;
    const GLboolean colour_is_ubyte = (ATTRIB_LIST.colour.type == GL_UNSIGNED_BYTE);

    Vertex* it = start;

    if(!pos) {
        return;
    }

#ifdef GLDC_BRUSH_TRIAL
    /* Current attributes cannot change during this submission. Pack them
       once using the original converters when the arrays are disabled. */
    const GLboolean packedDefaultST = dc_bOptReuseIndexedDefaults && !st;
    const GLboolean packedDefaultNormal = dc_bOptReuseIndexedDefaults && !n;
    half_float_t defaultS = 0, defaultT = 0;
    uint32_t defaultNormal = 0;
    if(packedDefaultST) {
        const float* coord = _glCurrentTexCoord0();
        defaultS = _glPackHalfFloat(coord[0]);
        defaultT = _glPackHalfFloat(coord[1]);
    }
    if(packedDefaultNormal) defaultNormal = _glPackNormal(_glCurrentNormal());
#endif

    for(GLuint i = first; i < first + count; ++i) {
        GLuint idx = IndexFunc(indices + (i * istride));

        it->flags = GPU_CMD_VERTEX;
#ifdef GLDC_BRUSH_TRIAL
        if(marked_ends && (idx & BRUSH_END_INDEX)) {
            idx &= ~BRUSH_END_INDEX;
            it->flags = GPU_CMD_VERTEX_EOL;
        }
#endif

        pos = (GLubyte*) ATTRIB_LIST.vertex.ptr + (idx * vstride);
        TransformVertex(((float*) pos)[0], ((float*) pos)[1], ((float*) pos)[2], 1.0f, it->xyz, &it->w);

        if(uv) {
            uv = (GLubyte*) ATTRIB_LIST.uv.ptr + (idx * uvstride);
            MEMCPY4(it->uv, uv, sizeof(float) * 2);
        } else {
            float* uv = _glCurrentTexCoord0();
            it->uv[0] = uv[0];
            it->uv[1] = uv[1];
        }

        if(col && colour_is_ubyte) {
            /* Serious Sam Dreamcast port: 4 x unsigned byte colours */
            col = (GLubyte*) ATTRIB_LIST.colour.ptr + (idx * dstride);
            it->argb[R8IDX] = ((float) col[0]) * (1.0f / 255.0f);
            it->argb[G8IDX] = ((float) col[1]) * (1.0f / 255.0f);
            it->argb[B8IDX] = ((float) col[2]) * (1.0f / 255.0f);
            it->argb[A8IDX] = ((float) col[3]) * (1.0f / 255.0f);
        } else if(col) {
            col = (GLubyte*) ATTRIB_LIST.colour.ptr + (idx * dstride);
            it->argb[R8IDX] = ((float*) col)[0];
            it->argb[G8IDX] = ((float*) col)[1];
            it->argb[B8IDX] = ((float*) col)[2];
            it->argb[A8IDX] = ((float*) col)[3];
        } else {
            const float* color = _glCurrentColor();
            it->argb[A8IDX] = color[A8IDX];
            it->argb[R8IDX] = color[R8IDX];
            it->argb[G8IDX] = color[G8IDX];
            it->argb[B8IDX] = color[B8IDX];
        }

        if(st) {
            st = (GLubyte*) ATTRIB_LIST.st.ptr + (idx * ststride);
            it->st[0] = _glPackHalfFloat(((float*)st)[0]);
            it->st[1] = _glPackHalfFloat(((float*)st)[1]);
#ifdef GLDC_BRUSH_TRIAL
        } else if(packedDefaultST) {
            it->st[0] = defaultS;
            it->st[1] = defaultT;
#endif
        } else {
            float* ST_COORD = _glCurrentTexCoord0();
            it->st[0] = _glPackHalfFloat(ST_COORD[0]);
            it->st[1] = _glPackHalfFloat(ST_COORD[1]);
        }

        if(n) {
            n = (GLubyte*) ATTRIB_LIST.normal.ptr + (idx * nstride);
            it->nxyz = _glPackNormal((float*) n);
#ifdef GLDC_BRUSH_TRIAL
        } else if(packedDefaultNormal) {
            it->nxyz = defaultNormal;
#endif
        } else {
            float* nxyz = _glCurrentNormal();
            it->nxyz = _glPackNormal(nxyz);
        }

        it++;
    }
}

#define likely(x)      __builtin_expect(!!(x), 1)

#define POLYMODE ALL
#define PROCESS_VERTEX_FLAGS(it, i) { \
    (it)->flags = GPU_CMD_VERTEX; \
}

#include "draw_fastpath.inc"
#undef PROCESS_VERTEX_FLAGS
#undef POLYMODE

#define POLYMODE QUADS
#define PROCESS_VERTEX_FLAGS(it, i) { \
    it->flags = GPU_CMD_VERTEX; \
    if(((i + 1) % 4) == 0) { \
        Vertex t = *it; \
        *it = *(it - 1); \
        *(it - 1) = t; \
        it->flags = GPU_CMD_VERTEX_EOL; \
    } \
}

#include "draw_fastpath.inc"
#undef PROCESS_VERTEX_FLAGS
#undef POLYMODE

#define POLYMODE TRIS
#define PROCESS_VERTEX_FLAGS(it, i) { \
    it->flags = ((i + 1) % 3 == 0) ? GPU_CMD_VERTEX_EOL : GPU_CMD_VERTEX; \
}
#include "draw_fastpath.inc"
#undef PROCESS_VERTEX_FLAGS
#undef POLYMODE

static void generateArrays(SubmissionTarget* target, const GLsizei first, const GLuint count) {
    Vertex* start = _glSubmissionTargetStart(target);

    _readPositionData(first, count, start);
    _readDiffuseData(first, count, start);
    _readUVData(first, count, start);
    _readNormalData(first, count, start);
    _readSTData(first, count, start);
}

static void generate(SubmissionTarget* target, const GLenum mode, const GLsizei first, const GLuint count,
        const GLubyte* indices, const GLenum type) {
    /* Read from the client buffers and generate an array of ClipVertices */
    TRACE();

    if(ATTRIB_LIST.fast_path) {
        if(indices) {
            generateElementsFastPath(target, first, count, indices, type, GL_FALSE);
        } else {
            switch(mode) {
                case GL_QUADS:
                    generateArraysFastPath_QUADS(target, first, count);
                    return;  // Don't need to do any more processing
                case GL_TRIANGLES:
                    if(_glGetPolygonMode() == GL_FILL) {
                        generateArraysFastPath_TRIS(target, first, count);
                        return; // Don't need to do any more processing
                    }
                    generateArraysFastPath_ALL(target, first, count);
                    break;
                default:
                    generateArraysFastPath_ALL(target, first, count);
            }
        }
    } else {
        if(indices) {
            generateElements(target, first, count, indices, type);
        } else {
            generateArrays(target, first, count);
        }
    }

    Vertex* it = _glSubmissionTargetStart(target);
    // Drawing arrays
    switch(mode) {
    case GL_TRIANGLES:
        GLenum polygon_mode = _glGetPolygonMode();
        if(polygon_mode == GL_POINT) {
            genPoints(it, count);
        } else if(polygon_mode == GL_LINE) {
            Vertex* src = it + count - 1;
            Vertex* dst = it + target->count - 1;
            GLuint remaining_count = count;
            while(remaining_count) {
                dst = draw_line(dst, src, src - 2);
                dst = draw_line(dst, src, src - 1);
                dst = draw_line(dst, src - 1, src - 2);
                src -= 3;
                remaining_count -= 3;
            }
        } else {
            genTriangles(it, count);
        }
        break;
    case GL_QUADS:
        genQuads(it, count);
        break;
    case GL_TRIANGLE_STRIP:
        genTriangleStrip(it, count);
        break;

    case GL_QUAD_STRIP:
        genQuadStrip(it, count);
        break;
    case GL_TRIANGLE_FAN:
        genTriangleFan(it, count);
        break;

    case GL_POINTS:
        genPoints(it, count);
        break;
    case GL_LINES:
        genLines(it, count);
        break;
    case GL_LINE_STRIP:
        genLineStrip(it, count);
        break;
    case GL_LINE_LOOP:
        genLineLoop(it, count);
        break;
    default:
        gl_assert(0 && "Not Implemented");
    }
}

GL_FORCE_INLINE int _calc_pvr_face_culling() {
    if(!_glIsCullingEnabled()) {
        return GPU_CULLING_SMALL;
    } else {
        if(_glGetCullFace() == GL_BACK) {
            return (_glGetFrontFace() == GL_CW) ? GPU_CULLING_CCW : GPU_CULLING_CW;
        } else {
            return (_glGetFrontFace() == GL_CCW) ? GPU_CULLING_CCW : GPU_CULLING_CW;
        }
    }
}

GL_FORCE_INLINE int _calc_pvr_depth_test() {
    if(!_glIsDepthTestEnabled()) {
        return GPU_DEPTHCMP_ALWAYS;
    }

    switch(_glGetDepthFunc()) {
        case GL_NEVER:
            return GPU_DEPTHCMP_NEVER;
        case GL_LESS:
            return GPU_DEPTHCMP_GREATER;
        case GL_EQUAL:
            return GPU_DEPTHCMP_EQUAL;
        case GL_LEQUAL:
            return GPU_DEPTHCMP_GEQUAL;
        case GL_GREATER:
            return GPU_DEPTHCMP_LESS;
        case GL_NOTEQUAL:
            return GPU_DEPTHCMP_NOTEQUAL;
        case GL_GEQUAL:
            return GPU_DEPTHCMP_LEQUAL;
        break;
        case GL_ALWAYS:
        default:
            return GPU_DEPTHCMP_ALWAYS;
    }
}

GL_FORCE_INLINE void apply_poly_header(PolyHeader* header, GLboolean multiTextureHeader, PolyList* activePolyList, GLshort textureUnit) {
    TRACE();

    // Compile the header
    PolyContext ctx;
    memset(&ctx, 0, sizeof(PolyContext));

    ctx.list_type = activePolyList->list_type;
#ifdef GLDC_COMPACT_VERTICES
    ctx.fmt.color = GPU_CLRFMT_ARGBPACKED;   /* 32-byte packed-colour vertices */
#else
    ctx.fmt.color = GPU_CLRFMT_4FLOATS;
#endif
    ctx.fmt.uv = GPU_UVFMT_32BIT;
    ctx.gen.color_clamp = GPU_CLRCLAMP_ENABLE;

    ctx.gen.culling = _calc_pvr_face_culling();
    ctx.depth.comparison = _calc_pvr_depth_test();
    ctx.depth.write = _glIsDepthWriteEnabled() ? GPU_DEPTHWRITE_ENABLE : GPU_DEPTHWRITE_DISABLE;

    ctx.gen.shading = (_glGetShadeModel() == GL_SMOOTH) ? GPU_SHADE_GOURAUD : GPU_SHADE_FLAT;

    if(_glIsScissorTestEnabled()) {
        ctx.gen.clip_mode = GPU_USERCLIP_INSIDE;
    } else {
        ctx.gen.clip_mode = GPU_USERCLIP_DISABLE;
    }

    if(_glIsFogEnabled()) {
        ctx.gen.fog_type = GPU_FOG_TABLE;
    } else {
        ctx.gen.fog_type = GPU_FOG_DISABLE;
    }

    if(_glIsBlendingEnabled() || _glIsAlphaTestEnabled()) {
        ctx.gen.alpha = GPU_ALPHA_ENABLE;
    } else {
        ctx.gen.alpha = GPU_ALPHA_DISABLE;
    }

    if(ctx.list_type == GPU_LIST_OP_POLY) {
        /* Opaque polys are always one/zero */
        ctx.blend.src = GPU_BLEND_ONE;
        ctx.blend.dst = GPU_BLEND_ZERO;
    } else if(ctx.list_type == GPU_LIST_PT_POLY) {
        /* Punch-through polys require fixed blending and depth modes */
        ctx.blend.src = GPU_BLEND_SRCALPHA;
        ctx.blend.dst = GPU_BLEND_INVSRCALPHA;
        ctx.depth.comparison = GPU_DEPTHCMP_LEQUAL;
    } else {
        ctx.blend.src = _glGetGpuBlendSrcFactor();
        ctx.blend.dst = _glGetGpuBlendDstFactor();

        if(ctx.list_type == GPU_LIST_TR_POLY && AUTOSORT_ENABLED) {
            /* Autosort mode requires this mode for transparent polys */
            ctx.depth.comparison = GPU_DEPTHCMP_GEQUAL;
        }
    }

    _glUpdatePVRTextureContext(&ctx, textureUnit);

    if(multiTextureHeader) {
        gl_assert(ctx.list_type == GPU_LIST_TR_POLY);

        ctx.gen.alpha = GPU_ALPHA_ENABLE;
        ctx.txr.alpha = GPU_TXRALPHA_ENABLE;
        ctx.blend.src = GPU_BLEND_ZERO;
        ctx.blend.dst = GPU_BLEND_DESTCOLOR;
        ctx.depth.comparison = GPU_DEPTHCMP_EQUAL;
    }

    CompilePolyHeader(header, &ctx);

    /* Force bits 18 and 19 on to switch to 6 triangle strips */
    header->cmd |= 0xC0000;

    /* Post-process the vertex list */
    /*
     * This is currently unnecessary. aligned_vector memsets the allocated objects
     * to zero, and we don't touch oargb, also, we don't *enable* oargb yet in the
     * pvr header so it should be ignored anyway. If this ever becomes a problem,
     * uncomment this.
    ClipVertex* vout = output;
    const ClipVertex* end = output + count;
    while(vout < end) {
        vout->oargb = 0;
    }
    */
}

GL_FORCE_INLINE void apply_texture_uv_transform(SubmissionTarget* target) {
    TextureObject* texture = _glGetTexture0();

    if(!texture) {
        return;
    }

    const GLboolean needsScale = texture->isStrided || texture->isRTT;
    const GLushort physicalWidth =
        texture->pvrWidth ? texture->pvrWidth :
        (texture->isRTT && texture->rttWidth ? texture->rttWidth : texture->width);
    const GLushort physicalHeight =
        texture->pvrHeight ? texture->pvrHeight :
        (texture->isRTT && texture->rttHeight ? texture->rttHeight : texture->height);

    if(!needsScale || !physicalWidth || !physicalHeight) {
        return;
    }

    const float uScale = (float) texture->logicalWidth / (float) physicalWidth;
    const float vScale = (float) texture->logicalHeight / (float) physicalHeight;
    Vertex* it = _glSubmissionTargetStart(target);
    Vertex* end = _glSubmissionTargetEnd(target);

    while(it < end) {
        it->uv[0] *= uScale;
        if(texture->isRTT) {
            /*
             * PVR RTT row zero is the top rendered row and the PVR sampler's
             * V=0 addresses that row. OpenGL framebuffer textures instead
             * define V=0 at the framebuffer bottom. Flip inside the logical
             * image while retaining its position in a taller POT backing.
             */
            it->uv[1] = vScale - (it->uv[1] * vScale);
        } else {
            it->uv[1] *= vScale;
        }
        ++it;
    }
}

#define DEBUG_CLIPPING 0

typedef struct {
    float x0;
    float y0;
    float x1;
    float y1;
} ScreenRect;

GL_FORCE_INLINE float scissor_plane_distance(const Vertex* v, int plane, const ScreenRect* r) {
    switch(plane) {
        case 0: return v->xyz[0] - (r->x0 * v->w);
        case 1: return (r->x1 * v->w) - v->xyz[0];
        case 2: return v->xyz[1] - (r->y0 * v->w);
        default: return (r->y1 * v->w) - v->xyz[1];
    }
}

GL_FORCE_INLINE void lerp_vertex(Vertex* out, const Vertex* a, const Vertex* b, float t) {
    out->flags = GPU_CMD_VERTEX;
    for(int i = 0; i < 3; ++i) {
        out->xyz[i] = a->xyz[i] + ((b->xyz[i] - a->xyz[i]) * t);
    }
    for(int i = 0; i < 2; ++i) {
        out->uv[i] = a->uv[i] + ((b->uv[i] - a->uv[i]) * t);
    }
    out->w = a->w + ((b->w - a->w) * t);
    for(int i = 0; i < 4; ++i) {
        out->argb[i] = a->argb[i] + ((b->argb[i] - a->argb[i]) * t);
    }
    out->nxyz = a->nxyz;
    out->st[0] = a->st[0];
    out->st[1] = a->st[1];
    for(int i = 0; i < 3; ++i) {
        out->offset_rgb[i] = a->offset_rgb[i] + ((b->offset_rgb[i] - a->offset_rgb[i]) * t);
    }
}

static int clip_polygon_to_scissor(const Vertex* in, int in_count, Vertex* out, const ScreenRect* r) {
    Vertex buf_a[8];
    Vertex buf_b[8];
    Vertex* src = buf_a;
    Vertex* dst = buf_b;
    int count = in_count;

    for(int i = 0; i < in_count; ++i) {
        src[i] = in[i];
        src[i].flags = GPU_CMD_VERTEX;
    }

    for(int plane = 0; plane < 4; ++plane) {
        int out_count = 0;

        for(int i = 0; i < count; ++i) {
            const Vertex* cur = &src[i];
            const Vertex* next = &src[(i + 1) % count];
            float dc = scissor_plane_distance(cur, plane, r);
            float dn = scissor_plane_distance(next, plane, r);
            GLboolean cur_in = dc >= 0.0f;
            GLboolean next_in = dn >= 0.0f;

            if(cur_in && next_in) {
                dst[out_count++] = *next;
            } else if(cur_in && !next_in) {
                float t = dc / (dc - dn);
                lerp_vertex(&dst[out_count++], cur, next, t);
            } else if(!cur_in && next_in) {
                float t = dc / (dc - dn);
                lerp_vertex(&dst[out_count++], cur, next, t);
                dst[out_count++] = *next;
            }
        }

        if(out_count == 0) {
            return 0;
        }

        Vertex* tmp = src;
        src = dst;
        dst = tmp;
        count = out_count;
    }

    for(int i = 0; i < count; ++i) {
        out[i] = src[i];
        out[i].flags = GPU_CMD_VERTEX;
    }

    return count;
}

GL_FORCE_INLINE Vertex* emit_clipped_triangle(Vertex* dst, const Vertex* a, const Vertex* b,
                                                     const Vertex* c, const ScreenRect* r) {
    Vertex in[3] = {*a, *b, *c};
    Vertex clipped[8];
    int count = clip_polygon_to_scissor(in, 3, clipped, r);

    for(int i = 1; i < count - 1; ++i) {
        *dst++ = clipped[0];
        *dst++ = clipped[i];
        *dst = clipped[i + 1];
        (dst++)->flags = GPU_CMD_VERTEX_EOL;
    }

    return dst;
}

GL_FORCE_INLINE void trim_submission(SubmissionTarget* target) {
    const uint32_t size = target->start_offset + target->count;
#if defined(GLDC_COMPACT_VERTICES)
    aligned_vector_resize(&DRAW_SCRATCH, size);
#elif defined(GLDC_SEGMENTED_LISTS)
    target->block->size = size;
#else
    aligned_vector_resize(&target->output->vector, size);
#endif
}

static void apply_exact_scissor_clip(SubmissionTarget* target, GLenum mode, GLuint input_count,
                                     GLuint input_offset) {
    if(!_glIsScissorTestEnabled() || _glGetPolygonMode() != GL_FILL) {
        return;
    }

    if(mode != GL_TRIANGLES && mode != GL_QUADS) {
        return;
    }

    GLint sx, sy;
    GLsizei sw, sh;
    _glGetScissor(&sx, &sy, &sw, &sh);

    GLsizei target_width, target_height;
    _glGetFramebufferRenderSize(&target_width, &target_height);

    ScreenRect r;
    r.x0 = (float) CLAMP(sx, 0, target_width);
    r.x1 = (float) CLAMP(sx + sw, 0, target_width);
    r.y0 = (float) CLAMP(target_height - sy - sh, 0, target_height);
    r.y1 = (float) CLAMP(target_height - sy, 0, target_height);

    Vertex* input = _glSubmissionTargetStart(target);
    target->start_offset -= input_offset;
    if(r.x1 <= r.x0 || r.y1 <= r.y0) {
        target->count = 0;
        trim_submission(target);
        return;
    }

    Vertex* base = _glSubmissionTargetStart(target);
    Vertex* dst = base;

    if(mode == GL_TRIANGLES) {
        for(GLuint i = 0; i < input_count; i += 3) {
            Vertex tri[3] = {input[i], input[i + 1], input[i + 2]};
            dst = emit_clipped_triangle(dst, &tri[0], &tri[1], &tri[2], &r);
        }
    } else {
        for(GLuint i = 0; i < input_count; i += 4) {
            Vertex q[4] = {input[i], input[i + 1], input[i + 2], input[i + 3]};
            dst = emit_clipped_triangle(dst, &q[0], &q[1], &q[2], &r);
            dst = emit_clipped_triangle(dst, &q[2], &q[1], &q[3], &r);
        }
    }

    target->count = (GLuint)(dst - base);
    trim_submission(target);
}


static SubmissionTarget SUBMISSION_TARGET;


void _glInitSubmissionTarget() {
    SubmissionTarget* target = &SUBMISSION_TARGET;

    target->count = 0;
    target->output = NULL;
    target->header_offset = target->start_offset = 0;
}

GL_FORCE_INLINE GLuint calcFinalVertices(GLenum mode, GLuint count) {
    switch (mode) {
        case GL_POINTS:
            return POINTS_COUNT(count);
        case GL_LINE_LOOP:
            return LINE_LOOP_COUNT(count);
        case GL_LINE_STRIP:
            return LINE_STRIP_COUNT(count);
        case GL_LINES:
            return LINES_COUNT(count);
        case GL_TRIANGLES:
            GLenum polygon_mode = _glGetPolygonMode();
            if(polygon_mode == GL_POINT) {
                return POINTS_COUNT(count);
            } else if(polygon_mode == GL_LINE) {
                return LINES_COUNT(count * 2);
            }
            return count;
        case GL_TRIANGLE_FAN:
            return TRIFAN_COUNT(count);
        case GL_QUAD_STRIP:
            return QUADSTRIP_COUNT(count);
    }
    return count;
}

GL_FORCE_INLINE GLuint calcScissorCapacity(GLenum mode, GLuint count, GLuint final_count) {
    if(!_glIsScissorTestEnabled() || _glGetPolygonMode() != GL_FILL) {
        return final_count;
    }

    switch(mode) {
        case GL_TRIANGLES:
            return count * 5;
        case GL_QUADS:
            return count * 8;
        default:
            return final_count;
    }
}

#ifdef GLDC_COMPACT_VERTICES
GL_FORCE_INLINE uint32_t packColour(const float* argb) {
    /* argb[] is A, R, G, B in 0..1 (A8IDX..B8IDX); clamp like the PowerVR's
       colour clamp would */
    uint32_t c = 0;
    for(int i = 0; i < 4; ++i) {
        float f = argb[i];
        f = (f < 0.0f) ? 0.0f : (f > 1.0f) ? 1.0f : f;
        c = (c << 8) | (uint32_t)(f * 255.0f + 0.5f);
    }
    return c;
}

/* Copy the draw from DRAW_SCRATCH into its list as 32-byte records. */
#ifdef _arch_dreamcast
void _glStreamOpaqueIfReady(PolyList* list);
#endif

#ifdef GLDC_BRUSH_TRIAL
extern int dc_bOptBrushStrips;
int dbgio_printf(const char *fmt, ...);

static GLboolean BRUSH_BATCH, DIRECT_BRUSH_BATCH;
static struct {
    unsigned draws, records, clipped_blocks;
} DIRECT_BRUSH_COUNTS;

enum { DIRECT_BRUSH_VERTICES = 32 };
typedef struct {
    PolyListBlock block;
    ListVertex records[DIRECT_BRUSH_VERTICES + 1];
} DirectBrushBuffer;
_Static_assert(offsetof(DirectBrushBuffer, records) == offsetof(PolyListBlock, vertices),
               "Direct brush vertex alignment differs from the list block");

static struct {
    unsigned input, records, pairs, near_pairs, scissored;
} BRUSH_COUNTS;

void glKosSetBrushBatch(GLboolean active, GLboolean direct) {
    BRUSH_BATCH = active;
    DIRECT_BRUSH_BATCH = direct;
}

void glKosReportBrushBatches(unsigned frames) {
    dbgio_printf("SSDC: brush batches: %u frames, %u input indices, %u list records, "
                 "%u strip pairs, %u near-plane pairs kept, %u scissored indices\n",
                 frames, BRUSH_COUNTS.input, BRUSH_COUNTS.records, BRUSH_COUNTS.pairs,
                 BRUSH_COUNTS.near_pairs, BRUSH_COUNTS.scissored);
    memset(&BRUSH_COUNTS, 0, sizeof(BRUSH_COUNTS));
    if(DIRECT_BRUSH_COUNTS.draws) {
        dbgio_printf("SSDC: direct brush: %u draws, %u records, %u clipper blocks, %u B vertex scratch\n",
                     DIRECT_BRUSH_COUNTS.draws, DIRECT_BRUSH_COUNTS.records,
                     DIRECT_BRUSH_COUNTS.clipped_blocks, (unsigned)sizeof(DirectBrushBuffer));
        memset(&DIRECT_BRUSH_COUNTS, 0, sizeof(DIRECT_BRUSH_COUNTS));
    }
}

static GLboolean brushPairIndices(const GLuint *tris, GLuint *strip) {
    for(unsigned i = 0; i < 3; ++i) {
        const GLuint a = tris[i], b = tris[(i + 1) % 3], p = tris[(i + 2) % 3];
        if(a == b || a == p || b == p) return GL_FALSE;
        for(unsigned j = 0; j < 3; ++j) {
            const GLuint d = tris[3 + (j + 2) % 3];
            if(tris[3 + j] != b || tris[3 + (j + 1) % 3] != a ||
               d == a || d == b || d == p) continue;
            /* PVR strip triangles (p,a,b) and (b,a,d) preserve both
               original windings and the order of the source triangles. */
            strip[0] = p; strip[1] = a; strip[2] = b; strip[3] = d;
            return GL_TRUE;
        }
    }
    return GL_FALSE;
}

enum {
    DIRECT_BRUSH_ALL_BEHIND = 0,
    DIRECT_BRUSH_CLIP = 1,
    DIRECT_BRUSH_ALL_IN_FRONT = 2
};

static unsigned directBrushVertices(ListVertex* vertices, const GLuint* indices, unsigned count) {
    bool all_in_front = true;
    bool any_in_front = false;
    const GLubyte* const v_ptr = (const GLubyte*)ATTRIB_LIST.vertex.ptr;
    const GLsizei v_stride = ATTRIB_LIST.vertex.stride;
    const GLubyte* const uv_ptr = (const GLubyte*)ATTRIB_LIST.uv.ptr;
    const GLsizei uv_stride = ATTRIB_LIST.uv.stride;
    const GLubyte* const c_ptr = (const GLubyte*)ATTRIB_LIST.colour.ptr;
    const GLsizei c_stride = ATTRIB_LIST.colour.stride;

    for(unsigned i = 0; i < count; ++i) {
        const GLuint index = indices[i];
        const float* pos = (const float*)(v_ptr + index * v_stride);
        const float* uv = (const float*)(uv_ptr + index * uv_stride);
        const GLubyte* rgba = c_ptr + index * c_stride;
        ListVertex* vertex = &vertices[i];

        TransformVertex(pos[0], pos[1], pos[2], 1.0f, vertex->xyz, &vertex->w);
        const bool in_front = (vertex->xyz[2] >= -vertex->w);
        all_in_front &= in_front;
        any_in_front |= in_front;
        vertex->uv[0] = uv[0];
        vertex->uv[1] = uv[1];
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
        if((((uintptr_t)rgba) & 3u) == 0u) {
            uint32_t c;
            memcpy(&c, rgba, sizeof(c));
            vertex->argb = (c & 0xFF00FF00u) |
                           ((c & 0x00FF0000u) >> 16) |
                           ((c & 0x000000FFu) << 16);
        } else
#endif
        {
            vertex->argb = ((uint32_t)rgba[3] << 24) | ((uint32_t)rgba[0] << 16) |
                           ((uint32_t)rgba[1] << 8) | (uint32_t)rgba[2];
        }
        vertex->flags = (i + 1 == count) ? GPU_CMD_VERTEX_EOL : GPU_CMD_VERTEX;
    }
    if(all_in_front) return DIRECT_BRUSH_ALL_IN_FRONT;
    return any_in_front ? DIRECT_BRUSH_CLIP : DIRECT_BRUSH_ALL_BEHIND;
}

static void submitDirectBrushBlock(DirectBrushBuffer* buffer, bool header, bool clip) {
    BRUSH_COUNTS.records += buffer->block.size;
    DIRECT_BRUSH_COUNTS.records += buffer->block.size;
    DIRECT_BRUSH_COUNTS.clipped_blocks += clip;
    SceneListSubmitDirectBrush(&buffer->block, header, clip);
}

static bool submitDirectBrush(PolyList* list, const GLuint* indices, GLuint count) {
    bool header;
    if(!_glBeginDirectOpaque(&header)) return false;

    DirectBrushBuffer buffer;
    buffer.block.next = NULL;
    header |= _glGPUStateIsDirty();
    buffer.block.size = header;
    if(header) {
        PolyHeader poly;
        apply_poly_header(&poly, GL_FALSE, list, 0);
        memcpy(buffer.records, &poly, sizeof(ListVertex));
    }

    _glTnlLoadMatrix();
    bool clip = false;
    for(GLuint i = 0; i < count;) {
        // Leave space for two ordinary triangles if their strip crosses Z.
        if(buffer.block.size + 6 > DIRECT_BRUSH_VERTICES) {
            if(buffer.block.size > (unsigned)header) {
                submitDirectBrushBlock(&buffer, header, clip);
                if(header) _glGPUStateMarkClean();
                buffer.block.size = 0;
                clip = header = false;
            }
        }

        ListVertex* out = buffer.records + buffer.block.size;
        GLuint strip[4];
        if(i + 6 <= count && brushPairIndices(indices + i, strip)) {
            const unsigned vis = directBrushVertices(out, strip, 4);
            if(vis == DIRECT_BRUSH_ALL_IN_FRONT) {
                buffer.block.size += 4;
                BRUSH_COUNTS.pairs++;
            } else if(vis == DIRECT_BRUSH_CLIP) {
                /* Reuse the 4 already-transformed strip vertices {p, a, b, d}
                   as the two original-winding triangles (p, a, b) and (b, a, d),
                   avoiding 6 redundant TransformVertex calls. */
                ListVertex vp = out[0], va = out[1], vb = out[2], vd = out[3];
                if(!clip && buffer.block.size > (unsigned)header) {
                    /* Flush accumulated unclipped vertices on the fast path
                       before submitting near-clipped triangles. */
                    submitDirectBrushBlock(&buffer, header, false);
                    if(header) _glGPUStateMarkClean();
                    buffer.block.size = 0;
                    header = false;
                    out = buffer.records;
                }
                const bool p_in = (vp.xyz[2] >= -vp.w);
                const bool a_in = (va.xyz[2] >= -va.w);
                const bool b_in = (vb.xyz[2] >= -vb.w);
                const bool d_in = (vd.xyz[2] >= -vd.w);
                if(p_in || a_in || b_in) {
                    vp.flags = GPU_CMD_VERTEX;
                    va.flags = GPU_CMD_VERTEX;
                    vb.flags = GPU_CMD_VERTEX_EOL;
                    out[0] = vp;
                    out[1] = va;
                    out[2] = vb;
                    out += 3;
                    buffer.block.size += 3;
                }
                if(b_in || a_in || d_in) {
                    vb.flags = GPU_CMD_VERTEX;
                    va.flags = GPU_CMD_VERTEX;
                    vd.flags = GPU_CMD_VERTEX_EOL;
                    out[0] = vb;
                    out[1] = va;
                    out[2] = vd;
                    buffer.block.size += 3;
                }
                BRUSH_COUNTS.near_pairs++;
                clip = true;
            }
            i += 6;
        } else {
            const unsigned vis = directBrushVertices(out, indices + i, 3);
            if(vis == DIRECT_BRUSH_ALL_IN_FRONT) {
                buffer.block.size += 3;
            } else if(vis == DIRECT_BRUSH_CLIP) {
                if(!clip && buffer.block.size > (unsigned)header) {
                    ListVertex t0 = out[0], t1 = out[1], t2 = out[2];
                    submitDirectBrushBlock(&buffer, header, false);
                    if(header) _glGPUStateMarkClean();
                    buffer.block.size = 0;
                    header = false;
                    buffer.records[0] = t0;
                    buffer.records[1] = t1;
                    buffer.records[2] = t2;
                }
                buffer.block.size += 3;
                clip = true;
            }
            i += 3;
        }
    }
    if(buffer.block.size > (unsigned)header) {
        submitDirectBrushBlock(&buffer, header, clip);
        if(header) _glGPUStateMarkClean();
        header = false;
    } else if(header) {
        /* Every primitive was culled behind the near plane, so the header was
           not emitted; keep GPU state dirty for the next draw. */
        _glGPUStateMarkDirty();
    }
    DIRECT_BRUSH_COUNTS.draws++;
    _glEndDirectOpaque();
    return true;
}

static GLboolean brushPairInFront(const GLuint *strip) {
    for(unsigned i = 0; i < 4; ++i) {
        const float* p = (const float*)(ATTRIB_LIST.vertex.ptr + strip[i] * ATTRIB_LIST.vertex.stride);
        float xyz[3], w;
        TransformVertex(p[0], p[1], p[2], 1.0f, xyz, &w);
        if(xyz[2] < -w) return GL_FALSE;
    }
    return GL_TRUE;
}

static GLboolean generateBrushElements(SubmissionTarget* target, GLuint count,
        const GLubyte* indices, GLenum type) {
    GLuint elements[INDEXED_TRIANGLE_CHUNK];
    const GLsizei stride = index_size(type);
    const IndexParseFunc read_index = _calcParseIndexFunc(type);
    GLuint input = 0, output = 0;

    while(input + 6 <= count) {
        GLuint tris[6], strip[4];
        for(unsigned i = 0; i < 6; ++i) tris[i] = read_index(indices + (input + i) * stride);

        if(brushPairIndices(tris, strip)) {
            if(brushPairInFront(strip)) {
                elements[output++] = strip[0];
                elements[output++] = strip[1];
                elements[output++] = strip[2];
                elements[output++] = strip[3] | BRUSH_END_INDEX;
                BRUSH_COUNTS.pairs++;
                input += 6;
                continue;
            }
            BRUSH_COUNTS.near_pairs++;
            /* Keep both triangles in this pair on the ordinary clip path. */
            elements[output++] = tris[0];
            elements[output++] = tris[1];
            elements[output++] = tris[2] | BRUSH_END_INDEX;
            input += 3;
        }

        elements[output++] = read_index(indices + (input + 0) * stride);
        elements[output++] = read_index(indices + (input + 1) * stride);
        elements[output++] = read_index(indices + (input + 2) * stride) | BRUSH_END_INDEX;
        input += 3;
    }

    if(output == input) return GL_FALSE;
    while(input < count) {
        elements[output++] = read_index(indices + (input + 0) * stride);
        elements[output++] = read_index(indices + (input + 1) * stride);
        elements[output++] = read_index(indices + (input + 2) * stride) | BRUSH_END_INDEX;
        input += 3;
    }

    target->count = output;
    generateElementsFastPath(target, 0, output, (const GLubyte*)elements, GL_UNSIGNED_INT, GL_TRUE);
    return GL_TRUE;
}
#endif

static void packSubmission(SubmissionTarget* target, GLboolean header_required) {
#ifdef GLDC_BRUSH_TRIAL
    if(BRUSH_BATCH) BRUSH_COUNTS.records += target->count + header_required;
#endif
    if(header_required) {
        /* The PowerVR header is the first 32 bytes of PolyHeader. The rest
           (meta) is only read at submission for the texture stride, so the
           stride rides in d3/d4, which a packed-colour header leaves unused
           (always 0xffffffff here); SceneListSubmitBlocks restores them. */
        const PolyHeader* hs = _glSubmissionTargetHeader(target);
        uint32_t words[8];   /* cmd, mode1-3, d1-d4 */
        memcpy(words, hs, sizeof(words));
        words[6] = hs->meta.texture_stride;
        words[7] = hs->meta.texture_is_strided;
        uint32_t count = 1;
        memcpy(polylist_append_chunk(target->output, &count), words, sizeof(words));
    }

    if(!target->count) return;
    const Vertex* src = _glSubmissionTargetStart(target);
    for(uint32_t remaining = target->count; remaining; ) {
        uint32_t count = remaining;
        CompactVertex* dst = polylist_append_chunk(target->output, &count);
        for(uint32_t i = 0; i < count; ++i, ++src, ++dst) {
            dst->flags = src->flags;
            dst->xyz[0] = src->xyz[0];
            dst->xyz[1] = src->xyz[1];
            dst->xyz[2] = src->xyz[2];
            dst->uv[0] = src->uv[0];
            dst->uv[1] = src->uv[1];
            dst->argb = packColour(src->argb);
            dst->w = src->w;
        }
        remaining -= count;
    }
}
#endif

GL_FORCE_INLINE void submitVertices(GLenum mode, GLsizei first, GLuint count, GLenum type, const GLvoid* indices) {
    SubmissionTarget* const target = &SUBMISSION_TARGET;
    TRACE();

    /* Do nothing if vertices aren't enabled */
    if(!(ATTRIB_LIST.enabled & VERTEX_ENABLED_FLAG)) return;
    if(ATTRIB_LIST.dirty) _glUpdateAttributes();

    if(mode == GL_TRIANGLES) {
        count -= (count % 3);
    }
    /* No vertices? Do nothing */
    if(!count) return;

    /* Polygons are treated as triangle fans, the only time this would be a
     * problem is if we supported glPolygonMode(..., GL_LINE) but we don't.
     * We optimise the triangle and quad cases.
     */
    if(mode == GL_POLYGON) {
        switch(count) {
            case 2:
                mode = GL_LINES;
            break;
            case 3:
                mode = GL_TRIANGLES;
            break;
            case 4:
                mode = GL_QUADS;
            break;
            default:
                mode = GL_TRIANGLE_FAN;
        }
    }

    target->output = _glActivePolyList();
    gl_assert(target->output);

#ifdef GLDC_BRUSH_TRIAL
    if(BRUSH_BATCH) {
        BRUSH_COUNTS.input += count;
        if(_glIsScissorTestEnabled()) BRUSH_COUNTS.scissored += count;
    }
#endif

    _glApplyScissor(false);

#ifdef GLDC_BRUSH_TRIAL
    if(DIRECT_BRUSH_BATCH && mode == GL_TRIANGLES && type == GL_UNSIGNED_INT && indices &&
       target->output == _glOpaquePolyList() && ATTRIB_LIST.fast_path &&
       (ATTRIB_LIST.enabled & (COLOR_ENABLED_FLAG | UV_ENABLED_FLAG)) ==
           (COLOR_ENABLED_FLAG | UV_ENABLED_FLAG) &&
       ATTRIB_LIST.colour.type == GL_UNSIGNED_BYTE && _glGetActiveTexture() == 0 &&
       _glGetPolygonMode() == GL_FILL && _glGetShadeModel() == GL_SMOOTH &&
       !_glIsAlphaTestEnabled() && !_glIsBlendingEnabled() && !_glIsLightingEnabled() &&
       !_glIsFogEnabled() && !_glIsScissorTestEnabled() &&
       _glIsTextureMatrixIdentity() && _glIsColorMatrixIdentity()) {
        const TextureObject* texture = _glGetTexture0();
        if((!texture || (!texture->isStrided && !texture->isRTT)) &&
           submitDirectBrush(target->output, indices, count)) return;
    }
#endif

#ifdef GLDC_SEGMENTED_LISTS
    const uint32_t list_size = polylist_size(target->output);
#else
    const uint32_t list_size = aligned_vector_size(&target->output->vector);
#endif
    GLboolean header_required = (list_size == 0) || _glGPUStateIsDirty();

    target->count = calcFinalVertices(mode, count);
    GLuint final_count = target->count;
    GLuint capacity_count = calcScissorCapacity(mode, count, final_count);
    const GLuint reserved = capacity_count + header_required;
    GLuint input_offset = 0;
#if defined(GLDC_COMPACT_VERTICES)
    if(!DRAW_SCRATCH_READY) {
        aligned_vector_init(&DRAW_SCRATCH, sizeof(Vertex));
        DRAW_SCRATCH_READY = GL_TRUE;
    }
    aligned_vector_resize(&DRAW_SCRATCH, 0);
    aligned_vector_extend(&DRAW_SCRATCH, reserved);
    target->block = NULL;
    target->header_offset = 0;
    /* Generate at the end of the reservation so expanded clip output at
       the front cannot overwrite any triangle we have yet to read. */
    input_offset = capacity_count - final_count;
#elif defined(GLDC_SEGMENTED_LISTS)
    target->block = polylist_append(target->output, reserved);
    target->header_offset = target->block->size - reserved;
#else
    target->header_offset = list_size;
    aligned_vector_extend(&target->output->vector, reserved);
#endif
    target->start_offset = target->header_offset + (header_required ? 1 : 0) + input_offset;

    gl_assert(target->start_offset >= target->header_offset);
    gl_assert(target->count);

    target->count = final_count;

    if(header_required) {
        apply_poly_header(_glSubmissionTargetHeader(target), GL_FALSE, target->output, 0);
        _glGPUStateMarkClean();
    }

    _glTnlLoadMatrix();

#ifdef GLDC_BRUSH_TRIAL
    const GLboolean pair_brush = BRUSH_BATCH && dc_bOptBrushStrips &&
        count >= 6 && count <= INDEXED_TRIANGLE_CHUNK &&
        mode == GL_TRIANGLES && indices && ATTRIB_LIST.fast_path &&
        target->output == _glOpaquePolyList() && _glGetPolygonMode() == GL_FILL &&
        _glGetShadeModel() == GL_SMOOTH && !_glIsLightingEnabled() && !_glIsScissorTestEnabled();
    if(!pair_brush || !generateBrushElements(target, count, indices, type))
#endif
        generate(target, mode, first, count, (GLubyte*) indices, type);

    _glTnlApplyEffects(target);

    apply_exact_scissor_clip(target, mode, final_count, input_offset);

    if(!target->count) {
#ifdef GLDC_COMPACT_VERTICES
        /* the header was applied (state marked clean), so it must still
           reach the list even when every triangle was clipped away */
        packSubmission(target, header_required);
#endif
        return;
    }

    apply_texture_uv_transform(target);

#ifdef GLDC_COMPACT_VERTICES
    packSubmission(target, header_required);
#ifdef _arch_dreamcast
    _glStreamOpaqueIfReady(target->output);
#endif
#endif

    // /*
    //    Now, if multitexturing is enabled, we want to send exactly the same vertices again, except:
    //    - We want to enable blending, and send them to the TR list
    //    - We want to set the depth func to GL_EQUAL
    //    - We want to set the second texture ID
    //    - We want to set the uv coordinates to the passed st ones
    // */

    // if(!TEXTURES_ENABLED[1]) {
    //     /* Multitexture actively disabled */
    //     return;
    // }

    // TextureObject* texture1 = _glGetTexture1();

    // /* Multitexture implicitly disabled */
    // if(!texture1 || ((ATTRIB_LIST.enabled & ST_ENABLED_FLAG) != ST_ENABLED_FLAG)) {
    //     /* Multitexture actively disabled */
    //     return;
    // }

    // /* Push back a copy of the list to the transparent poly list, including the header
    //     (hence the + 1)
    // */
    // Vertex* vertex = aligned_vector_push_back(
    //     &_glTransparentPolyList()->vector, (Vertex*) _glSubmissionTargetHeader(target), target->count + 1
    // );

    // gl_assert(vertex);

    // PolyHeader* mtHeader = (PolyHeader*) vertex++;
    // /* Send the buffer again to the transparent list */
    // apply_poly_header(mtHeader, GL_TRUE, _glTransparentPolyList(), 1);

    // /* Replace the UV coordinates with the ST ones */
    // VertexExtra* ve = aligned_vector_at(target->extras, 0);
    // ITERATE(target->count) {
    //     vertex->uv[0] = ve->st[0];
    //     vertex->uv[1] = ve->st[1];
    //     ++vertex;
    //     ++ve;
    // }
}

void APIENTRY glDrawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid* indices) {
    TRACE();

    if(_glCheckImmediateModeInactive(__func__)) {
        return;
    }

    _glFramebufferMarkDirty();
#ifdef GLDC_COMPACT_VERTICES
    /* Each triangle is independent. Bound the temporary vertices and their
       scissor expansion while preserving the order of the cached draw. */
    if(mode == GL_TRIANGLES && indices && _glGetPolygonMode() == GL_FILL) {
        const GLsizei limit = _glIsScissorTestEnabled() ? 96 : 510;
        if(count > limit) {
            const GLsizei stride = index_size(type);
            const GLubyte* next = indices;
            while(count > limit) {
                submitVertices(mode, 0, limit, type, next);
                next += limit * stride;
                count -= limit;
            }
            indices = next;
        }
    }
#endif
    submitVertices(mode, 0, count, type, indices);
}

void APIENTRY glDrawArrays(GLenum mode, GLint first, GLsizei count) {
    TRACE();

    if(_glCheckImmediateModeInactive(__func__)) {
        return;
    }

    _glFramebufferMarkDirty();
    submitVertices(mode, first, count, GL_UNSIGNED_INT, NULL);
}

GLuint _glGetActiveClientTexture() {
    return ACTIVE_CLIENT_TEXTURE;
}

void APIENTRY glClientActiveTextureARB(GLenum texture) {
    TRACE();

    if(texture < GL_TEXTURE0_ARB || texture > GL_TEXTURE0_ARB + MAX_GLDC_TEXTURE_UNITS) {
        _glKosThrowError(GL_INVALID_ENUM, __func__);
        return;
    }

    ACTIVE_CLIENT_TEXTURE = (texture == GL_TEXTURE1_ARB) ? 1 : 0;
}
