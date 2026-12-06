/* Copyright (c) 2026 the Serious Sam Dreamcast port. GPL v2, as the engine.

Sounds played by the AICA itself (Dreamcast sound chip) instead of being
mixed in software: each sound is stored in sound RAM as 4-bit Yamaha ADPCM
and played on one of the AICA's hardware channels. See DCAicaSound.c. */

#ifndef SE_INCL_DCAICASOUND_H
#define SE_INCL_DCAICASOUND_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* channels used for game sounds (the rest stay free, e.g. for music later) */
#define DCAICA_VOICES 48

/* a sound in sound RAM */
typedef struct DCAicaSample {
  uint32_t spu;       /* offset in sound RAM (0 = none) */
  uint32_t bytes;     /* bytes of sound RAM taken */
  uint32_t samples;   /* length in samples (<= 65534, one channel) */
  uint32_t rate;      /* sample rate it was stored at */
} DCAicaSample;

/* sound RAM in use by samples and how much is left, for the memory report */
extern long dc_slSoundSpuBytes;
long DCAica_SpuFree(void);

/* start the AICA driver; 0 if it worked */
int  DCAica_Init(void);

/* Store a sound in sound RAM: 16-bit PCM, nFrames frames of nChannels
   (stereo is mixed down to mono), at iRate Hz. Sounds longer than one channel
   can play (65534 samples) are resampled to a lower rate so they fit.
   0 if it worked, -1 if sound RAM is full. */
int  DCAica_Upload(DCAicaSample *ps, const int16_t *pcm, int nFrames, int nChannels, int iRate);

typedef struct DCAicaUpload {
  DCAicaSample target;
  int inputFrames, channels, inputIndex, outputIndex;
  int previous, firstChannel, channelIndex;
  int history, stepSize;
  uint32_t written;
  uint8_t block[1024] __attribute__((aligned(32)));
} DCAicaUpload;

int  DCAica_BeginUpload(DCAicaUpload *upload, int frames, int channels, int rate);
void DCAica_AppendSample(void *upload, int16_t sample);
int  DCAica_FinishUpload(DCAicaUpload *upload, DCAicaSample *sample);
void DCAica_AbortUpload(DCAicaUpload *upload);

/* A sound already encoded when the disc was made (dreamcast/adpcm_sounds.py):
   Begin takes its length, rate and ADPCM byte count (whole 32-byte blocks),
   the caller copies the bytes in through upload->block in pieces of up to
   sizeof(block) with AppendEncoded, then Finish (or Abort). */
int  DCAica_BeginEncoded(DCAicaUpload *upload, uint32_t samples, uint32_t rate, uint32_t bytes);
void DCAica_AppendEncoded(DCAicaUpload *upload, uint32_t bytes);
int  DCAica_FinishEncoded(DCAicaUpload *upload, DCAicaSample *sample);
void DCAica_Free(DCAicaSample *ps);

/* channel control: volume 0-255, pan 0 (left) - 128 (centre) - 255 (right),
   frequency in Hz (the sample's rate x the pitch) */
void DCAica_Start(int ch, const DCAicaSample *ps, int iVol, int iPan, int iFreq, int bLoop);
void DCAica_Update(int ch, int iVol, int iPan, int iFreq);
void DCAica_Stop(int ch);

#ifdef __cplusplus
}
#endif

#endif
