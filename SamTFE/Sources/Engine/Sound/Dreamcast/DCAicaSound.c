/* Copyright (c) 2026 the Serious Sam Dreamcast port. GPL v2, as the engine.

Sounds played by the AICA itself.

The engine normally mixes every playing sound in software, ~20 times a second,
and streams the result to the sound chip. On the Dreamcast that costs CPU,
keeps every sound in main RAM as 16-bit PCM (3.8 MB in Hatshepsut), and
starves the stream whenever a frame takes longer than the buffer (crackling
at low frame rates).

Instead, each sound is stored once in sound RAM as 4-bit Yamaha ADPCM (a
quarter of the size; main RAM copy freed), and each playing sound gets one of
the AICA's 64 hardware channels, which plays it on its own. The engine side
(SoundLibrary.cpp, DCVoices*) only starts, updates (volume, pan, pitch) and
stops channels.

Commands go through KallistiOS's own AICA driver (the one snd_sfx and
snd_stream use): AICA_CMD_CHAN with start / stop / update, as snd_sfx does.

The ADPCM encoder is the public-domain one by superctr that KallistiOS's
wav2adpcm uses (with the step computed without overflow, and the two samples
of a byte in the order the AICA reads them: low nibble first). */

#include "DCAicaSound.h"

#include <dc/sound/sound.h>
#include <dc/sound/aica_comm.h>
#include <dc/spu.h>
#include <stdlib.h>
#include <string.h>

long dc_slSoundSpuBytes = 0;

#define DCAICA_MAX_SAMPLES 65534   /* channel loop end is 16 bits */

static int _bInitted = 0;

int DCAica_Init(void)
{
  if (_bInitted) return 0;
  if (snd_init() < 0) return -1;
  _bInitted = 1;
  return 0;
}

long DCAica_SpuFree(void)
{
  return _bInitted ? (long) snd_mem_available() : 0;
}

/* ---------------------------------------------------------------- ADPCM */

static inline int Clamp(int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); }

/* the decoder's step: the encoder follows it exactly so both stay in step */
static inline void YmzStep(int code, int *piHistory, int *piStepSize)
{
  static const int aiStepTable[8] = { 230, 230, 230, 230, 307, 409, 512, 614 };
  int iSign  = code & 8;
  int iDelta = code & 7;
  int iDiff  = ((1 + (iDelta << 1)) * *piStepSize) >> 3;
  int iNew   = *piHistory;
  int iNStep = (aiStepTable[iDelta] * *piStepSize) >> 8;
  iDiff = Clamp(iDiff, 0, 32767);
  if (iSign) iNew -= iDiff; else iNew += iDiff;
  *piStepSize = Clamp(iNStep, 127, 24576);
  *piHistory  = Clamp(iNew, -32768, 32767);
}

static void EncodeAdpcm(uint8_t *pOut, const int16_t *pIn, int n)
{
  int iStepSize = 127, iHistory = 0;
  for (int i = 0; i < n; i++) {
    int iStep = ((int) pIn[i] & -8) - iHistory;   /* drop 3 bits of noise */
    int iCode = (abs(iStep) * 4) / iStepSize;    /* = (|step|<<16)/(stepsize<<14) */
    iCode = Clamp(iCode, 0, 7);
    if (iStep < 0) iCode |= 8;
    if (i & 1) pOut[i >> 1] |= (uint8_t)(iCode << 4);
    else       pOut[i >> 1]  = (uint8_t) iCode;
    YmzStep(iCode, &iHistory, &iStepSize);
  }
}

/* ---------------------------------------------------------------- samples */

