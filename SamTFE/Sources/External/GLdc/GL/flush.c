
#include "../containers/aligned_vector.h"
#include "private.h"

PolyList OP_LIST;
PolyList PT_LIST;
PolyList TR_LIST;

/**
 *  FAST_MODE will use invW for all Z coordinates sent to the
 *  GPU.
 *
 *  This will break orthographic mode so default is FALSE
 **/

#define FAST_MODE GL_FALSE

GLboolean AUTOSORT_ENABLED = GL_FALSE;

#if defined(_arch_dreamcast) && defined(GLDC_COMPACT_VERTICES)
extern int dc_bOptSmallGLLists;
extern int dc_bOptStreamOpaque;
enum { OPAQUE_STREAM_RECORDS = 512 };
#endif

PolyList* _glOpaquePolyList() {
    return &OP_LIST;
}

PolyList* _glPunchThruPolyList() {
    return &PT_LIST;
}

PolyList *_glTransparentPolyList() {
    return &TR_LIST;
}

void APIENTRY glFlush() {

}

void APIENTRY glFinish() {

}


void APIENTRY glKosInitConfig(GLdcConfig* config) {
    config->autosort_enabled = GL_FALSE;
    config->fsaa_enabled = GL_FALSE;

    config->initial_op_capacity = 1024 * 3;
    config->initial_pt_capacity = 512 * 3;
    config->initial_tr_capacity = 1024 * 3;
    config->initial_immediate_capacity = 1024 * 3;

    // RGBA4444 is the fastest general format - 8888 will cause a perf issue
    config->internal_palette_format = GL_RGBA4;

    config->texture_twiddle = GL_TRUE;
}

static bool _initialized = false;
static bool SCENE_ACTIVE = false;

#ifdef GLDC_SEGMENTED_LISTS
void APIENTRY glKosReleaseFrameScratch(void) {
    if(!_initialized || SCENE_ACTIVE) return;

    PolyList* const lists[] = {&OP_LIST, &PT_LIST, &TR_LIST};
    for(size_t i = 0; i < sizeof(lists) / sizeof(lists[0]); ++i) {
        PolyListBlock* spare = lists[i]->current->next;
        lists[i]->current->next = NULL;
        while(spare) {
            PolyListBlock* next = spare->next;
            free(spare);
            spare = next;
        }
    }
#ifdef GLDC_COMPACT_VERTICES
    _glReleaseDrawScratch();
#endif
}
#endif

#if defined(_arch_dreamcast) && defined(GLDC_COMPACT_VERTICES)
static bool OPAQUE_STREAM_OPEN = false;
#ifdef GLDC_BRUSH_TRIAL
static bool DIRECT_OPAQUE_HEADER;

bool _glBeginDirectOpaque(bool *header) {
    if(!SCENE_ACTIVE) return false;
    const uint32_t count = polylist_size(&OP_LIST);
    if(OPAQUE_STREAM_OPEN) {
        SceneListResume();
    } else {
        SceneListBegin(OP_LIST.list_type);
        OPAQUE_STREAM_OPEN = true;
    }
    if(count) {
        SceneListSubmitBlocks(OP_LIST.first, count);
        polylist_clear(&OP_LIST);
        DIRECT_OPAQUE_HEADER = false;
    }
    *header = !DIRECT_OPAQUE_HEADER;
    return true;
}

void _glEndDirectOpaque(void) {
    SceneListSuspend();
    DIRECT_OPAQUE_HEADER = true;
}
#endif

void _glStreamOpaqueIfReady(PolyList* list) {
    /* Only run after a complete GL draw. The clipper may look ahead
     * within strips, so never submit a partial strip when a block fills. */
    if(!dc_bOptStreamOpaque || !SCENE_ACTIVE || list != &OP_LIST) return;
    const uint32_t count = polylist_size(list);
    if(count < OPAQUE_STREAM_RECORDS) return;
    const ListVertex* last = list->current->vertices + list->current->size - 1;
    if(last->flags != GPU_CMD_VERTEX_EOL) return;
    if(OPAQUE_STREAM_OPEN) {
        SceneListResume();
    } else {
        SceneListBegin(list->list_type);
        OPAQUE_STREAM_OPEN = true;
    }
    SceneListSubmitBlocks(list->first, count);
    SceneListSuspend();
#ifdef GLDC_BRUSH_TRIAL
    DIRECT_OPAQUE_HEADER = false;
#endif
    polylist_clear(list);
}
#endif

