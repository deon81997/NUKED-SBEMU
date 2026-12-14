# opl3-latch (parallel round upstream-2026-12-14, topic 3)

merge-ready: yes - code is byte-exact to upstream (host proof), no runtime cost; no release/tag/README/HANDOFF edits made.

## What changed (branch wip/opl3-latch-2026-12-14)
- Both our copies HAD the bug (old = upstream's pre-267ec68 mix order):
  - win98/third_party/opl3.c was byte-identical to upstream 765ec96 -> now byte-identical to upstream 267ec68 (git patch).
  - third_party/nuked-opl3-fast (DOS SBEMU, SBSET): fast_old renders byte-identical to upstream cfedb09 (its base),
    so the same swapped latch. Ported as 1.8-fast.4: first mix pass (slots 15-35 still one sample old) = RIGHT, output
    at once; OPL3_MixRight -> OPL3_MixLeft (slots 33-35 old), output at the start of the next sample. out_left/out_right
    pointer lists renamed out_early/out_late (they belong to the pass, not the side). All -fast speed-ups kept.
- New testrig/opl3latch (build.sh, render.c, capture.cpp, synth.py, cmp.py, oplplay.c + OPLPLAY.EXE, perf86.sh, README).

## Tests + numbers
- Host corpus: 11 real OPL captures (AdPlug testmus: crusader.raw, doofus.dro, dro_v2.dro, DUNE19/LOREINTR/EOBSOUND.ADL,
  BeyondSN/YsBattle/MainBGM5.vgm, NECRONOM.CMF, ALLOYRUN.RAD) + 5 synthetic (OPL2, OPL2 rhythm, OPL3 stereo, 4-op,
  4-op + rhythm). testrig/opl3latch/results-2026-12-14.txt.
- Identity (native 49716 Hz, 4 ch, byte-exact) 16/16: fast_old = upstream cfedb09, fast_new = cfedb09 + 267ec68,
  w98_old = 765ec96, w98_new = 267ec68.
- Which samples differ: 66-99% of frames per side (every frame with sound). Without OPL_QUIRK_CHANNELSAMPLEDELAY the
  whole change is exactly "the 1-frame lag moves from R to L" (new.L[n+1] = old.L[n], new.R[n] = old.R[n+1]: 0 frames
  off, 16/16). With the quirk (our build) the residual after undoing that swap = channels on slots 15-32 (OPL2 ch 6-8,
  all OPL3 bank-1 channels) moving one 20 us frame between sides: 0% (DUNE19, LOREINTR) to 98% of frames.
- SBEMU calls (WriteRegBuffered + GenerateStream) 22050/44100: diff -2..-27 dB (a 20 us shift of high notes), octave-band
  level change per side <= 0.20 dB on every file = no tone/level change.
- 86Box P3B-F PII-450 + ES1371, /FMCORE:1, OPLPLAY YsBattle.vgm 40 s (8330 writes): SBDIAG old 34 34, new 34 34 %
  (DBOPL /FMCORE:0 = 5%, so the run measures Nuked). Callgrind -m32 i586 build: +0.02..0.03% instructions.
  86Box sound (WAV=1, 20 s): RMS old -46.82 / new -46.83 dB, octave bands 62 Hz-8 kHz within 0.12 dB.
- Not run: QEMU OPL game (QEMU AC97 WAV is all zeros on this host - LESSONS; the 86Box OPLPLAY runs above are the DOS
  OPL program test, 7 runs, no hang); win98 enginetest (needs nsc55j/munt deps; its OPL path = the same
  WriteRegBuffered + GenerateStream calls render.c makes, on a file now byte-identical to upstream).

## HANDOFF text to paste
- Nuked-OPL3 267ec68 (upstream 12/12, mixer latch L/R swap) in both OPL3 cores: DOS Nuked-OPL3-fast 1.8-fast.4 (port,
  output byte-exact to upstream cfedb09 + 267ec68) and Win98 SC55W opl3.c (= upstream 267ec68). Effect: with the
  channel-sample-delay quirk the one-frame (20 us) lag is now on the left side and slots 15-32 swap sides - inaudible
  (band levels <= 0.2 dB), matches the real chip per upstream. No CPU change (86Box PII-450 34% = 34%, /FMCORE:1).
  Rig: testrig/opl3latch.

## HWTEST lines
- None needed (20 us inter-channel timing; no level/tone change). Optional: any OPL3 game with /FMCORE:1 sounds as before.

## README news line
- Nuked OPL3 core: upstream's December 2026 left/right latch fix (DOS + Windows 98).

## Also touched
- none outside Own files (third_party/nuked-opl3-fast/README.md = Own dir; testrig/opl3latch = new).

## Open questions
- DOS -fast is based on upstream cfedb09 and lacks ad4a9eb + 765ec96 (Aug 2026: 4-op frequency latching, 4-op NEW-bit
  checks) that the Win98 copy has: DOS and Win98 4-op music can differ. Suggested own chat: port both into -fast
  (keep OPL_COMPAT_* switches), prove with testrig/opl3latch (fast_new vs upstream 267ec68, byte-exact).
