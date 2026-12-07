/* Shared filename pool ("sharedfilenames" in DCOPTS.TXT), DCFilenamePool.cpp.
 *
 * Filenames read from a stream (entity properties, the world's filename
 * dictionary) share one reference-counted copy of each distinct string
 * instead of one heap block per property. Karnak: 5,399 copies of 2,291
 * names (benchmarks/karnak-filename-duplication.md).
 *
 * A pooled string is read-only. Every CTString path that writes into its
 * own buffer first takes a private copy (CTString::MakeWritable), and the
 * free path hands pooled strings back here instead of to FreeMemory.
 *
 * Layout: [refs lo][refs hi][magic 0xF7][magic 0x5E][chars...]. The magic
 * bytes are only a quick filter (any heap block could hold those bytes by
 * chance); the pool's own table confirms a pointer before it is touched.
 */
#ifndef SE_INCL_DCFILENAMEPOOL_H
#define SE_INCL_DCFILENAMEPOOL_H

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned dc_ctFilenamePoolEntries;   /* distinct strings held now */

/* A shared copy of 'text' with one more reference, or NULL when the pool is
 * off, the string is empty, or there is no memory for it (the caller then
 * makes its own copy as before). */
char *DCFilenamePool_Acquire(const char *text);
/* Drop one reference if 'p' is a pooled string; returns 1 if it was. */
int DCFilenamePool_Release(char *p);

static inline int DCFilenamePool_Maybe(const char *p)
{
  return dc_ctFilenamePoolEntries != 0 &&
         (unsigned char)p[-2] == 0xF7 && (unsigned char)p[-1] == 0x5E;
}

#ifdef __cplusplus
}
#endif

#endif