void APIENTRY glKosInitEx(GLdcConfig* config) {
    if(_initialized) {
        return;
    }

    _initialized = true;

    TRACE();

    printf("\nWelcome to GLdc! Git revision: %s\n\n", GLDC_VERSION);

    InitGPU(config->autosort_enabled, config->fsaa_enabled);

    AUTOSORT_ENABLED = config->autosort_enabled;

    _glInitSubmissionTarget();
    _glInitMatrices();
    _glInitAttributePointers();
    _glInitContext();
    _glInitLights();
    _glInitImmediateMode(config->initial_immediate_capacity);
    _glInitFramebuffers();

    _glSetInternalPaletteFormat(config->internal_palette_format);

    _glInitTextures();

    if(config->texture_twiddle) {
        glEnable(GL_TEXTURE_TWIDDLE_KOS);
    }

    OP_LIST.list_type = GPU_LIST_OP_POLY;
    PT_LIST.list_type = GPU_LIST_PT_POLY;
    TR_LIST.list_type = GPU_LIST_TR_POLY;

#ifdef GLDC_SEGMENTED_LISTS
    uint32_t opaque_capacity = config->initial_op_capacity;
#if defined(_arch_dreamcast) && defined(GLDC_COMPACT_VERTICES)
    if(dc_bOptSmallGLLists && dc_bOptStreamOpaque && opaque_capacity > OPAQUE_STREAM_RECORDS) {
        opaque_capacity = OPAQUE_STREAM_RECORDS;
    }
#endif
    polylist_init(&OP_LIST, opaque_capacity);
    polylist_init(&PT_LIST, config->initial_pt_capacity);
    polylist_init(&TR_LIST, config->initial_tr_capacity);
#else
    aligned_vector_init(&OP_LIST.vector, sizeof(Vertex));
    aligned_vector_init(&PT_LIST.vector, sizeof(Vertex));
    aligned_vector_init(&TR_LIST.vector, sizeof(Vertex));

    aligned_vector_reserve(&OP_LIST.vector, config->initial_op_capacity);
    aligned_vector_reserve(&PT_LIST.vector, config->initial_pt_capacity);
    aligned_vector_reserve(&TR_LIST.vector, config->initial_tr_capacity);
#endif
}

void APIENTRY glKosShutdown() {
#if defined(_arch_dreamcast) && defined(GLDC_COMPACT_VERTICES)
    if(OPAQUE_STREAM_OPEN) _glFinishQueuedScene();
#endif
#ifdef GLDC_SEGMENTED_LISTS
    polylist_destroy(&OP_LIST);
    polylist_destroy(&PT_LIST);
    polylist_destroy(&TR_LIST);
#else
    aligned_vector_clear(&OP_LIST.vector);
    aligned_vector_clear(&PT_LIST.vector);
    aligned_vector_clear(&TR_LIST.vector);
#endif

    ShutdownGPU();
    _initialized = false;
}

void APIENTRY glKosInit() {
    GLdcConfig config;
    glKosInitConfig(&config);
    glKosInitEx(&config);
}

void (*glKosExternalListHook)(int list) = NULL;
extern GLboolean _glFramebufferSceneIsRTT(void);

static void (*list_hook(void))(int) {
    return (glKosExternalListHook && !_glFramebufferSceneIsRTT()) ? glKosExternalListHook : NULL;
}

unsigned int glKosLastSceneBytes;   /* GLdc's own list bytes, last scene */

static void submit_list(PolyList* list, int which) {
#ifdef GLDC_SEGMENTED_LISTS
    const uint32_t size = polylist_size(list);
#else
    const uint32_t size = aligned_vector_size(&list->vector);
#endif
    glKosLastSceneBytes += size * 32;
    void (*hook)(int) = list_hook();
    if(size > 2 || hook) {
        SceneListBegin(list->list_type);
        if(hook && which == 2) hook(which);
        if(size > 2) {
#ifdef GLDC_SEGMENTED_LISTS
            SceneListSubmitBlocks(list->first, size);
#else
            SceneListSubmit(aligned_vector_front(&list->vector), size);
#endif
        }
        if(hook && which != 2) hook(which);
        SceneListFinish();
    }
}

void _glSubmitQueuedScene(void) {
    glKosLastSceneBytes = 0;
#if defined(_arch_dreamcast) && defined(GLDC_COMPACT_VERTICES)
    if(OPAQUE_STREAM_OPEN) {
        glKosLastSceneBytes += polylist_size(&OP_LIST) * 32;
        SceneListResume();
        SceneListSubmitBlocks(OP_LIST.first, polylist_size(&OP_LIST));
        if(list_hook()) list_hook()(0);
        SceneListFinish();
        OPAQUE_STREAM_OPEN = false;
#ifdef GLDC_BRUSH_TRIAL
        DIRECT_OPAQUE_HEADER = false;
#endif
    } else
#endif
    {
        submit_list(&OP_LIST, 0);
    }
    submit_list(&PT_LIST, 1);
    submit_list(&TR_LIST, 2);
}

bool _glBeginQueuedScene(void) {
    if(SCENE_ACTIVE) {
        return true;
    }

    if(!_glFramebufferBeginScene()) {
        return false;
    }

    SCENE_ACTIVE = true;
    return true;
}

void _glFinishQueuedScene(void) {
    if(!SCENE_ACTIVE) return;

    _glSubmitQueuedScene();
    _glFramebufferFinishScene();

#ifdef GLDC_SEGMENTED_LISTS
    polylist_clear(&OP_LIST);
    polylist_clear(&PT_LIST);
    polylist_clear(&TR_LIST);
#else
    aligned_vector_clear(&OP_LIST.vector);
    aligned_vector_clear(&PT_LIST.vector);
    aligned_vector_clear(&TR_LIST.vector);
#endif

    SCENE_ACTIVE = false;
    // FBO_TRACE("GLdc: SceneFinish complete\n");
    _glInvalidateScissor();
}

void APIENTRY glKosSwapBuffers() {
    TRACE();

    _glFinishQueuedScene();
    _glApplyScissor(true);

    /*
     * Do not immediately start another scene here. Default framebuffer drawing
     * begins lazily on the next clear/draw, and fake-FBO unbind starts the next
     * default scene only after resolving the target texture.
     */
}
