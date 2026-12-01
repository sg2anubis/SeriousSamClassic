/* Copyright (c) 2026 the Serious Sam Dreamcast port. GPL v2, as the engine.

The engine's playing sounds (CSoundObject) on the AICA's hardware channels,
in place of the software mixer (MixSound).

Called from CSoundLibrary::MixSounds once per timer tick (1/20 s of game
time; up to 5 a frame after a slow one). For each playing sound:
- waits out its start delay (sp_fDelay), as the mixer did;
- gives it a channel, or steals the quietest one-shot channel that is quieter
  than it (a one-shot that gets no channel is dropped, a loop tries again);
  sounds too far away to hear get no channel (one-shots end, loops wait and
  give their channel back when they fade out, so distant torches and ambience
  don't hold all 48 channels);
- keeps the channel's volume, pan and pitch in step with the sound's
  parameters (sent only when they change);
- tracks how far it has played (samples = time x rate, rate changes
  included), since the channel can't tell us cheaply, and ends one-shots
  when they reach their end (plus 30 ms), clearing SOF_PLAY as the mixer did.
In-game sounds go silent while the game is paused, and everything while the
library is muted (loading); they keep their place and come back after.

A sound object that stops (Stop_internal), is played again, or whose sound
data is freed lets its channel go through DCVoices_Release*. */

#include "Engine/StdH.h"

#include <Engine/Sound/SoundObject.h>
#include <Engine/Sound/SoundData.h>
#include <Engine/Sound/SoundLibrary.h>
#include <Engine/Network/Network.h>
#include <Engine/Base/ListIterator.inl>
#include <Engine/Base/Console.h>
#include <Engine/Sound/Dreamcast/DCAicaSound.h>

#include <arch/timer.h>

extern FLOAT snd_fSoundVolume;
extern FLOAT snd_fMusicVolume;

struct DCVoice {
  CSoundObject *pso;      // NULL = free
  CSoundData   *psd;
  BOOL  bLoop;
  FLOAT fPlayed;          // samples played so far (one-shots)
  INDEX iVol, iPan, iFreq;
  ULONG ulAge;            // start order, for stealing the oldest
};

static DCVoice _avc[DCAICA_VOICES];
static ULONG _ulStarts = 0;
static uint64_t _usLast = 0;
static INDEX _ctStolen = 0, _ctDropped = 0;
static TIME _tmNextReport = 0;

static DCVoice *FindVoice(CSoundObject *pso)
{
  for (INDEX i = 0; i < DCAICA_VOICES; i++) {
    if (_avc[i].pso == pso) return &_avc[i];
  }
  return NULL;
}

static void FreeVoice(INDEX i)
{
  if (_avc[i].pso != NULL) {
    DCAica_Stop(i);
    _avc[i].pso = NULL;
    _avc[i].psd = NULL;
  }
}

// a sound object stopped or is being restarted
void DCVoices_ReleaseObject(CSoundObject *pso)
{
  for (INDEX i = 0; i < DCAICA_VOICES; i++) {
    if (_avc[i].pso == pso) FreeVoice(i);
  }
}

// sound data is about to be freed: nothing may keep playing its sound RAM
void DCVoices_ReleaseData(CSoundData *psd)
{
  for (INDEX i = 0; i < DCAICA_VOICES; i++) {
    if (_avc[i].psd == psd) FreeVoice(i);
  }
}

void DCVoices_StopAll(void)
{
  for (INDEX i = 0; i < DCAICA_VOICES; i++) FreeVoice(i);
}

// the sound's target volume (0-255), pan (0-255) and frequency (Hz)
static void Params(CSoundObject &so, BOOL bSilent, INDEX &iVol, INDEX &iPan, INDEX &iFreq)
{
  const DCAicaSample &smp = so.so_pCsdLink->sd_dcSample;
  FLOAT fL = ClampDn(so.so_sp.sp_fLeftVolume,  0.0f);
  FLOAT fR = ClampDn(so.so_sp.sp_fRightVolume, 0.0f);
  FLOAT fMaster = (so.so_slFlags & SOF_MUSIC) ? snd_fMusicVolume : snd_fSoundVolume;
  FLOAT fVol = Max(fL, fR) * fMaster;
  iVol = bSilent ? 0 : Clamp((INDEX)(fVol * 255.0f + 0.5f), (INDEX)0, (INDEX)255);
  iPan = 128;
  if (fL + fR > 0.0001f) {
    iPan = Clamp((INDEX)(fR / (fL + fR) * 255.0f + 0.5f), (INDEX)0, (INDEX)255);
  }
  FLOAT fPitch = so.so_sp.sp_fPitchShift > 0 ? so.so_sp.sp_fPitchShift : 1.0f;
  iFreq = (INDEX)(smp.rate * fPitch);
}

// pick a channel for a new sound: a free one, else the quietest one-shot
// quieter than the new sound (oldest if equal)
static INDEX GetChannel(INDEX iNewVol)
{
  INDEX iBest = -1;
  for (INDEX i = 0; i < DCAICA_VOICES; i++) {
    if (_avc[i].pso == NULL) return i;
  }
  for (INDEX i = 0; i < DCAICA_VOICES; i++) {
    const DCVoice &v = _avc[i];
    if (v.bLoop || v.iVol >= iNewVol) continue;
    if (iBest < 0 || v.iVol < _avc[iBest].iVol ||
        (v.iVol == _avc[iBest].iVol && v.ulAge < _avc[iBest].ulAge)) {
      iBest = i;
    }
  }
  if (iBest >= 0) {
    _ctStolen++;
    // the stolen sound is over as far as the game is concerned
    _avc[iBest].pso->so_slFlags &= ~SOF_PLAY;
    FreeVoice(iBest);
  }
  return iBest;
}

