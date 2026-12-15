# SBEMU /U - unload the TSR without rebooting (parallel round features-2026-12-14, topic unload)

Branch `wip/unload-2026-12-14` (from main 423c4b7, beta.135-w98.1). merge-ready: yes (QEMU set + 86Box A/B pass; one
unreproduced stall in the cd case is listed under open questions; usbpad.c give-back comes as a separate patch).

## How it works

`SBEMU /U` (alone; with other options it refuses) finds the resident copy through AMIS ("Crazii  SBEMU   " on
INT 2Dh) and asks it (new AMIS function 0Bh, `UNLOAD_AMIS_CHECK`) whether it can go: CF clear = yes, else a reason
text. Nothing is changed by the check. On yes, /U puts BLASTER back as it was before SBEMU (the resident keeps the old
value; it is removed when there was none) in the primary shell's environment, builds a small DOS block with a fake
PSP + a real-mode stub (testrig/unload/unloadrm.asm, bytes in unload.c), points its own PSP:0Ah (INT 22h) at the stub,
prints the result and exits. DOS then runs the stub, which makes its block the current PSP and calls AMIS 0Ch
(`UNLOAD_AMIS_DO`): the resident checks again (stub block = caller) and, still yes, undoes everything newest first
(table below), frees its DOS memory (every MCB its PSP owns, PSP last), re-bases DJGPP's stub selector onto the
stub's spare 1.25 KB and ends its DPMI client with `_exit(0)` (not `exit()`: stdio's clean-up writes through the
transfer buffer, which lies in DOS memory given back at TSR time). HDPMI drops the client (IDT, RMCBs, LDT,
extended memory) and DOS returns through the fake PSP to where /U was started. Upstream crazii/SBEMU /U (74517bc and
the fixes after it) uses the same fake-PSP trick; the undo list, checks and DOS-side clean-up are ours.

Messages: `SBEMU unloaded: N KB of DOS memory (conventional + upper) and about M KB of extended memory are free
again` + `(the extended memory stays with HDPMI32I for the next DPMI program; HDPMI32I -u gives it back to DOS).`;
`SBEMU was NOT unloaded (nothing changed): <reason>.` (errorlevel 1); `SBEMU is not loaded: nothing to unload.`
(errorlevel 1); an older resident without 0Bh: `the loaded SBEMU is older and cannot be unloaded: reboot`.