int DCAica_Upload(DCAicaSample *ps, const int16_t *pcm, int nFrames, int nChannels, int iRate)
{
  memset(ps, 0, sizeof(*ps));
  if (!_bInitted || pcm == NULL || nFrames <= 0 || iRate <= 0) return -1;

  /* how many samples go to sound RAM, at what rate */
  int nOut = nFrames;
  int iOutRate = iRate;
  if (nOut > DCAICA_MAX_SAMPLES) {
    nOut = DCAICA_MAX_SAMPLES;
    iOutRate = (int)(((long long) iRate * nOut) / nFrames);
    if (iOutRate < 1) iOutRate = 1;
  }

  /* mono, resampled if needed (linear) */
  const int16_t *pMono = pcm;
  int16_t *pTemp = NULL;
  if (nChannels != 1 || nOut != nFrames) {
    pTemp = (int16_t *) malloc((size_t) nOut * 2);
    if (pTemp == NULL) return -1;
    for (int i = 0; i < nOut; i++) {
      /* source position in frames, 16.16 fixed point */
      long long llPos = ((long long) i * nFrames << 16) / nOut;
      int i0 = (int)(llPos >> 16);
      int iFrac = (int)(llPos & 0xFFFF);
      int i1 = (i0 + 1 < nFrames) ? i0 + 1 : i0;
      int s0, s1;
      if (nChannels == 1) {
        s0 = pcm[i0];
        s1 = pcm[i1];
      } else {
        s0 = (pcm[i0 * nChannels] + pcm[i0 * nChannels + 1]) / 2;
        s1 = (pcm[i1 * nChannels] + pcm[i1 * nChannels + 1]) / 2;
      }
      pTemp[i] = (int16_t)(s0 + (((s1 - s0) * iFrac) >> 16));
    }
    pMono = pTemp;
  }

  /* encode: 2 samples a byte, rounded up to 32 bytes for the copy */
  size_t bytes = (((size_t) nOut + 1) / 2 + 31) & ~(size_t) 31;
  uint8_t *pAdpcm = (uint8_t *) malloc(bytes);
  if (pAdpcm == NULL) { free(pTemp); return -1; }
  memset(pAdpcm, 0, bytes);
  EncodeAdpcm(pAdpcm, pMono, nOut);
  free(pTemp);

  uint32_t spu = snd_mem_malloc(bytes);
  if (spu == 0) { free(pAdpcm); return -1; }
  spu_memload(spu, pAdpcm, bytes);
  free(pAdpcm);

  ps->spu = spu;
  ps->bytes = (uint32_t) bytes;
  ps->samples = (uint32_t) nOut;
  ps->rate = (uint32_t) iOutRate;
  dc_slSoundSpuBytes += (long) bytes;
  return 0;
}

void DCAica_Free(DCAicaSample *ps)
{
  if (ps->spu != 0) {
    snd_mem_free(ps->spu);
    dc_slSoundSpuBytes -= (long) ps->bytes;
  }
  memset(ps, 0, sizeof(*ps));
}

/* ---------------------------------------------------------------- channels */

static void SendChannel(int ch, uint32_t cmd, const DCAicaSample *ps,
                        int iVol, int iPan, int iFreq, int bLoop)
{
  AICA_CMDSTR_CHANNEL(tmp, pcmd, pchan);
  memset(tmp, 0, sizeof(tmp));
  pcmd->cmd = AICA_CMD_CHAN;
  pcmd->timestamp = 0;
  pcmd->size = AICA_CMDSTR_CHANNEL_SIZE;
  pcmd->cmd_id = (uint32_t) ch;
  pchan->cmd = cmd;
  if (ps != NULL) {
    pchan->base = ps->spu;
    pchan->type = AICA_SM_ADPCM;
    pchan->length = ps->samples;
    pchan->loop = bLoop ? 1 : 0;
    pchan->loopstart = 0;
    pchan->loopend = ps->samples;
  }
  pchan->freq = (uint32_t) Clamp(iFreq, 200, 88200);
  pchan->vol = (uint32_t) Clamp(iVol, 0, 255);
  pchan->pan = (uint32_t) Clamp(iPan, 0, 255);
  snd_sh4_to_aica(tmp, pcmd->size);
}

void DCAica_Start(int ch, const DCAicaSample *ps, int iVol, int iPan, int iFreq, int bLoop)
{
  if (!_bInitted || ps == NULL || ps->spu == 0) return;
  SendChannel(ch, AICA_CH_CMD_START, ps, iVol, iPan, iFreq, bLoop);
}

void DCAica_Update(int ch, int iVol, int iPan, int iFreq)
{
  if (!_bInitted) return;
  SendChannel(ch, AICA_CH_CMD_UPDATE | AICA_CH_UPDATE_SET_VOL |
                  AICA_CH_UPDATE_SET_PAN | AICA_CH_UPDATE_SET_FREQ,
              NULL, iVol, iPan, iFreq, 0);
}

void DCAica_Stop(int ch)
{
  if (!_bInitted) return;
  SendChannel(ch, AICA_CH_CMD_STOP, NULL, 0, 128, 11025, 0);
}
