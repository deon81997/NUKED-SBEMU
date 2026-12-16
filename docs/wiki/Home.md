<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/title.gif" width="420" alt="NUKED SB-EMU">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-port220.gif" alt="*"> <b><big>~ Welcome to the Wiki ~</big></b>

<i>A Roland Sound Canvas for your DOS games, no MIDI hardware needed</i>

</div>


<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/port220-hello.gif" width="360" alt="Port 220 says hi"> <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-claude.gif" width="110" alt="Claude">

</div>

Back in the day, the best DOS game music came out of a Roland Sound Canvas: a box that cost as much as the rest of
your sound setup put together. **NUKED SB-EMU** puts one inside the PC you already have.

It turns the PCI sound chip in your retro PC into a **Sound Blaster 16 with OPL3 FM and an MPU-401**, so DOS games
find exactly what they expect. The MIDI music then plays through an emulated **Roland SC-55** (Nuked-SC55, running
from your own ROM dumps), a **SoundFont**, an emulated **MT-32 / CM-32L**, or a **real synth** on a USB MIDI
cable.

Along the way it picked up a few more tricks: a virtual CD drive with CD music, USB pads, keyboards, mice and sticks
in plain DOS, a menu (in 3D if you like) and a MIDI player.

> <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/new.gif" alt="*"> **Looking for an AWE32 / AWE64?** That lives in its own edition, [NUKED-SBEMU-AWE](https://github.com/deon81997/NUKED-SBEMU-AWE): the same pack plus an emulated EMU8000 at 620h.

## Newest version: beta.136

<a href="https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.136-usb"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/btn-download.gif" alt="Download"></a> **[NUKED-SB-EMU-1.0.0-beta.136-usb.zip](https://github.com/deon81997/NUKED-SBEMU/releases/tag/v1.0.0-beta.136-usb)** holds the DOS pack and the Windows 98 part. Every change is listed in the [[Changelog]].

`beta.136` brings **cleaner sound effects** (low-rate effects filtered like a real Sound Blaster), SB16 sound in every
sample format and less distortion on Intel AC'97 laptops like the D810; its Windows 98 part is beta.135-w98.1's (the OPL3 fix). beta.135 lets you pick between two sound cards of the same kind (`SBEMU /SCL` lists both, `/SC:N` picks one), reports
switch errors correctly, and brings upstream fixes: the Nuked OPL3 left/right latch fix, uCDD 0.9.5-a4 and SHSUCDX 3.10.
beta.134-w98.1 fixed loud static in Descent in a Windows 98 DOS box. Before that,
beta.134 brought Munt 2.8.6 (the MT-32 / CM-32L needs less CPU), and beta.131 to beta.133 the Audigy speakers and S/PDIF
playing together, S/PDIF on the Audigy 2 ZS, and a batch of fixes from upstream SBEMU (Creative ADPCM, Yamaha YMF hiss,
the SB16 mixer's real 2 dB steps, `/PCS:0`, CPUs without an FPU).

**Which one do I want?** [NUKED-SBEMU](https://github.com/deon81997/NUKED-SBEMU) is the main line (SC-55, MT-32 and
General MIDI). [NUKED-SBEMU-AWE](https://github.com/deon81997/NUKED-SBEMU-AWE) is the same pack with an AWE32 /
AWE64 added. If no game in your collection has an "AWE32" music option, the main line is all you need.

## The five-minute version

```text
  1. Unzip, copy NUKEDSB to the hard disk, run SETUP there (in DOS).
  2. Put your own SC-55 ROM dumps in C:\SC55\ROMS (or use a SoundFont).
  3. Restart in MS-DOS mode, run C:\SC55\MENU (Automatic setup), then C:\SC55\SC55.BAT.
  4. In the game's setup: Sound Blaster Pro at 220 / IRQ 7 / DMA 1, General MIDI at 330.
  5. Windows 98 too? Run SETUP98.BAT and restart Windows.
```

The same, step by step and with the why: [[Quick Start]] for DOS, [[Windows 98]] for Windows.

## Find your way around

| | Page | What's on it |
|:---:|---|---|
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-crate.gif" width="32" alt="*"> | [[Quick Start]] | installing, the first boot, which launcher to use |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-win98.gif" width="32" alt="*"> | [[Windows 98]] | sound in DOS boxes, the "NUKED SB-EMU" MIDI device, the tray icon |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-speaker.gif" width="32" alt="*"> | [[Sound Cards]] | every PCI chip SBEMU can drive, and the Audigy's digital out |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-sc55.gif" width="32" alt="*"> | [[Synths]] | SC-55, MT-32, SoundFonts, USB MIDI, switching between them |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-tower.gif" width="32" alt="*"> | [[How It Works]] | what's inside: diagrams of every part and how they fit together |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-gamepad.gif" width="32" alt="*"> | [[USB]] | pads, keyboard, mouse and USB sticks in plain DOS |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-disc.gif" width="32" alt="*"> | [[CD Images]] | the virtual CD drive and CD music |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-menu.gif" width="32" alt="*"> | [[MENU and Settings]] | the menu, the 3D menu and SETTINGS |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-note.gif" width="32" alt="*"> | [[MIDPLAY]] | the MIDI player |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-bug.gif" width="32" alt="*"> | [[Tools]] | SBDIAG, GAMETEST, JOYTEST, USBTEST, WCSET, BUGREP, P5TEST |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-scroll.gif" width="32" alt="*"> | [[Switch Reference]] | every SBEMU option in one table |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-book.gif" width="32" alt="*"> | [[Troubleshooting]] | fixes, sorted by what you're seeing |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-laptop.gif" width="32" alt="*"> | [[Tested Hardware]] | the real PCs every build is tried on |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-trophy.gif" width="32" alt="*"> | [[FAQ]] | quick answers |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-scroll.gif" width="32" alt="*"> | [[Changelog]] | every release, one line each |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-claude.gif" width="32" alt="*"> | [[Credits]] | who made what |

## Get it

The newest zip is always on the [Releases page](https://github.com/deon81997/NUKED-SBEMU/releases). The pack's `README.TXT` is the
full manual; this wiki is the friendly tour.

<div align="center"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/construction.gif" width="220" alt="Under construction"><br><sub>this wiki is always under construction... please come back soon :-)</sub></div>
