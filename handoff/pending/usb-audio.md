# USB Audio output (parallel round features-2026-12-14, topic chat "usb-audio")

merge-ready: yes - every QEMU test in the task passes on UHCI, OHCI, EHCI+companions and xHCI (tone pitch/level,
60 s gap-free, pad + fake Uno + audio on one controller, unplug/replug, /SCL unchanged without the device); 86Box
smoke86 and QEMU idle counts show no change when the card is not selected; no main.c change. Real hardware untested
(HWTEST lines below).

## Design (written before the code)

### The clock: the host controller's own interrupt is the "card IRQ"
SBEMU mixes in the sound card's interrupt (MAIN_Interrupt: `samples = AU_cardbuf_space()`, then AU_writedata) and
polls the whole USB stack from the same interrupt (VJOY_Tick -> USBPAD_Poll). A USB DAC has no IRQ of its own, so
the USB audio "card" reports the PCI interrupt line of the host controller the device is on as `aui.card_irq`
(and that controller as `aui.card_pci_dev`), and main.c installs its ISR there exactly as for a PCI card (ELCR
level mode, PCI interrupt-disable bit cleared, chained for shared lines). No main.c hook is needed.

Why not the PIT: IRQ 0 is refused as a card IRQ by main.c (and 8 = RTC too), games reprogram the PIT and SBEMU's
virtual timer (MAIN_TimerReplay) already lives on it; it would need a main.c change and would tie the mixer to a
clock that is not the device's.

Only ONE interrupt source is switched on, on ONE controller (the one the DAC is on); every other controller and
every other interrupt reason stays off, so the stack stays a polled stack as LESSONS asks:
- UHCI: USBINTR = IOC + timeout/CRC (an iso TD every 4th frame has IOC); LEGSUP = 2000h (PIRQ on, SMI still off).
- OHCI: HcInterruptEnable = MIE + WDH; every 4th iso TD has DelayInterrupt 0, all other TDs of the stack keep DI 7.
- xHCI: interrupter 0 IE + USBCMD.INTE, IMOD 4 ms (merges pad / disk events into the same ~250 Hz beat), and
  USBCMD.EWE (an MFINDEX Wrap Event every 2.048 s: a safety beat, so the interrupt can never stop for good).
- EHCI: not a stream controller: full-speed DACs on an EHCI with companions are on the companion (UHCI/OHCI);
  behind a USB 2.0 hub or on an EHCI without companions (siTD / iTD) = "not supported" in this round.
irq_routine = read status, acknowledge only our bit, return 1 if it was set (safe, no other work): main.c chains
everything else to the previous handler as for any shared PCI IRQ.

