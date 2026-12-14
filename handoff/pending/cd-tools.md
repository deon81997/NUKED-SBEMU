# Pending: cd-tools (parallel round upstream-2026-12-14, topic 2)

merge-ready: yes (sources + docs only; no SBEMU/main.c change; UCDD.EXE differs from a3 only in its version string)

## What changed (branch wip/cd-tools-2026-12-14)
- uCDD 0.9.5-a3 (6c2f3e3) -> 0.9.5-a4 (vorvek/uCDD 3a72480): upstream src diff applied unchanged (rotating EOI A0h/E0h-E7h
  on the virtual PIC in real mode + DPMI host; CLD in sb_patch/sb_dma_switch; no CD refill request above the cancel level).
  All touched files (audio/background, irq, sb16, sb_patch, host/pic, version.inc) were identical to upstream a3 in our
  tree; our own parts (driver.asm, mdm_helper.asm, sbemulink.asm) untouched. RELEASE-NOTES.md + UPSTREAM.txt = upstream.
- Our build (tools/ucdd/mkcdset.sh: SBEMU_LINK=1, no RESIDENT_AUDIO / OWN_HOST) does not assemble any of the a4 code: the
  new UCDD.EXE is byte-identical to the a3 build except the 2-byte version string ('0.9.5-a4-NUKED'). So the rotating EOI
  fix matters only for upstream's resident-audio mode, which the pack does not ship; nothing changes at runtime.
- SHSUCDX 3.09 (5ea0787) -> 3.10 (adoxa/shsucd 28c489f): 3-way merge of shsucdx.nsm (one conflict: the copyright lines,
  our "ALTERED VERSION ... /P:x" line kept between version and URL). 3.10 = STI around Main2F (INT 2Fh handler runs with
  interrupts on) + new URL/version. Our /P code (OptP, MovePrimary) is install-time only, so the STI does not reach it;
  the 2-tick media check is unchanged. shsucdx.txt + UPSTREAM.txt = upstream 3.10.
- Pack docs: CDSET/UCDD-REL.TXT (a4 section, DOS form), UCDD-DOC.TXT title line, SHSUCDX.TXT (3.10 text + our /P appendix).
- Source check: our from-source a3/3.09 build = the beta.134-w98.1 zip's UCDD.EXE + SHSUCDX.COM byte for byte (md5).

## Also touched
- sc55-pack/testrig/cdtools/ (new): cdrig.sh (QEMU dos71 CD rig), cd86.sh (86Box PII-450 CD-Audio cost), cdpq.c (PLAY +
  SBCDA1 mailbox polls), rteoi.asm (game-style IRQ 0 handler ending with A0h / E0h rotating EOIs).
- sc55-pack/pack/FILES/CDSET/SHSUCDX.TXT (not in Own files: it is the CRLF copy of third_party/shsucdx/shsucdx.txt).

## Tests (this chat; old = beta.134-w98.1 zip, new = same zip with the new UCDD.EXE/SHSUCDX.COM/TXT)
- Build: tools/ucdd/mkcdset.sh steps (NASM 2.16.01): UCDD.EXE 41064 bytes (old = new size), SHSUCDX.COM 8386 bytes.
- thirdparty/jemm.sh (JEMMEX 5.86 + QPIEMU real-mode trap, HDPMI32I, SC-55 boot, RMTRAP dsp=3.02 mpu=FE, CDON, mount
  TEST.CUE, M:\TEST.TXT, SBDIAG): old PASS, new PASS.
- testrig/cdtools/cdrig.sh, QEMU dos71, modes hdpmi (HIMEM, HYBRID.BAT) and jemm (JEMMEX + SC55JEM): mount ISO ->
  CDCHK2 3/3 files ok, MSCDX; unmount; mount CUE/BIN (data + 3 tone tracks) -> CDCHK2 3/3, MSCDX (PLAY accepted);
  unmount; RTEOI.COM a0=18 e0=18 (ticks keep running with SBEMU + uCDD resident). old/new x hdpmi/jemm: 4/4 PASS;
  MSCDX logs old = new line for line (same known false BAD lines: 1508h past the data track, 150Fh; Q-channel/end of
  track = QEMU never mixes, see below).
