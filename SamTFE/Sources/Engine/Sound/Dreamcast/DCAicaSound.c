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

static int EncodeAdpcmSample(int sample, int *history, int *stepSize)
{
  int step = (sample & -8) - *history;
  int code = Clamp((abs(step) * 4) / *stepSize, 0, 7);
  if (step < 0) code |= 8;
  YmzStep(code, history, stepSize);
  return code;
}

static void EncodeAdpcm(uint8_t *pOut, const int16_t *pIn, int n)
{
  int iStepSize = 127, iHistory = 0;
  for (int i = 0; i < n; i++) {
    int iCode = EncodeAdpcmSample(pIn[i], &iHistory, &iStepSize);
    if (i & 1) pOut[i >> 1] |= (uint8_t)(iCode << 4);
    else       pOut[i >> 1]  = (uint8_t) iCode;
  }
}

static int16_t InterpolatePcm(int left, int right, int fraction)
{
  // Preserve the legacy SH-4 32-bit multiply and signed high half.
  const uint32_t hi = ((uint32_t)(right - left) * (uint32_t)fraction) >> 16;
  const int delta = hi < 32768 ? (int)hi : (int)hi - 65536;
  return (int16_t)(left + delta);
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
      pTemp[i] = InterpolatePcm(s0, s1, iFrac);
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

int DCAica_BeginUpload(DCAicaUpload *upload, int frames, int channels, int rate)
{
  memset(upload, 0, sizeof(*upload));
  if (!_bInitted || frames <= 0 || (channels != 1 && channels != 2) || rate <= 0) return -1;
  upload->inputFrames = frames;
  upload->channels = channels;
  upload->stepSize = 127;
  DCAicaSample *target = &upload->target;
  target->samples = frames > DCAICA_MAX_SAMPLES ? DCAICA_MAX_SAMPLES : (uint32_t) frames;
  target->rate = (uint32_t)(((long long)rate * target->samples) / frames);
  if (target->rate < 1) target->rate = 1;
  target->bytes = ((target->samples + 1) / 2 + 31) & ~31u;
  target->spu = snd_mem_malloc(target->bytes);
  return target->spu == 0 ? -1 : 0;
}

static void AppendMono(DCAicaUpload *upload, int sample)
{
  const unsigned index = upload->outputIndex++;
  const unsigned offset = index / 2 - upload->written;
  const int code = EncodeAdpcmSample(sample, &upload->history, &upload->stepSize);
  if ((index & 1) == 0) {
    upload->block[offset] = (uint8_t)code;
    return;
  }
  upload->block[offset] |= (uint8_t)(code << 4);
  if (offset + 1 == sizeof(upload->block)) {
    spu_memload(upload->target.spu + upload->written, upload->block, sizeof(upload->block));
    upload->written += sizeof(upload->block);
  }
}

void DCAica_AppendSample(void *context, int16_t sample)
{
  DCAicaUpload *upload = context;
  if (upload->inputIndex >= upload->inputFrames) return;
  int mono = sample;
  if (upload->channels == 2) {
    if (upload->channelIndex == 0) {
      upload->firstChannel = sample;
      upload->channelIndex = 1;
      return;
    }
    mono = (upload->firstChannel + sample) / 2;
    upload->channelIndex = 0;
  }
  const int input = upload->inputIndex++;
  if (upload->inputFrames == (int)upload->target.samples) {
    AppendMono(upload, mono);
  } else {
    while (upload->outputIndex < (int)upload->target.samples) {
      const long long position = ((long long)upload->outputIndex * upload->inputFrames << 16) /
                                 upload->target.samples;
      const int first = (int)(position >> 16);
      const int second = first + 1 < upload->inputFrames ? first + 1 : first;
      if (second > input) break;
      const int left = first == input ? mono : upload->previous;
      const int fraction = (int)(position & 0xffff);
      AppendMono(upload, InterpolatePcm(left, mono, fraction));
    }
    upload->previous = mono;
  }
}

int DCAica_FinishUpload(DCAicaUpload *upload, DCAicaSample *sample)
{
  DCAicaSample *target = &upload->target;
  if (upload->outputIndex != (int)target->samples) {
    DCAica_AbortUpload(upload);
    return -1;
  }
  const uint32_t remaining = target->bytes - upload->written;
  if (remaining != 0) {
    const uint32_t encoded = (target->samples + 1) / 2 - upload->written;
    memset(upload->block + encoded, 0, remaining - encoded);
    spu_memload(target->spu + upload->written, upload->block, remaining);
  }
  *sample = *target;
  dc_slSoundSpuBytes += (long)target->bytes;
  target->spu = 0;
  return 0;
}

int DCAica_BeginEncoded(DCAicaUpload *upload, uint32_t samples, uint32_t rate, uint32_t bytes)
{
  memset(upload, 0, sizeof(*upload));
  if (!_bInitted || samples == 0 || samples > DCAICA_MAX_SAMPLES || rate == 0 ||
      bytes != (((samples + 1) / 2 + 31) & ~31u)) return -1;
  DCAicaSample *target = &upload->target;
  target->samples = samples;
  target->rate = rate;
  target->bytes = bytes;
  target->spu = snd_mem_malloc(bytes);
  return target->spu == 0 ? -1 : 0;
}

void DCAica_AppendEncoded(DCAicaUpload *upload, uint32_t bytes)
{
  if (upload->target.spu == 0 || upload->written + bytes > upload->target.bytes) return;
  spu_memload(upload->target.spu + upload->written, upload->block, bytes);
  upload->written += bytes;
}

int DCAica_FinishEncoded(DCAicaUpload *upload, DCAicaSample *sample)
{
  DCAicaSample *target = &upload->target;
  if (target->spu == 0 || upload->written != target->bytes) {
    DCAica_AbortUpload(upload);
    return -1;
  }
  *sample = *target;
  dc_slSoundSpuBytes += (long)target->bytes;
  target->spu = 0;
  return 0;
}

void DCAica_AbortUpload(DCAicaUpload *upload)
{
  if (upload->target.spu != 0) snd_mem_free(upload->target.spu);
  upload->target.spu = 0;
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