Refused (nothing changed) when: Windows runs (2F/1600h); /U is not started from the primary shell (MENU, a shell,
a game running it); a program started under SBEMU still runs (pad-layout EXEC depth > 1); any real-mode vector SBEMU
set no longer points at it and no IBM-ISP handler chains to it (an ISP handler on top is unchained instead); the card
IRQ's protected-mode vector is not SBEMU's; JEMM/QEMM's QPI port-trap callback is not SBEMU's; files are open on, or
the current drive is, one of SBEMU's USB drive letters; a USB keyboard works through SBEMU (the BIOS cannot take
the controllers back without a reboot; see unload-usbstop.patch). A TSR loaded after SBEMU that hooks none of its
vectors does NOT block /U (the pack's own SC55RUN.BAT loads the mouse driver after SBEMU).

## Inventory: what the resident holds, where it is set up, how /U undoes it

Undo order in `MAIN_Unload` (main.c:3691) is top to bottom = newest first.

| Resident thing | Installed at | Undone by |
|---|---|---|
| Sound IRQs (mixing, USB polling) | PIC_UnmaskIRQ main.c:2677 | card IRQ masked first (MAIN_Unload), joystick + key trap (DIAG_KeyTrap main.c:2896) off |
| INT 2Fh redirector (exFAT/NTFS read-only drives) | USBREDIR_Install usbredir.c:554, main.c:2878 | vector back (ISP-aware), USBREDIR_Remove usbredir.c:676: CDS entries back, stub freed |
| USB disk drive letters (block device, DPBs, CDS, LOL+20h) | USBDISK_Install usbdisk.c:543, main.c:2875 | USBDISK_Remove usbdisk.c:698: 710Dh flush+invalidate, AH=0Dh, device out of the NUL chain, DPBs out of the chain, CDS from the copy taken at install, block-device count back, stub freed |
| USB controllers (UHCI/OHCI/EHCI/xHCI schedules, XMS memory, MIDI queue) | USBPAD_Init usbpad.c:4046, main.c:2782 | USBPAD_Shutdown usbpad.c:4157 (SYNC CACHE, MIDI queue sent, controllers stopped, memory freed). BIOS ownership back: not in usbpad.c - handoff/pending/unload-usbstop.patch adds USBPAD_GiveBack (main.c calls it under `#ifdef USBPAD_HAVE_GIVEBACK`). No USB IRQ is hooked (polled from the sound IRQ) |
| INT 15h stub (BIOS joystick C2xx/84h, PS/2 mouse handler C207h in between) | MAIN_HookInt15 main.c:222, 2803/2820 | joystick off, vector back, BIOS C207h ES:BX = the mouse driver's own handler (the stub sat in between), stub freed |
| INT 21h stub (pad layout per EXEC) | MAIN_HookInt21 main.c:342, 2852 | it is running /U's EXEC right now: its "program ended" callback becomes an IRET byte of its own, off, vector back, freed (still intact until that IRET) |
| HDPMI IRQ routing (card IRQ + 5/7/9) + lock | main.c:2655-2676 | HDPMIPT_LockIRQRouting(FALSE), old routed handlers back (as the existing re-run path does) |
| Card protected-mode ISR | DPMI_InstallISR main.c:2635 | PM vector back (HDPMI would restore the IDT anyway on client exit) |
| Card real-mode ISR (RMCB, raw IVT) | DPMI_InstallRealModeISR main.c:2638 | vector back (raw IVT or DPMI 0200h, whichever is ours); RMCB goes with the client |
| IRQ guard (spurious IRQ 7/15 stub, DPMI 0201h) | IRQGUARD_Install irqguard.c:26, main.c:2644 | vector back, IRQGUARD_Forget irqguard.c:103 frees the stub |
| INT 28h (CD-Audio link / flight recorder / DBG link), INT 1Ch (watchdog) | main.c:2694/2709/2724/2730/4052 | vectors back; RMCBs with the client |
| CD-Audio link (uCDD, DOS buffer) | CDLINK_Init cdlink.c:487 (DPMI_DOSMalloc :540), main.c:2688 | CDLINK_Unload cdlink.c:599: shutdown, file closed, DOS buffer freed |
| Sound card (DMA buffers in DOS memory, codec running) | AU_start main.c:2683 | AU_stop + AU_close; DMA buffers swept with SBEMU's DOS blocks |
| Port traps, real mode (JEMM/QEMM QPI: SB, DMA, PIC, OPL, MPU, PC speaker, joystick 201h, keyboard 60h/64h) + QEMM DOS wrapper + QPI callback | QEMM_Install_IOPortTrap qemm.c:189 (wrapper HighMalloc :207), main.c:2384/2505/2561-2566/2745/2798/2833 | QEMM_UninstallAll qemm.c:368 (newest first, each puts the QPI callback chain back), QEMM_Shutdown qemm.c:382 frees the wrapper. Fixed on the way: the old QPI callback was saved swapped (ES/DI) |
| Port traps, protected mode (HDPMI) | HDPMIPT_Install_IOPortTrap hdpmipt.c:205, main.c:2389/2510/2568-2582/2750/2799/2834 | HDPMIPT_UninstallAll hdpmipt.c:484 |
| VESA write-combining (MTRR) | VESAWC_Init vesawc.c:202, main.c:2209 | VESAWC_Unload vesawc.c:252 (MTRR as before, if SBEMU changed it) |
| Card IRQ line in the PIC | PIC_UnmaskIRQ main.c:2677 (mask saved main.c:2620) | that bit back as it was before SBEMU |
| AMIS INT 2Dh + DOS id string | DPMI_InstallRealModeISR main.c:2610, HighMalloc main.c:2613 | last: DOS id freed, vector back |
| SBEMU's own file handles (log, ROM files left open) | DOS JFT of SBEMU's PSP | UNLOAD_CloseHandles (switch PSP, close all, back) |
| DOS memory (PSP, DMA buffers, trace buffer, stubs) | DOS 48h / DPMI 0100h under SBEMU's PSP | UNLOAD_DosOwned(psp, 1): every MCB owned by SBEMU's PSP, PSP last (also UMBs) |
| SC-55 / Munt / SoundFont / OPL / mixer memory, DPMI heap, RMCBs, LDT, IDT | DPMI client (malloc, 0501h) | HDPMI frees them when the client ends (_exit) |
| BLASTER variable | MAIN_SetBlasterEnv main.c:2260 (old value kept) | /U itself: old value back in the primary shell's environment, or removed |
| Environment block | freed at TSR time (dpmi_tsr.c:244) | - |

## Files

Own: main.c, sbemu/unload.c + unload.h (new), qemm.c/.h, hdpmipt.c/.h, irqguard.c/.h, vesawc.c/.h, sbemu/cdlink.c/.h,
sbemu/usbdisk.c/.h, sbemu/usbredir.c/.h, sbemu/dpmi/dpmi_dj2.c + dpmi.h (DPMI_MainDS), testrig/unload/ (new).
Also touched: makefile (one line: sbemu/unload.c in SBEMU_SRC).
Not touched: sbemu/usbpad.c (topic 2) - handoff/pending/unload-usbstop.patch (against main, `git apply --check` OK
on 423c4b7): USBPAD_GiveBack (each controller reset, EHCI CONFIGFLAG + BIOS-owned semaphore back, UHCI LEGSUP back,
xHCI reset; OHCI reset only) + `#define USBPAD_HAVE_GIVEBACK` in usbpad.h. Untested on real hardware; with it the USB
keyboard guard in MAIN_UnloadCheck can be relaxed once a BIOS is seen to take its keyboard back.
QEMU with the patch applied (build not committed): ehci x10 PASS, uhci x10 PASS, uhci x20 PASS; one more uhci x10
run reset the VM once (round 6: right after the reload, during SBDIAG/DSPCHKP/USBDRV the box rebooted, SeaBIOS
"Booting from Floppy..."). Not seen again in 30 later uhci rounds - see the round-6 item under open questions.

## Tests (QEMU 8.2 MS-DOS 7.1 store image, testrig/unload/unload.sh ZIP CASE N)

Image: testrig/menustat/mkimg.sh over the beta.135-w98.1 zip + this branch's sbemu.exe. Each UROUND case: one warm-up
load + /U (SC55.BAT leaves HDPMI32I and the mouse driver resident: not SBEMU's), then N rounds of load -> SBDIAG
(must report) -> DSP reset at 220h from protected mode (DSPCHKP.EXE; + real mode DSPCHK.COM for JEMM) must find the
SB -> SBEMU /U -> the same reset must find none -> MEM "Largest executable" + "Total under 1 MB" + "Extended (XMS)"
equal to the warm-up's. Ends with /U again ("not loaded", errorlevel 1) and HDPMI32I -u.

| Case | Rounds | Result |
|---|---|---|
| base (HIMEM + HDPMI32I) | 20, 3 runs | PASS, ~3.5 s/round; free 580K (594,160 bytes) every round; /U says 5 KB DOS + 33,408 KB ext |
| uhci: Xbox pad (fakepad.py) + USB stick, PIIX3 UHCI, /USBDISK:1 | 20 | PASS: E: readable while loaded (USBDRV /T lists E:-I:), "No USB drive letters" after every /U; 11 KB DOS |
| ehci: ICH9 EHCI + UHCI companions, stick on EHCI, pad on a companion | 20 | PASS |
| sc55: SC-55 ROMs (personal store, mk1-v2.00 booted) + MPU | 20 | PASS |
| cd: CDON + UCDD -mount TEST.CUE before SBEMU (CD-Audio link on) | 20 / 30 / 30 | 1 hang in ~80 rounds (see open questions), else PASS; 15 KB DOS (CD link buffer); M: still readable after the last /U |
| rm: JEMMEX + QPIEMU (SC55JEM.BAT) | 20 | PASS: real-mode DSP reset finds no SB after each /U |
| rmcap: midi/rig.py as gamecap.sh rm with SBEMU /U before RMPLAY | 1 | PASS: fake Uno got 0 MIDI packets (no real-mode trap left) |
| later: HOOK2D.COM hooks INT 2Dh after SBEMU | 1 | PASS: "NOT unloaded (nothing changed): INT 2Dh (AMIS) was hooked after SBEMU by HOOK2D", MEM /C identical before/after, SB still answers |
| XMS | - | used 36.8 MB with SBEMU, 38.5 MB after /U (HDPMI pool, equal every round); after HDPMI32I -u 68K = as at boot |

86Box P2B-LS PII-450 (spdif/smoke86.sh, IDLEMTR x2, old = main 423c4b7 build, alternated x3):
old 1634565/1611994, 1634565/1611994, 1634565/1634554; new 1634539/1634527, 1634539/1611968, 1634539/1611968 ->
no idle change (-0.002 %; the 1612k dip shows in both).

## HANDOFF text (for the root HANDOFF section)

SBEMU /U unloads the resident SBEMU without a reboot: at the DOS prompt, `SBEMU /U` asks the loaded copy (AMIS 0Bh)
and, if nothing hooked its vectors after it and no program it serves still runs, undoes everything newest first
(USB drives and controllers, INT 15h/21h/28h/1Ch/2Fh stubs, IRQ routing + guard, CD link, card, every port trap,
MTRR, PIC bit, AMIS), frees its DOS memory and ends its DPMI client (AMIS 0Ch from a fake-PSP stub, as upstream
74517bc). Prints the KB that came back; the extended memory stays in HDPMI32I's pool until `HDPMI32I -u`. Refuses
(nothing changed) with a reason otherwise, incl. while a USB keyboard works through SBEMU. Rig testrig/unload
(unload.sh: base, uhci, ehci, sc55, cd, rm, later, rmcap). Merge: apply handoff/pending/unload-usbstop.patch to
usbpad.c/.h (topic 2's file) or leave USBPAD_GiveBack out (the #ifdef keeps main.c building either way).

## HWTEST lines

- SBEMU /U (D810 + P5PE-VM, plain DOS, SC55.BAT): play a game, quit, `SBEMU /U` -> "SBEMU unloaded: N KB ...";
  `MEM /C` shows no SBEMU; a game's sound setup finds no Sound Blaster; `C:\SC55\SC55.BAT` again -> music works.
  Repeat 5x: MEM free the same each time. Note what N said.
- SBEMU /U with a USB pad + USB stick (/USBDISK:1): the stick's letter is gone after /U (USBDRV: no USB drive
  letters), the PS/2 keyboard still works; with a USB keyboard /U must refuse (unplug it -> /U works).
- SBEMU /U after SC55JEM.BAT (JEMM + QPIEMU): a real-mode game after /U finds no SB / MPU.
- SBEMU /U with CDON + a mounted image before SBEMU: the CD stays readable after /U.

## README news line

- `SBEMU /U` unloads SBEMU without a reboot (and says how much memory came back); it refuses, changing nothing,
  when another program hooked in after it.

## Open questions

- One stall seen in ~80 cd rounds (+ one unclear base-run timeout at round 13 while an LTO build loaded the box; 0
  in the next 60 base, 80 USB, 20 sc55, 20 rm rounds): after the 6th reload with the CD link on, SBDIAG stopped right
  after its header (CPU in SeaBIOS F000:D32F, real mode). 40 SBDIAG runs without /U did not stall; two later cd x30
  runs (testrig: cdwatch-style, dumps regs + RAM on a 90 s stall) passed. Not reproduced, cause unknown - watch for
  a hang after SBEMU /U + reload on hardware.
  Second sighting, also at the 6th reload (7 loads counting the warm-up): uhci x10 with unload-usbstop.patch
  applied, a reset (triple fault?) right after the load, while SBDIAG / DSPCHKP / USBDRV ran (screen: load text,
  CTMOUSE, then SeaBIOS "Booting from Floppy..."). The next uhci x10 + x20 with the patch passed. Both events fall
  on the 6th reload: a guess worth checking is something left behind per /U inside HDPMI32I (SBEMU exits with
  _exit(0) from inside the AMIS call, i.e. nested in a real-mode-to-PM switch); but base x20 (3x), uhci/ehci/sc55/rm
  x20 never hit it, so it is not every 6th load.

- USB BIOS give-back (unload-usbstop.patch) is best effort and untested on hardware: does the D810 / P5PE-VM BIOS
  take its USB keyboard back after /U (then the USB keyboard refusal can go)? Until then /U refuses with a USB
  keyboard plugged in, and SeaBIOS-style INT 13h USB disks (QEMU shows one as D:) stay dead until a reboot.
- Extended memory: HDPMI keeps the client's memory in its pool (XMS used stays at ~38 MB in QEMU, equal every
  round); `HDPMI32I -u` gives all of it back (checked: 64,316K free again). Should /U run `HDPMI32I -u` itself when
  SC55.BAT loaded HDPMI just for SBEMU? (Not done: other DPMI programs may use that HDPMI.)
- /U from MENU (SC55MENU) is refused (not the primary shell): add a MENU item that quits MENU and runs /U?
- Win98 "Restart in MS-DOS mode" and DOS boxes: /U refuses in a DOS box (Windows running); not tried in
  MS-DOS mode on real hardware.
