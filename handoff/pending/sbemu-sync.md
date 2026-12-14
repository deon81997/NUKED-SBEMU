# sbemu-sync (parallel round upstream-2026-12-14, topic 1)

merge-ready: yes (build clean, QEMU tests PASS, 86Box PII-450 idle A/B = no slowdown; Win98 build untouched)

Branch wip/sbemu-sync-2026-12-14. Upstream crazii/SBEMU d90dd7a + 6a2725c, both taken with fixes (upstream's
versions have real bugs, below). 6e22117/bfcdf0a (MPU-401 intelligent mode) = topic 4 (mpu401-eval), not here.

## What changed
- 856721b gormcb.c wrapper_iret: an IRET-type RMCB now returns its status flags (CF PF AF ZF SF OF, 08D5h) from
  the handler's register structure; IF TF DF IOPL NT still come from the caller's IRET frame, as before.
  Upstream d90dd7a only drops the stock copy (#if 0): then the IRET takes the flags HDPMI stored at callback entry,
  where INT has cleared IF. testrig/cards/iftest.asm (real-mode INT 2Dh AH=0..FF with STI): beta.134 0/256 calls
  back with IF=0, plain d90dd7a 256/256 (with and without QPIEMU) = every game/TSR calling our AMIS int, every sound
  IRQ / INT 1C / INT 28 we serve in real mode would come back with interrupts off. Merged version 0/256.
- main.c MAIN_TSR_InstallationCheck: upstream's "Failed to get %s TSR information" (PROGNAME) + "(the loaded one
  is another version: reboot to load this one)"; same for "Failed to update settings to %s TSR".
- au_cards (6a2725c "several cards of the same type"): aui->card_subindex; pcibios_search_devices(table, key, int*)
  walks (table entry, PCI BIOS index 0..15) so a 2nd card with the SAME id is found (upstream only steps table
  entries with BIOS index 0: 2x ES1370 / 2x AC97 never showed a 2nd card), an id listed twice (sc_oxygen 13F6:8788
  Xonar DG + reference design) is offered once (upstream: same card twice); new pcibios_FindDeviceN.
  au_cards.c retries a driver only when it found its card through the search (PCI_SUBINDEX_FOUND in card_subindex):
  upstream retries ANY detected driver, and NUL always detects -> upstream hangs in /SCL and with /SC past the last
  card (and /SCFM//SCMPU searches). aui reset to initaui between tries. sc_e1371 amplifier_hack lookup keeps its own
  table (upstream passed the ensoniq index into the 4-entry amp table). SBLIVE_close clears SBLIVE_Card only for its
  own card (closing a probed 2nd Audigy kept S/PDIF switching pointed at NULL). Every sc_*.c probe that searches
  passes &aui->card_subindex (cmi cs4281 cs5535 e1370 e1371 ich inthd sbliv sbxfi via82 ymf + au_linux = allegro
  als4000 ctxfi emu10k1x oxygen trident). Audigy / ZS = sc_sbliv.c (same rule). There are no sc_usb* card drivers
  in our tree (USB MIDI/pad/disk are not au_cards); upstream's sc_usbpcm.c stays skipped (beta.133 note).
- One card per driver: numbering and default pick unchanged. Two cards of one driver: /SC numbers now count both
  (QEMU 2x ES1370 + AC97: 1 = ES1370 00:04, 2 = ES1370 00:05, 3 = AC97; beta.134: 1 = ES1370, 2 = AC97).
- Behaviour now visible because CF comes back (was always lost): SBEMU /MOUT:USB1 with USB off says "MIDI output
  not changed: no USB MIDI" (beta.134 wrongly printed "MIDI output: USB MIDI device 2"); a re-run against a
  loaded SBEMU of another options size now stops with the message above instead of reading its options. INT 1C/28/2Dh pass-
  through to the previous handler (same register structure) now returns that handler's status flags, like a JMP
  chain. INT 15h stub already cleared CF itself; INT 21h stub keeps DOS's flags around its callback (pushf/popf).
  RETF-type RMCBs (qemm.c trap, usbdisk, usbredir) unchanged (wrapper_retf never copied flags).

## Tests (this chat's machine)
- Build clean (DJGPP 12.2, andrewwutw v3.4), output/sbemu.exe.
- testrig/cards/cards.sh (new, QEMU): 2x ES1370 + AC97 /SCL new lists 3 (old 2); default picks ES1370 00:04 (old
  same); /SC:2 = ES1370 00:05, /SC:3 = AC97; 2x AC97 /SC:2 = 00:05; /SC:9 quits cleanly old and new (no hang).
- Load + re-run: SBEMU /JOY:0, SBEMU /VOL:7 ("SBEMU is active", settings), SBEMU /MOUT:USB1 (message above) PASS.
- iftest.asm: IF=0 after INT 2Dh 0/256 (beta.134), 256/256 (plain upstream), 0/256 (this), +- QPIEMU.
- testrig/midi/gamecap.sh duke (uhci): 4767 events identical PASS; gamecap.sh rm (real mode, JEMM + QPIEMU; RM.BIN
  made from MILES.TXT: D=0 v, C=1 v, A=2 0, Wn=3 n) 3280 events PASS.
- 86Box P2B-LS PII-450 ES1371, testrig/spdif/smoke86.sh IDLEMTR x2, 3 runs each, alternating:
  old (main 69b2f3d) 1634604/1612045 x3, new 1634565/1634554..1634565 x3 = within 0.003% (no slowdown).
- Win98: none of the changed files are in the Win98 build (grep win98/) -> dbgtest/routetest not needed.

## HANDOFF text to paste
- Upstream SBEMU sync crazii 9df0421..6a2725c (d90dd7a RMCB flags, 6a2725c several cards per driver), both with
  fixes: RMCBs return CF/ZF.. but keep the caller's IF (plain upstream returned IF=0 to every real-mode caller);
  every card of every listed id is offered (2nd ES1370 / AC97 / Audigy now selectable with /SC:N, /SCL lists them),
  no endless loop on NUL in /SCL or /SC past the last card. Rigs: testrig/cards/cards.sh, iftest.asm.

## HWTEST lines
- D810 + P5PE-VM: SBEMU /SCL lists the same cards as before (one line per card); SBEMU loads and plays as before;
  SBEMU re-run with a switch (e.g. /VOL:7) says "SBEMU is active". P5PE-VM (Audigy + onboard AC97): /SC:1 and /SC:2
  each give sound; /SPDIF:1 still switches the Audigy jack.
- Anyone with two cards of one kind (2x PCI cards, onboard HDA + another HDA): SBEMU /SCL shows both, /SC:N picks.

## README news line
- Upstream SBEMU sync: two sound cards of the same kind can be picked with /SC (both listed by /SCL); switch
  errors (e.g. /MOUT to a missing USB MIDI device) are now reported correctly.

## Also touched
- sc55-pack/testrig/cards/cards.sh, sc55-pack/testrig/cards/iftest.asm (new test files).

## Open questions
- Tell crazii: plain d90dd7a returns IF=0 to INT-reached RMCB callers (HDPMI); 6a2725c loops on NUL with /SCL.
- Test downloads: DJGPP v3.4 (andrewwutw), crazii/SBEMU git (/tmp/dl/sbemu-up), pbatard/rufus (FreeDOS kernel);
  stores qemu, 86rig, personal, dos71; apt zstd qemu-system-x86 mtools xvfb openbox xdotool librtmidi6 Qt xcb libs.