void DCVoices_Update(CListHead &lhAware, BOOL bMuted)
{
  uint64_t usNow = timer_us_gettime64();
  FLOAT fDT = (_usLast == 0) ? 0.0f : (FLOAT)((double)(usNow - _usLast) / 1e6);
  if (fDT > 0.5f) fDT = 0.5f;   // after a long load
  _usLast = usNow;

  BOOL bGamePaused = _pNetwork->IsPaused() || (_pNetwork->IsServer() && _pNetwork->GetLocalPause());

  // voices whose sound object no longer plays this data: free them
  for (INDEX i = 0; i < DCAICA_VOICES; i++) {
    DCVoice &v = _avc[i];
    if (v.pso == NULL) continue;
    if (!(v.pso->so_slFlags & SOF_PLAY) || v.pso->so_pCsdLink != v.psd) FreeVoice(i);
  }

  FOREACHINLIST( CSoundData, sd_Node, lhAware, itsd) {
    CSoundData &sd = *itsd;
    FOREACHINLIST( CSoundObject, so_Node, sd.sd_ClhLinkList, itso) {
      CSoundObject &so = *itso;
      if (!(so.so_slFlags & SOF_PLAY) || !(so.so_slFlags & SOF_PREPARE)) continue;
      if (sd.sd_dcSample.spu == 0) continue;  // not in sound RAM (full, or encoded)

      BOOL bSilent = bMuted || (so.so_slFlags & SOF_PAUSED) ||
                     (!(so.so_slFlags & SOF_NONGAME) && bGamePaused);
      INDEX iVol, iPan, iFreq;
      Params(so, bSilent, iVol, iPan, iFreq);
      BOOL bLoop = (so.so_slFlags & SOF_LOOP) != 0;

      DCVoice *pv = FindVoice(&so);
      if (pv == NULL) {
        // paused or loading: wait (as the mixer did, it doesn't start yet)
        if (bSilent) continue;
        // start delay, as the mixer did it
        if (so.so_fDelayed < so.so_sp.sp_fDelay) {
          so.so_fDelayed += fDT;
          if (so.so_fDelayed < so.so_sp.sp_fDelay) continue;
        }
        so.so_fDelayed = 9999.9999f;
        // too far away to hear: a loop waits without a channel (it starts
        // when it gets loud enough), a one-shot is over
        if (iVol == 0) {
          if (!bLoop) { so.so_slFlags &= ~SOF_PLAY; so.so_sp.sp_fDelay = 0.0f; }
          continue;
        }
        INDEX iCh = GetChannel(iVol);
        if (iCh < 0) {
          if (!bLoop) { so.so_slFlags &= ~SOF_PLAY; _ctDropped++; }
          continue;
        }
        DCVoice &v = _avc[iCh];
        v.pso = &so;
        v.psd = &sd;
        v.bLoop = bLoop;
        v.fPlayed = 0.0f;
        v.iVol = iVol; v.iPan = iPan; v.iFreq = iFreq;
        v.ulAge = ++_ulStarts;
        DCAica_Start(iCh, &sd.sd_dcSample, iVol, iPan, iFreq, bLoop);
        continue;
      }

      // playing: keep it up to date
      DCVoice &v = *pv;
      INDEX iCh = (INDEX)(pv - _avc);
      // a loop that went out of earshot gives its channel back (not while
      // paused or loading: it keeps its place then)
      if (v.bLoop && iVol == 0 && !bSilent) {
        FreeVoice(iCh);
        continue;
      }
      if (!v.bLoop) {
        v.fPlayed += fDT * v.iFreq;
        // ended (30 ms of slack for the start-up)
        if (v.fPlayed >= sd.sd_dcSample.samples + v.iFreq * 0.03f) {
          FreeVoice(iCh);
          so.so_slFlags &= ~SOF_PLAY;
          so.so_fDelayed = 0.0f;
          so.so_sp.sp_fDelay = 0.0f;
          continue;
        }
      }
      if (iVol != v.iVol || iPan != v.iPan || Abs(iFreq - v.iFreq) > v.iFreq / 200) {
        v.iVol = iVol; v.iPan = iPan; v.iFreq = iFreq;
        DCAica_Update(iCh, iVol, iPan, iFreq);
      }
    }
  }

  // a line in the log every 10 s while sounds play
  TIME tmNow = (TIME)((double)usNow / 1e6);
  if (tmNow >= _tmNextReport) {
    _tmNextReport = tmNow + 10.0f;
    INDEX ctBusy = 0;
    for (INDEX i = 0; i < DCAICA_VOICES; i++) if (_avc[i].pso != NULL) ctBusy++;
    if (ctBusy > 0 || _ctStolen > 0 || _ctDropped > 0) {
      CPrintF("SSDC: sound: %d of %d channels playing, %d stolen, %d dropped; sound RAM %ld KB used, %ld KB free\n",
              ctBusy, DCAICA_VOICES, _ctStolen, _ctDropped,
              dc_slSoundSpuBytes / 1024, DCAica_SpuFree() / 1024);
      _ctStolen = 0; _ctDropped = 0;
    }
  }
}