- CD-Audio through SBEMU: QEMU's AC97 stream never runs the mix here (flag 40 never set, old and new alike), so audio
  is checked on 86Box: testrig/cdtools/cd86.sh, P3B-F PII-450 + ES1371, MS-DOS 7.1, CDON + SBEMU /VCDA:100, CUE mount,
  CDPQ 2 for 20 s twice: PASS (mixed 40/41 + 41/41, pos 56 -> 1519 = 75 sectors/s) old and new.
- 86Box PII-450 CD-Audio cost (cd86.sh, 2 runs each, alternated old/new/old/new): SBEMU ISR 6971/6979 interrupts,
  average 0.03 ms, longest 0.09-0.10 / 0.04 ms, 1% CPU, DOS clock 100.0-100.4% - old = new in every run.
  SBEMU.EXE is not changed by this topic, so SBDIAG load / SC55LOG speed without CD are unchanged by construction.
- No game known to send rotating EOIs; RTEOI.COM stands in (and our build has no virtual PIC to exercise anyway).

## HANDOFF text to paste
## beta.NN (merge of upstream-2026-12-14): uCDD 0.9.5-a4 + SHSUCDX 3.10 (topic cd-tools)
- uCDD 0.9.5-a3 -> a4 (vorvek 3a72480: rotating EOI on the virtual PIC, CLD in the block patch, no refill above the
  cancel level): all in the resident-audio / own-DPMI-host code our mount-only SBEMU_LINK build does not assemble;
  UCDD.EXE = a3 build + version string 0.9.5-a4-NUKED. SHSUCDX 3.09 -> 3.10 (adoxa 28c489f: STI around the INT 2Fh
  work) with /P kept (install-time only).
- Tests: jemm.sh PASS; testrig/cdtools/cdrig.sh QEMU hdpmi + jemm PASS (ISO/CUE mount, CDCHK2, MSCDX, unmount, RTEOI);
  cd86.sh 86Box PII-450 CD-Audio mixed + pos 75/s, ISR 1% avg 0.03 ms old = new.

## HWTEST line
- CD (D810 or P5PE-VM): CDON, mount a CUE/BIN game with CD-Audio, play 2 minutes with music; UCDD -unmount; mount an
  ISO game. Expect: as before; UCDD shows 0.9.5-a4-NUKED, SHSUCDX shows 3.10.

## README / docs (merge chat edits these)
- README.md credit table: `| μCDD 0.9.5-a4 | ...` (line ~1288) and `| SHSUCDX 3.10 | ...` (line ~1289); feature line
  ~276 "uCDD 0.9.5-a3" -> a4; ~474 "(uCDD 0.9.5-a3 + SHSUCDX 3.09" -> a4 / 3.10.
- docs/wiki/Credits.md lines 43-44 and docs/guide/Credits.html (uCDD 0.9.5-a4, SHSUCDX 3.10); pack/README.TXT 902-903.
- News line: "CD tools: uCDD 0.9.5-a4 and SHSUCDX 3.10 from source (upstream fixes; nothing changes in how CDs work)."

## Release notes for the merge chat
- Zip: rebuild FILES/CDSET/UCDD.EXE + SHSUCDX.COM with tools/ucdd/mkcdset.sh and copy CDSET/*.TXT; SOURCE.ZIP members
  for third_party/ucdd + third_party/shsucdx. SBEMU/Win98 binaries untouched by this topic.

## Open questions
- None. (Rotating-EOI fix only matters if the pack ever ships uCDD's resident-audio mode.)

## Test downloads
- /tmp/dl/ucdd (vorvek/uCDD git), /tmp/dl/shsucd (adoxa/shsucd git), DJGPP andrewwutw v3.4 (gcc 12.2.0), JemmB_v586.zip,
  release zip v1.0.0-beta.134-w98.1-usb; stores dos71, personal, 86rig; apt qemu-system-x86 mtools zstd librtmidi6.
