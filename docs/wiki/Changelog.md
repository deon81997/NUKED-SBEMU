<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-scroll.gif" alt="*"> <b><big>~ Changelog ~</big></b>

<i>Every release, one line each</i>

</div>

Newest first. Each version links to its GitHub release (zip + notes); the full story is in the README's "What's New" and the release notes.

`beta.NN` = DOS pack release; `beta.NN-w98.M` = Windows 98 part release on top of DOS beta.NN. The AWE32 / AWE64 line has [its own changelog](https://github.com/deon81997/NUKED-SBEMU-AWE/wiki/Changelog).

| Release | Date | What's new |
|---|---|---|
| [beta.136](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.136-usb) | 2026-12-16 | Low-rate sound effects (Descent, Duke 3D) low-passed like a real Sound Blaster instead of harsh mirror images (`/VSBLPF`); SB16 signed 8-bit / unsigned 16-bit sound plays right; Intel AC'97 PCM gain 0 dB instead of +12 dB (`/ICHPCM`). Windows 98 part = beta.135-w98.1. |
| [beta.135-w98.1](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.135-w98.1-usb) | 2026-12-14 | Windows 98 part: SC55W gets the Nuked OPL3 left/right latch fix too (same as DOS beta.135). |
| [beta.135](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.135-usb) | 2026-12-14 | Two cards of the same kind can be picked with `/SC:N` (`/SCL` lists both); switch errors reported right; Nuked OPL3 left/right latch fix from upstream (DOS); uCDD 0.9.5-a4 + SHSUCDX 3.10. Windows 98 part = beta.134-w98.1. |
| [beta.134-w98.1](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.134-w98.1-usb) | 2026-11-29 | No more loud static in Descent in a Windows 98 DOS box (SC55W.VXD reloads the DMA buffer like a real 8237). |
| [beta.134](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.134-usb) | 2026-11-27 | Munt 2.8.6: the MT-32 / CM-32L needs less CPU (44% instead of 49% of real time on a Pentium II 450). |
| [beta.133](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.133-usb) | 2026-11-27 | Fixes from upstream SBEMU: Creative ADPCM, Yamaha YMF hiss, the SB16 mixer's 2 dB steps, `/PCS:0`, CPUs without an FPU. |
| [beta.132](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.132-usb) | 2026-11-21 | S/PDIF out on the Audigy 2 ZS. |
| [beta.131](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.131-usb) | 2026-11-18 | Speakers and S/PDIF at the same time on the Audigy. |
| [beta.130-w98.10](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.130-w98.10-usb) | 2026-11-17 | The Windows 98 debug link costs nothing, even when it is on. |
| [beta.130-w98.9](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.130-w98.9-usb) | 2026-11-17 | Watch Windows 98 live over a serial cable too. |
| [beta.130-w98.8](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.130-w98.8-usb) | 2026-11-16 | Windows 98 catches up with DOS. |
| [beta.130](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.130-usb) | 2026-11-15 | No more stuck right arrow in Duke 3D. |
| [beta.129](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.129-usb) | 2026-11-15 | No more loud blast when you switch MIDI output. |
| [beta.128](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.128-usb) | 2026-11-15 | See what your USB MIDI cable is doing. |
| [beta.127](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.127-usb) | 2026-11-15 | Watch SBEMU live over a serial cable. |
| [beta.126](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.126-usb) | 2026-11-15 | Digital out on the Sound Blaster Audigy. |
| [beta.125](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.125-usb) | 2026-11-14 | No more random key presses in games. |
| [beta.124](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.124-usb) | 2026-11-14 | Faster VESA games. |
| [beta.123](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.123-usb) | 2026-11-14 | Switch MIDI output without a restart. |
| [beta.122](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.122-usb) | 2026-11-14 | USB MIDI plays the right notes. |
| [beta.121](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.121-usb) | 2026-11-14 | Faster 3D pictures. |
| [beta.120](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.120-usb) | 2026-11-14 | No more freeze with SATA in Enhanced mode. |
| [beta.119](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.119-usb) | 2026-11-14 | No more freeze with an Audigy. |
| [beta.118](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.118-usb) | 2026-11-14 | MENU knows when SBEMU is loaded. |
| [beta.117](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.117-usb) | 2026-11-14 | Disc swaps show at once. |
| [beta.116](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.116-usb) | 2026-11-14 | Every program tells you its version. |
| [beta.115](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.115-usb) | 2026-11-14 | CD music just works, and SBEMU can't go silent anymore. |
| [beta.114](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.114-usb) | 2026-11-13 | A USB MIDI cable can no longer freeze your PC. |
| [beta.113](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.113-usb) | 2026-11-13 | MENU in 3D everywhere, plus bug-hunt fixes. |
| [beta.112](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.112-usb) | 2026-11-13 | USB sticks on USB 3 ports, and sticks plugged in later get every letter. |
| [beta.111](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.111-usb) | 2026-11-13 | Every menu entry checked, install and uninstall leave no trace. |
| [beta.99](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.99-usb) | 2026-11-13 | MIDPLAY's 3D view gets looks, themes and players. |
| [beta.110](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.110-usb) | 2026-11-13 | Two USB 2.0 controllers at once. |
| [beta.109](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.109-usb) | 2026-11-13 | Cleaner SC-55 sound at every output rate. |
| [beta.108](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.108-usb) | 2026-11-13 | Your real synth over USB. |
| [beta.107](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.107-usb) | 2026-11-13 | Checked in Windows 98 and MS-DOS 7.1. |
| [beta.106](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.106-usb) | 2026-11-13 | SBEMU gets a flight recorder. |
| [beta.105](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.105-usb) | 2026-11-13 | Pick your MIDI port in MIDPLAY. |
| [beta.104](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.104-usb) | 2026-11-13 | A checklist for real PCs. |
| [beta.103](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.103-usb) | 2026-11-13 | Music first on small PCs. |
| [beta.102](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.102-usb) | 2026-11-13 | USB keyboard and mouse: safer in the 3D screens. |
| [beta.101](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.101-usb) | 2026-11-13 | MIDPLAY plays game music and gets new tricks. |
| [beta.100](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.100-usb) | 2026-11-13 | MIDPLAY's 3D view, rock solid. |
| [beta.98](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.98-usb) | 2026-11-12 | USB sticks after "Restart in MS-DOS mode". |
| [beta.97](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.97-usb) | 2026-11-12 | USB sticks, the easy way. |
| [beta.96](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.96-usb) | 2026-11-12 | MIDPLAY in any screen mode. |
| [beta.95](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.95-usb) | 2026-11-11 | USB drives stay put. |
| [beta.94](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.94-usb) | 2026-11-11 | USB sticks get a DOS drive letter. |
| [beta.93](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.93-usb) | 2026-11-11 | USB sticks, first step. |
| [beta.92](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.92-usb) | 2026-11-11 | An empty CD drive no longer freezes the PC. |
| [beta.91-w98.7](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.91-w98.7-usb) | 2026-11-10 | Windows 98 to DOS, cleaned up. |
| [beta.91](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.91-usb) | 2026-11-10 | CD games from MENU find the right disc. |
| [beta.90-w98.6](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.90-w98.6-usb) | 2026-11-10 | Windows 98 catches up with DOS. |
| [beta.89-w98.5](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.89-w98.5-usb) | 2026-11-10 | Blood sounds right in Windows 98. |
| [beta.89](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.89-usb) | 2026-11-10 | The SC-55 needs 11-14% less CPU, same sound bit for bit. |
| [beta.88](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.88-usb) | 2026-11-10 | The 3D menus get a 90s glow-up. |
| [beta.87](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.87-usb) | 2026-11-10 | Cleaner 3D screens. |
| [beta.86](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.86-usb) | 2026-11-10 | Snappier 3D menus, and the version on screen. |
| [beta.85](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.85-usb) | 2026-11-10 | MIDPLAY's 3D view, 3x smoother. |
| [beta.84](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.84-usb) | 2026-11-10 | A hidden bug squashed: 3D games and SBEMU get along. |
| [beta.83](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.83-usb) | 2026-11-10 | MIDPLAY, the MIDI player, made over. |
| [beta.82](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.82-usb) | 2026-11-10 | Virtual CDs work like a real disc. |
| [beta.81-w98.4](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.81-w98.4-usb) | 2026-11-10 | Lighter on your CPU. |
| [beta.80-w98.3](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.80-w98.3-usb) | 2026-11-10 | Joysticks EVERYWHERE in Windows 98. |
| [beta.80](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.80-usb) | 2026-11-09 | Hold the button, the key repeats. |
| [beta.79](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.79-usb) | 2026-11-09 | Your pad presses the keys in plain DOS too. |
| [beta.78](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.78-usb) | 2026-11-09 | The USB mouse behaves. |
| [beta.77-w98.2](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.77-w98.2-usb) | 2026-11-09 | Your pad presses the keys. |
| [beta.77](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.77-usb) | 2026-11-09 | SETTINGS, CD images and GAMETEST in 3D. |
| [beta.76-w98.1](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.76-w98.1-usb) | 2026-11-09 | Xbox 360 pads in Windows 98. |
| [beta.76](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.76-usb) | 2026-11-09 | USB mouse works next to the touchpad without JEMM |
| [beta.75](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.75-usb) | 2026-11-09 | Joysticks in DOS boxes. |
| [beta.74](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.74-usb) | 2026-11-09 | Windows 98 part - faster SC-55 core, CPU credit, boot delay, freeze guard |
| [beta.73](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.73-usb) | 2026-11-09 | SBEMU starts twice as fast, ROM cache and start-screen fixes |
| [beta.72](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.72-usb) | 2026-11-09 | F3 style in every program, MIDPLAY 3D view |
| [beta.71](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.71-usb) | 2026-11-09 | CUE images can be unmounted (uCDD guard fix) |
| [beta.70](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.70-usb) | 2026-11-09 | bug sweep fixes (MIDPLAY redraw, menu text, tuner, TIMETEST) |
| [beta.69](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.69-usb) | 2026-11-09 | SC-55 core ~20% faster, bit-exact |
| [beta.68](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.68-usb) | 2026-11-09 | SC-55 keeps at most 60% of the CPU on PCs too slow for it |
| [beta.67](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.67-usb) | 2026-11-09 | USBTEST will not start while SBEMU is loaded (both on the same USB controllers crashed the P5PE-VM) |
| [beta.66](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.66-usb) | 2026-11-09 | the NEC fallback no longer waits inside the sound interrupt (two-stage re-arm) - fixes the lock in SBEMU on the P5PE-VM |
| [beta.65](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.65-usb) | 2026-11-09 | each piece after USB start-up logged as a step; USB polling from the sound interrupt switched on last, with a 1 s check |
| [beta.64](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.64-usb) | 2026-11-08 | SBEMU writes the USB steps into SBDETAIL as they happen (find the hang in /JOY on the NEC card) |
| [beta.63](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.63-usb) | 2026-11-08 | OHCI controllers that lose tail-appended TDs (NEC uPD720101) are detected and get every IN transfer by an ED rewrite |
| [beta.62](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.62-usb) | 2026-11-08 | USBTEST dumps the IN pipes as the controller sees them (5 s, 20 s, D) and can restart them (R) - NEC delivers one report per pipe |
| [beta.61](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.61-usb) | 2026-11-08 | real OHCIs try the split SET_ADDRESS first, so the 360 pad on the NEC card is found within SBEMU's start-up |
| [beta.60](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.60-usb) | 2026-11-08 | Xbox 360 wired pads get the vendor init read (Linux xpad_start_xbox_360) - real pads sent no input reports |
| [beta.59](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.59-usb) | 2026-11-08 | OHCI BIOS handoff as Linux does it, legacy keyboard emulation switched off; USBTEST can always be left (Esc from the KBC, 2-minute auto close) |
| [beta.58](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.58-usb) | 2026-11-08 | CD-Audio plays - image reads moved out of the sound interrupt (after EOI, and INT 28h at the prompt); no more hang with a card on IRQ 9-11 |
| [beta.57](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.57-usb) | 2026-11-08 | OHCI enumeration experiments per try (second control ED, split SET_ADDRESS) with a fuller trace, for the NEC uPD720101 + wired 360 pad |
| [beta.56](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.56-usb) | 2026-11-08 | usb zip: SBEMU.EXE rebuilt with its version string |
| [beta.55](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.55-usb) | 2026-11-08 | OHCI root ports enumerate in the Windows order (GET_DESCRIPTOR 64, second reset, SET_ADDRESS) for the wired 360 pad on the NEC uPD720101 |
| [beta.54](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.54-usb) | 2026-11-08 | sound card IRQ in level mode (ELCR), check that card interrupts arrive before going resident, log ELCR / ICH PIRQ routing |
| [beta.53](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.53-usb) | 2026-11-08 | usb zip: add the main-only pack files the branch zip lacked (FILES\MOUSE / CuteMouse, current SETUP, SC55RUN, BUGREP, DOWNLOADS) |
| [beta.52](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.52-usb) | 2026-11-08 | optional 3D menu, test programs (JOYTEST, KMTEST, MPUTEST, USBTEST, TIMETEST) and MIDPLAY in the menu style |
| [beta.51](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.51-usb) | 2026-11-08 | fix freeze after Windows 98 'Restart in MS-DOS mode' (sound chip IRQ line 0 -> PCI BIOS routes a real IRQ); CDPLAY.COM play-range fix |
| [beta.50](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.50-usb) | 2026-11-08 | SBEMU runs on Pentium-class CPUs again (OPL3 built i586, SC-55/MT-32 need CMOV), live /JOYMODE, 86Box test rig |
| [beta.48](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.48-usb) | 2026-11-08 | SBEMU16 + HDPMI16I for 16-bit protected-mode games (Jazz Jackrabbit), SC55J16.BAT |
| [beta.47](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.47-usb) | 2026-11-07 | fix pad input stopping on real UHCI (D810), run UHCIs only when needed |
| [beta.46](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.46-usb) | 2026-11-07 | Mouse driver: CuteMouse 2.1b4 included and loaded after SBEMU (MOUSE\MOUSE.BAT, switchable to MS MOUSE.COM); beta.45-usb zip refreshed |
| [beta.45](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.45-usb) | 2026-11-07 | USB keyboard and mouse, two Xbox 360 pads at once |
| [beta.44](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.44-usb) | 2026-11-07 | USB pad works on real hardware (D810, ICH6 UHCI) |
| [beta.43](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.43-usb) | 2026-11-07 | USB pad: real-hardware review, hot-plug fixes, USBTEST |
| [beta.42](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.42-usb) | 2026-11-07 | USB pad: every controller kind (UHCI, OHCI, EHCI, xHCI) + hubs |
| [beta.41](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.41-usb) | 2026-11-07 | USB pad: OHCI controllers (NEC uPD720100/720101 PCI cards) |
| [beta.40](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.40-usb) | 2026-11-07 | USB Xbox 360 pad as the gameport joystick (/JOY) |
| [beta.39](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.39) | 2026-11-07 | tools find SBEMU's MPU-401 on any port, MPU reset drops unread reports, settings apply to a loaded SBEMU, GAMETEST sets games to SBEMU's port/IRQ/DMA |
| [beta.38](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.38) | 2026-11-06 | SBEMU picks a free IRQ instead of quitting, installer ignores unusable BLASTER values, menu shows why SBEMU didn't load |
