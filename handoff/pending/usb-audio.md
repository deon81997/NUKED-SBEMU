# USB Audio output (parallel round features-2026-12-14, topic chat "usb-audio")

merge-ready: TBD (filled in at the end)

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
- xHCI: interrupter 0 IE + USBCMD.INTE, IMOD 4 ms (merges pad / disk events into the same ~250 Hz beat).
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
- Iso service (retire done TDs, copy the next packets in, keep 12 frames queued) runs from USBPAD_Poll (the card
  interrupt) and from the disk "light step" (an interrupt during a synchronous USB disk transfer), never from
  PollLight (game port reads). It never waits: it looks at TD status words and the frame counter only. If the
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
Unplug: stream detached, silence, beat kept (UHCI/OHCI: TDs keep going; xHCI: the iso IOC beat is gone, so a NOOP
command per service + IMOD 4 ms gives the beat). Re-plug on the same controller with the same rate: stream resumes.
Another controller or a device without the running rate: "not used" line in the trace, silence (re-run SBEMU).
