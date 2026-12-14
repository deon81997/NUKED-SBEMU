# mpu401-eval (round upstream-2026-12-14, topic 4) - EVALUATE ONLY

merge-ready: notes only (no code change: new files under sc55-pack/testrig/mpu401eval/ + this note; main.c / sbemu/ untouched)

Upstream crazii/SBEMU bfcdf0a + 6e22117 (Plombo, PR #229): sbemu/mpu401.c (789 lines, DOSBox mpu401.cpp port) in front
of the old UART path; main.c: /MINT (intelligent on, default 1), /MIRQ (default 9), MPU401_Update(samples) +
MPU401_SetSampleRate + IRQ invoke in the sound interrupt, MPU401_Init on load and on TSR re-run.

## Tests (theirs = 6e22117 as built; ours = main 69b2f3d; QEMU dos71, HDPMI32I, SBEMU /MCOM:1 /RM:0, COM1 = cable)

| Test | Theirs | Ours |
| --- | --- | --- |
| Reset ACK, ACh version / ADh revision (INTSEQ) | FE, 15, 01 | FE, 15, 01 |
| MILES script (UART, Miles stream, comcmp.py) | 3280/3280 events PASS | 3280/3280 PASS |
| Duke 3D 1.3D attract 100 s (Apogee UART) | 6992 events, = ours on the common 6968 | 6968 events |
| INTEL script (Sierra-style D0h/DFh/E0h-EFh, 828 events) | 820: FAIL, 8 D0h messages lost (running status after a DFh SysEx) | 871: FAIL, tempo/mask/track bytes leak as MIDI (VMPU/COM path; /MUSB front end handles it since beta.122) |
| Sequencer: INTSEQ play + F0h track requests, QEMU | 0 requests in 17/17 runs; FAh/FCh/all-notes-off never on COM1 | no sequencer (0 requests) |
| Same sequencer logic on the host (host/build.sh) | works, but tempo wrong: see below | - |
| Stability, INTSEQ x17 (intelligent on) | whole MIDI output lost in 10/17 runs, 1 hang + 2 HDPMI "Exception 07" screens; tempo answer (AFh) lost after C5h/B8h | 1/1 clean |
| Controls | /MINT:0 3/3 clean (= ours), pre-MPU 6a2725c 2/2 clean; IRQ-side MPU401_Update removed: still 2/3 lost (not that race) | |
| Cost (callgrind, host) | 36 instructions per sound IRQ idle (~0.002 % of a PII-450 at 250 IRQ/s); 86Box not run, nothing ported | 0 |

Host tempo (achieved / asked, 1.000 = right; N = samples per sound IRQ; HANDOFF logged 257 sound IRQ/s = ~86 samples at 22 kHz):

| bpm, timebase, rate | N=64 | N=128 | N=256 | N=512 |
| --- | --- | --- | --- | --- |
| 100, 120, 22050 | 0.861 | 0.861 | 0.431 | 0.215 |
| 120, 192, 22050 | 0.897 | 0.449 | 0.224 | 0.112 |
| 150, 192, 44100 | 0.718 | 0.718 | 0.359 | 0.179 |
| with host/sched-fix.diff + catch-up | 1.00-1.02 at every N, rate, tempo (rest = integer samples per tick) | | | |

Causes (code): MPU401_Update runs each event at most once per sound IRQ and AddEvent re-arms with the full period (the
overshoot is thrown away); while a track request is open the tick is skipped (`goto next_event`) and the game can only
answer after the IRQ returns, so every event costs at least one sound block. Not tested here: Descent/HMI (not in this
box; HMI = UART like Duke/Miles), a real LAPC-1 intelligent-mode game (none here), /MIRQ IRQ-driven drivers.

## Decision per feature

- **Intelligent-mode sequencer (8 tracks, conductor, tempo/timebase, clock-to-host, F0h-F7h/F9h/FCh/FDh requests):
  port the idea, not the code as is.** It is the only way intelligent-mode games get music (we have none on any path),
  but upstream's version runs 10-90 % slow at real block sizes, and its DOS integration lost output in 10/17 runs here.
  Port the protocol tables from mpu401.c (GPL-2+, credit DOSBox + Plombo) into our own file with our own clock.
- **Intelligent-mode front end on every output (ACK every command, ACh/ADh/AFh answers, D0h/DFh framing, E0h-EFh
  parameter swallowed): take now, from our own MU_* (beta.122), not upstream's.** Today only /MUSB has it; the VMPU
  (SC-55/MT-32/SF2) and /MCOM paths send parameter and track bytes to the synth as notes (INTEL 871 vs 828). Cheapest
  real fix; part of the port prompt below.
- **MPU IRQ (/MIRQ, default 9): skip as a default.** It fires on every queued byte (each ACK, also for UART-only games),
  only at sound-IRQ time; IRQ 9 is often ACPI SCI / USB / NIC on our PCs. Opt-in switch, default 0.
- **Status-read `MPU401_Update(1000)` during reset busy: skip** (a real time base makes it unnecessary).
- **Running status after a DFh SysEx: keep ours** (MU_Rs kept; upstream drops the next D0h message without status: 8
  lost notes/note-offs in INTEL). Check DOSBox-X / a real MPU-401 if a game disagrees.
- **Option names: reuse /MINT and /MIRQ** so upstream users' command lines work.

## Task prompt for a port chat (worth it: intelligent-mode games have no music today)

```
Attach deon81997/priavte (push) and follow PLAYBOOK.md in it. Repo: deon81997/NUKED-SBEMU. Task: MPU-401 intelligent mode on every MIDI output (handoff/pending/mpu401-eval.md of round upstream-2026-12-14). 1) One front end for all outputs in MAIN_MPU_Route (VMPU SC-55/MT-32/SF2, /MUSB, /MCOM, hardware MPU): move main.c MU_* (beta.122: ACK every command, ACh/ADh/AFh answers, D0h/DFh framing with running status kept across DFh, E0h-EFh parameter swallowed) into new sbemu/mpu401i.c and feed only real MIDI to the output; SBDIAG/GAMETEST side commands (A5h-A8h, B0h, the ACh/ADh GAMETEST rule) and /MIDICAP unchanged. 2) Sequencer: port the track/conductor/tempo/timebase/clock-to-host logic of upstream crazii/SBEMU 6e22117 sbemu/mpu401.c (GPL-2+, credit DOSBox + Plombo) into mpu401i.c with our own time base: ticks from a free-running clock (PIT ch0 or calibrated TSC) read at every MPU port access and every sound IRQ, fractional samples per tick, overshoot kept (testrig/mpu401eval/host/sched-fix.diff), ticks owed while a request is open caught up right after the game answers (in the trap); state touched from one context only (IRQs off around it). Sequencer only runs after a game's play command. 3) /MINT:0|1 (1 default; 0 = old pass-through) and /MIRQ:0|2|5|7|9|10 (default 0 = off; check card IRQ + irqguard; IRQ only while a request/data is queued); SBSET/MENU fields optional. Tests: host/build.sh pointed at the new file (tempo 1.00 +-1 % for N 64-1024, 22/44/48 kHz); testrig/mpu401eval run.sh INTSEQ x5 on QEMU: every run sequencer requests > 0, tempo ratio 0.98-1.02, FAh/FCh/notes on COM1, AFh probes answered; comcmp.py MILES/GSSYSEX/MI2/INTEL all PASS on COM1 and with /VMPU (SBDIAG MIDICAP); testrig/midi/gamecap.sh duke miles intel PASS (/MUSB); Duke COM1 events = main; menustat; 86Box PII-450 SBDIAG + SC55LOG old/new (no slowdown). Win98 VxD (vxd/sbcore.c mpu_cmd/mpu_data) = follow-up note only. Release, README news + credit line, HWTEST (an intelligent-mode game the user owns on the D810 + P5PE-VM). 5-line report + real-hardware steps.
```

## HANDOFF text to paste (merge chat)

- mpu401-eval (round upstream-2026-12-14, notes only): upstream 6e22117 intelligent-mode MPU-401 (DOSBox port) not
  taken as is - host test: tempo 10-90 % slow at real sound-block sizes (events once per IRQ, overshoot dropped); QEMU:
  sequencer never asked for data (17/17), output lost 10/17 runs; UART games (Miles, Duke) fine. Ours: no sequencer on
  any path, intelligent-mode parameter bytes reach the SC-55 as notes outside /MUSB. Port prompt in PLAYBOOK (from this
  note). Rig: sc55-pack/testrig/mpu401eval (host/build.sh, INTSEQ, run.sh COM1 capture, comcmp.py).

HWTEST lines: none. README news line: none.

## Open questions for the user

- Which intelligent-mode (MPU-401 / LAPC-1 era) games do you own? The port chat needs one real game per driver family.
- Does any game you play put something on IRQ 9 / need the MPU-401 IRQ? (decides whether /MIRQ is worth the risk)

## Also touched

Nothing outside sc55-pack/testrig/mpu401eval/ and this note.
