#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-MUXED
# unload.sh ZIP CASE [N] - SBEMU /U tests in QEMU on the MS-DOS 7.1 store image (testrig/menustat/mkimg.sh: pm.img =
# HIMEM only, rm.img = JEMMEX), with output/sbemu.exe over the zip's. Prints the log; last line PASS/FAIL.
#   base   load / SBDIAG / SBEMU /U x N (default 20), HIMEM + HDPMI32I: MEM equal every round, no SB after /U
#   uhci   the same with a USB pad (testrig/fakepad.py) + a USB stick (UTEST.TXT) on a PIIX3 UHCI, SC55 /USBDISK:1
#   ehci   the same on ICH9 EHCI + UHCI companions (stick on the EHCI at high speed, pad on a companion)
#   sc55   the same with the SC-55 ROMs in C:\SC55\ROMS (env ROMS=dir: the personal store, never in a repo) + MPU
#   cd     the same after CDON + CDIMG TEST.CUE (the zip's CDIMAGES/TEST.CUE mounted, so the CD link is on)
#   rm     JEMMEX + QPIEMU (SC55JEM.BAT): real-mode traps too; the real-mode DSP reset finds no SB after /U
#   later  HOOK2D.COM hooks INT 2Dh after SBEMU: /U refuses, nothing changes
#   rmcap  testrig/midi/rig.py (FreeDOS + JEMMEX + QPIEMU, fake Uno on UHCI) as gamecap.sh rm, but SBEMU /U runs before
#          RMPLAY.COM: the fake Uno must get no MIDI byte (no real-mode trap left). Needs /tmp/scr (mkscript.py +
#          mkrmbin.py + RMPLAY.COM, see testrig/midi/README.md); run gamecap.sh rm itself for the PASS without /U.
H=$(cd "$(dirname "$0")" && pwd); T=$H/..; ZIP=$1; C=$2; N=${3:-20}; W=/tmp/unloadtest-$C
if [ "$C" = rmcap ]; then
  RIGTAG=-unload python3 "$T/midi/rig.py" uhci 'C:\SC55\JLOAD C:\SC55\QPIEMU.DLL|SBEMU /VMPU /JOY:1 /MUSB:1 /MIDICAP:1|SBEMU /U > C:\OUT.TXT|C:\T\RMPLAY >> C:\OUT.TXT' ${SECS:-60} --dir "${S:-/tmp/scr}:T" > /dev/null 2>&1
  L=$T/midi/fakemidi-uhci-unload.log; O=$T/midi/out-uhci-unload.txt
  tr -d '\r' < "$O"; n=$(grep -c ' MIDI ' "$L"); echo "fake Uno: $n MIDI packets after SBEMU /U"
  grep -q 'SBEMU unloaded' "$O" && [ "$n" = 0 ] && echo PASS || echo FAIL
  rm -f "$L" "$O" "$T"/midi/*-uhci-unload.txt; exit 0
fi
X=$(printf 'x%.0s' $(seq $N)); IMG=pm; LD=SC55; OPT=""; EXTRA=(); TMO=${TMO:-$((120 + N * 60))}
bash "$T/menustat/mkimg.sh" "$ZIP" "$W" "$T/../output/sbemu.exe" > /dev/null || exit 2
for b in UROUND LATER; do sed 's/\r$//; s/$/\r/' "$H/$b.BAT" > "$W/$b.BAT"; done      # DOS wants CRLF
P=(-p "$H/DSPCHK.COM" -p "$H/DSPCHKP.EXE" -p "$H/HOOK2D.COM" -p "$W/UROUND.BAT" -p "$W/LATER.BAT")
M="$W/pm.img@@32256"
stick() {   # a 32 MB FAT16 stick with UTEST.TXT
  dd if=/dev/zero of="$W/stick.img" bs=1M count=32 status=none; mformat -i "$W/stick.img" -T 65536 -h 64 -s 32 -v UTEST ::
  echo usb stick > "$W/UTEST.TXT"; mcopy -i "$W/stick.img" "$W/UTEST.TXT" ::UTEST.TXT
  echo '1 buttons=1000' > "$W/pad.txt"
  python3 "$T/fakepad.py" $1 "$W/pad.txt" & PADPID=$!; trap 'kill $PADPID 2>/dev/null' EXIT; sleep 0.5
}
case $C in
  base) ;;
  uhci) stick 5651; OPT=/USBDISK:1; TMO=$((TMO + N * 10))
        EXTRA=(-device piix3-usb-uhci,id=u -drive if=none,id=st,file="$W/stick.img",format=raw
               -device usb-storage,bus=u.0,drive=st -chardev socket,id=pad,host=127.0.0.1,port=5651
               -device usb-redir,chardev=pad,id=pad,bus=u.0) ;;
  ehci) stick 5652; OPT=/USBDISK:1; TMO=$((TMO + N * 10))
        EXTRA=(-device ich9-usb-ehci1,id=u -device ich9-usb-uhci1,masterbus=u.0,firstport=0
               -device ich9-usb-uhci2,masterbus=u.0,firstport=2 -device ich9-usb-uhci3,masterbus=u.0,firstport=4
               -drive if=none,id=st,file="$W/stick.img",format=raw -device usb-storage,bus=u.0,drive=st
               -chardev socket,id=pad,host=127.0.0.1,port=5652 -device usb-redir,chardev=pad,id=pad,bus=u.0) ;;
  sc55) [ -d "${ROMS:-}" ] || { echo "set ROMS=dir with the SC-55 ROMs FAIL"; exit 2; }
        for f in "$ROMS"/*; do case $(basename "$f") in ROMHASH.CAC) ;; *) mcopy -o -i "$M" "$f" ::NUKEDSB/FILES/ROMS/ ;; esac; done
        EXTRA=(-m 128); TMO=$((TMO + N * 30)) ;;
  cd)   printf '@ECHO OFF\r\nIF NOT EXIST C:\\CDSET\\NUL MD C:\\CDSET\r\nIF NOT EXIST C:\\CDIMAGES\\NUL MD C:\\CDIMAGES\r\nCOPY C:\\NUKEDSB\\FILES\\CDSET\\*.* C:\\CDSET > NUL\r\nCOPY C:\\NUKEDSB\\FILES\\CDIMAGES\\*.* C:\\CDIMAGES > NUL\r\nCALL C:\\CDSET\\CDON.BAT > C:\\CDON.TXT\r\nC:\\CDSET\\UCDD.EXE -mount C:\\CDIMAGES\\TEST.CUE >> C:\\CDON.TXT\r\nDIR M: >> C:\\CDON.TXT\r\n' > "$W/CDPRE.BAT"; P+=(-p "$W/CDPRE.BAT") ;;
  rm)   IMG=rm; LD=SC55JEM ;;
  later) ;;
  *) sed -n '3,12p' "$0"; exit 2 ;;
esac
if [ $C = later ]; then B=$W/LATER.BAT
else { printf '@ECHO OFF\r\n'; [ $C = cd ] && printf 'C:\r\nCD \\NUKEDSB\r\nCALL SETUP C > NUL\r\nCALL C:\\CDPRE.BAT\r\n'
       printf 'CALL C:\\UROUND.BAT %s %s %s\r\n' $X $LD "$OPT"; } > "$W/RUN.BAT"; B=$W/RUN.BAT; fi
bash "$T/common/run.sh" -t $TMO ${SHOT:+-s $SHOT} "${P[@]}" "$W/$IMG.img" "$B" -- "${EXTRA[@]}"