Beat: one IOC every 4 USB frames = an interrupt every 4 ms (250/s, like ICH AC'97 at ~300/s, LESSONS "QEMU
timing"). card_samples_per_int = rate * 4 / 1000.

### One schedule, bounded waits (pads, USB MIDI and USB disk on the same controller)
- The iso stream is part of the controller's existing schedule, never a second owner of it:
  UHCI: frame list entry -> iso TD (one per frame) -> the existing pipe QH chain (pads, MIDI, control);
  OHCI: last pipe ED's NextED -> iso OUT ED (+ feedback IN ED), periodic list only (spec: iso after interrupt EDs);
  xHCI: its own transfer ring per endpoint, Configure Endpoint adds only the iso DCIs.
- Iso service (retire done TDs, copy the next packets in, keep 12 frames queued) runs in the card interrupt itself
  (USBAUD_Irq -> USBPAD_IsoService when the interrupt is ours; on xHCI after draining the event ring), from
  USBPAD_Poll and from the disk "light step" (an interrupt during a synchronous USB disk transfer), never from
  PollLight (game port reads). (Found in testing: running it only from writedata starves the queue, because
  SBEMU's mixer skips writedata while the ring looks full - OHCI/xHCI then ran dry after 0.4 s.) It never waits: it looks at TD status words and the frame counter only. If the
  interrupt was late (cli game, long disk request) it re-syncs the queue to frame+2 and counts the gap.
- Control transfers (SET_INTERFACE, SET_CUR rate, feature unit unmute) are done once at enumeration with the
  stack's own bounded control path (same as pads / MIDI).
- When SBEMU /JOY is off nobody else polls USB: the card's writedata (end of MAIN_Interrupt) runs USBPAD_Poll if no
  poll happened since the last interrupt; with /JOY on, VJOY_Tick's poll does it (counter compare, no double poll).
- USBPAD_Init becomes re-entrant: the USB audio card initialises the stack at AU_init (before main.c's /JOY init),
  main.c's later USBPAD_Init adds its flags (keyboard / mouse / disk / MIDI) and re-enumerates ports left unused,
  without resetting controllers; USBPAD_Shutdown is reference counted (card close + main.c's).

### Card selection: opt-in only
New au_cards entry "USB Audio" (last in the table, so no other card's /SC number moves). Its card_detect returns 0
unless /SCL lists cards (TESTCARD) or /SC:N names exactly its index: autodetect never reaches the USB stack.
/SCL prints `N: USB Audio: <product> (<vid:pid>) on <HC> port <p>, <rates>`; without a device nothing is printed.

### Rate, format, sync type
- Alt setting: Format Type I PCM, 2 channels, 16 bit (2-byte subframe), iso OUT. Rates: discrete list or range.
- Mixer rate = the rate SBEMU asks for (/R) if the device has it, else 44100, 48000, 32000, 22050 (first offered),
  so SBEMU mixes straight at the device rate (no second resampler). SET_CUR SAMPLING_FREQ to the endpoint
  when the class endpoint says it has the control (stall ignored: fixed-rate devices).
- Packet sizes: a Q16 accumulator per frame (44.1 kHz = 44,44,...,45). Adaptive / synchronous endpoints: nominal.
  Asynchronous with an explicit feedback endpoint (bSynchAddress): an iso IN TD every 2^bRefresh frames (max 16),
  10.14 (full speed) or 16.16 value, accepted within +-12.5 % of nominal, replaces the nominal increment.
  Asynchronous without feedback endpoint (implicit feedback): played as adaptive (open question).
- Feature units on the path to the output terminal: mute off, volume 0 dB (stalls ignored); a sidetone path
  (input terminal straight to an output) is left alone.

### Underrun = silence
The card's DMA buffer (32 ms ring) is filled by SBEMU's mixer; the iso service copies out of it only what the mixer
already wrote (between its read position and card_dmalastput) and pads the rest of the packet with zeros. The
ring is consumed at the device rate even while the device is unplugged (zeros on the bus to the old address on
UHCI/OHCI; frame counter on xHCI), so the emulated SB keeps its DMA pace and games do not hang.

### Hot-plug
Unplug: stream detached, silence, beat kept. UHCI: the iso TDs keep going (to nobody) and stay the beat. OHCI: the
iso ED is skipped and the SOF interrupt (every frame) is the beat. xHCI: a gone device's TRBs give no events, so in
the interrupt the stream's root port PORTSC.CCS is checked and on 0 the stream detaches at once and a NOOP command
per interrupt (IMOD 4 ms) is the beat; EWE (2 s) restarts it if anything is lost. Re-plug on the same controller
with the same rate: stream resumes (SET_INTERFACE, rate, unmute, iso endpoint again). Another controller or a
device without the running rate: "not used" line in the trace, silence (re-run SBEMU).

## Files
Own: sc55-pack/sbemu/usbpad.c/.h (iso streams on UHCI/OHCI/xHCI, audio class hooks, re-entrant init, DevControl /
DevInfo), new sc55-pack/sbemu/usbaudio.c/.h (UAC1 class side), new sc55-pack/mpxplay/au_cards/sc_usbaud.c (the card),
new sc55-pack/testrig/usbaudio/ (ua.py, uawav.py, uagamecap.py, cpu.sh, uatest.c, uatone.c, build-uatest.sh).
Also touched: sc55-pack/mpxplay/au_cards/au_cards.c (extern + one table entry, SBEMU builds only, last in the
table), sc55-pack/makefile (sc_usbaud.c in CARDS_SRC, sbemu/usbaudio.c in SBEMU_SRC). main.c: not touched, no patch
needed.

Changes to the existing USB stack that every user gets (audio not selected): USBPAD_Init re-entrant (second call
merges flags, refcounted Shutdown); config descriptors up to 496 bytes are read (USB MIDI copy still capped at
400); wait_us calls iso_tick (returns at once without a stream); x_events: a command completion counts as x_cmd's
only while x_cmd waits (before, a later command in the same ring slot could be taken for it - only matters with
the NOOP beat, but it is a real bug). Tests below show no change for pads / USB MIDI / AC'97.

## Bugs found by the tests (fixed)
- xHCI Isoch TRB type was 20 (= a command type): QEMU sent 0-byte packets. Now 5.
- Queue refilled only in writedata: SBEMU's mixer skips writedata while the ring looks full -> OHCI / xHCI ran dry
  after 0.4 s. Now refilled in the card interrupt (USBAUD_Irq -> USBPAD_IsoService), xHCI events drained there.
- xHCI unplug: no events from a gone device = no interrupt = the stack never noticed (detach waited for the next
  port event). Now PORTSC.CCS in the interrupt + EWE safety beat + the x_cmd slot fix above.

## Tests (QEMU 8.2.2, FreeDOS + JEMMEX + HDPMI32I, `-device usb-audio` 48 kHz adaptive, `-audiodev wav`)
| Test | UHCI | OHCI | EHCI+UHCI companions | xHCI |
|---|---|---|---|---|
| /SCL with AC'97 + device: "2: USB Audio: QEMU USB Audio (46F4:0002) on <HC> port n, 48000 Hz" | PASS | PASS | PASS | PASS |
| SBEMU /SC:2 + SBDIAG TONE 5: L/R/B 1 kHz (999.74 Hz), -30.7 dBFS each side, no gaps | PASS | PASS | PASS | PASS |
| SBDIAG TONE 20 = 60 s of tone, gap-free (5 ms windows, > 20 dB drop = gap) | PASS | PASS | PASS | PASS |
| uagamecap miles: USB pad + fake Uno + usb-audio on ONE controller, MPUPLAY x4 while UATONE plays: midicap 13120 events byte-exact + 36 s gap-free tone | PASS | PASS (FAKEMIDI_PACE=0) | PASS | PASS |
| unplug at 30 s / replug at 40 s during TONE 20: SBDIAG finishes (no hang), playback resumes after replug | PASS | PASS | PASS | PASS |
| uatest (polled, no SBEMU): 6 s sine, 0 errors/late/resyncs | PASS | PASS | - | PASS |
- /SCL without the device: OUT.TXT byte-identical old (main 423c4b7) vs new (md5 e836ebe1...): "1: ICH" only.
- OHCI + paced fake Uno: QEMU asserts in usb_cancel_packet (hw/usb/core.c:520) with or without USB audio (plain
  gamecap.sh miles ohci on this build, audio not selected, same assert) = the known QEMU OHCI/usb-redir limit
  (testrig/midi README: ohci only with FAKEMIDI_PACE=0).
- Level: the stream copies the mixer's ring bytes unchanged (0 dB feature unit); both sides -30.7 dBFS = SBDIAG's
  OPL tone as mixed. The pitch is exact (999.74 Hz = the OPL's 1 kHz note), i.e. 48000 frames/s go out.
- CPU from QEMU instruction counts (testrig/usbaudio/cpu.sh: -icount shift=5 = 32 ns per instruction = 31.25 MIPS
  virtual; IDLEMTR loops per BIOS tick, none = 142990):
  | run (UHCI; xHCI the same within 0.05 %) | loops/tick | CPU | instructions/s |
  |---|---|---|---|
  | SBEMU main (old) /SC:1 AC'97 + OPL tone | 142690 | 0.21 % | 66 k |
  | SBEMU this branch /SC:1 AC'97 + OPL tone | 142688 | 0.21 % | 66 k (= old: no change when not selected) |
  | this branch /SC:2 USB audio, no sound | 135460 | 5.27 % | 1.65 M |
  | this branch /SC:2 USB audio + OPL tone (48 kHz) | 99430 | 30.5 % | 9.5 M |
  The USB code itself (uatest, same -icount, per 4 ms interrupt): ack + refill 590 instructions on UHCI, 1800 on
  xHCI, full USBPAD_Poll 500 = 0.3-0.6 M instructions/s, about 0.1 % of a 450 MIPS Pentium II. The rest is SBEMU's
  own mixer + OPL at 48 kHz, which any card at 48 kHz pays (QEMU's AC'97 / ES1370 cannot be the reference here:
  with -icount their DMA is paced by the audio backend and stalls - an ES1370 WAV had 4.5 s of a 20 s run - so
  their rows only show the idle cost). An IOC every 8 ms instead of 4 saved only 1.6 points (per-interrupt overhead
  is not the cost), so 4 ms stays.
- 86Box P2B-LS PII-450 ES1371 smoke86 (testrig/spdif/smoke86.sh) old (main 423c4b7) / new alternated, 6 rounds x 2
  IDLEMTR each (n=12 per build), USB audio not selected: the same two levels in both builds (high 1634565 old /
  1634587 new, low 1612006 / 1612028 = a tick-phase step); new low 5/12, old 3/12 (chance at n=12); means 1628925
  old / 1625188 new. No change (none of the new code runs unless /SC:N or /SCL names the USB card). SBDIAG SPDIF
  CARD=none on all runs.
- Plain gamecap.sh miles (USB MIDI, no USB audio) on this build: uhci PASS, xhci PASS.

## HANDOFF text (for the merge chat)
### USB Audio output (topic usb-audio, wip/usb-audio-2026-12-14)
New sound "card" `USB Audio` (mpxplay/au_cards/sc_usbaud.c + sbemu/usbaudio.c, iso streams in sbemu/usbpad.c): a USB
Audio Class 1.0 DAC or headset (16-bit stereo PCM, 48/44.1/32/22.05 kHz) plays SBEMU's whole mix. Opt-in only: last
in the card table, detected only for /SCL and /SC:N with its own number, so autodetect and every other card's number
are unchanged. Card IRQ = the PCI interrupt of the USB controller the device is on (UHCI IOC / OHCI WDH / xHCI
interrupter, one interrupt every 4 ms; nothing else on the controller raises one); the iso queue (12 frames) is
refilled in that interrupt; pads, USB MIDI and USB disk on the same controller share the one schedule. EHCI: a
full-speed device is served by the companion UHCI/OHCI; behind a USB 2.0 hub (EHCI split iso) = "not supported".
Async devices with a feedback endpoint follow it; adaptive/sync = nominal packet sizes. Unplug = silence (the
emulated SB keeps its pace), replug on the same controller = sound again. Rig: testrig/usbaudio (README in ua.py:
ua.py HC 'SBEMU /SC:2|SBDIAG TONE 20' 100 --ac97, uawav.py, uagamecap.py, cpu.sh, uatest). No main.c change.

## HWTEST lines (proposed)
[ ] beta.136 USB audio output (a USB DAC or USB headset; P5PE-VM NEC USB card AND D810):
    1. Plug the DAC/headset into a port of the PC (P5PE-VM: a port of the NEC card; D810: a port of the
       laptop, not a USB 2.0 hub). SBEMU /SCL: the list ends with "N: USB Audio: <its name> ... Hz".
       Unplugged: the list is as before.
    2. SBEMU /SC:N (that N), then SBDIAG TONE 5: 1 kHz left, right, both, clean, no crackle.
    3. A game with digital sound + music (Duke 3D, Doom) for 5 minutes: sound like the PCI card, no drop-outs.
    4. With a USB pad (SBEMU /SC:N /JOY:1) on the same USB card: the pad works in the game while sound plays.
    5. Pull the DAC out during the game: silence, the game goes on; plug it back in: sound again.
    Send: pass/fail per step, which PC, the DAC's name from /SCL (and SBDETAIL.TXT if anything failed).

## README news line (proposed)
**USB sound out.** A USB DAC or USB headset can now be SBEMU's sound card: `SBEMU /SCL` lists it as
"USB Audio: <name>", `SBEMU /SC:N` uses it (it is never picked on its own, so nothing changes if you do not ask
for it). It works on UHCI, OHCI and xHCI ports (and EHCI ports with their USB 1.1 companions), next to a USB pad,
USB MIDI or a USB disk on the same controller. Unplug = silence, plug back in = sound.

## Open questions
- Real hardware untested (QEMU only; 86Box has no USB audio). The NEC uPD720101 OHCI (P5PE-VM) may not pick up iso
  TDs appended at the ED tail while it runs (spec allows it; some OHCIs cache the TailP) - HWTEST step 2 tells.
- QEMU ignores xHCI IMOD: while a device is unplugged the NOOP beat then runs at ~36 k interrupts/s in QEMU (SBEMU
  stays usable, SBDIAG finishes); real xHCIs pace it at 4 ms. A timer-based beat would need the PIT (main.c).
- Implicit-feedback async devices (no feedback endpoint) are played as adaptive: may drift / click every few
  seconds on such a device. Feedback endpoint path is written but QEMU's device is adaptive: untested.
- A device behind a USB 1.1 hub on xHCI: unplugging only the device (hub stays) is noticed by the stack's poll in
  the next interrupt that still comes (EWE, <= 2 s), not at once.
- EHCI siTD/iTD (USB 2.0 hub, high-speed devices, USB Audio 2.0) not done; /SCL on a PC with USB keyboard legacy:
  /SCL takes the controllers from the BIOS like /JOY does (keyboard back after reboot).
- Volume: no mixer control (SBEMU /VOL scales the mix; the device's feature unit is set to 0 dB, unmuted).
- Merge with topic "unload" (/U): USBPAD_Init is now re-entrant and USBPAD_Shutdown reference counted. The USB stack
  is really stopped only after BOTH users let go: AU_close (USB audio card -> USBAUD_Close) and main.c's /JOY
  shutdown. /U must call both (it already calls AU_close and USBPAD_Shutdown on its path, line ~1756/1773 of main.c);
  if /U stops USB some other way, it needs USBPAD_IsoStop first (the controller's interrupt is the card IRQ).
