#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
# cpu.sh [HC...] - CPU of the USB audio path from QEMU instruction counts (beta.136): -icount shift=5 (SHIFT; 32 ns per instruction) makes the guest's
# time an instruction count, so IDLEMTR's loops per BIOS tick (testrig/cpu/idlemtr.c) drop by what SBEMU's interrupt
# takes. Runs per controller: none (no SBEMU), old (OLD=dir, default /tmp/dl/old-out: main's SBEMU on the AC'97),
# ac97 (this SBEMU on the AC'97: must equal old), usb (this SBEMU /SC:2 on QEMU's usb-audio); UATONE's OPL tone sounds
# in all SBEMU runs. Prints "HC config loops/tick cpu%" (cpu% against none).
H=$(cd "$(dirname "$0")" && pwd); OLD=${OLD:-/tmp/dl/old-out}; I=$H/../cpu/IDLEMTR.EXE; T=$H/uatone-old
mkdir -p $T; cp -f $OLD/*.exe $T/ 2>/dev/null; cp -f $H/../../output/uatone.exe $T/
HCS=${*:-uhci xhci}; n=0
for hc in $HCS; do
  for c in none old ac97 usb; do
    case $c in
      none) A='IDLEMTR 20 C:\OUT.TXT none'; X="" ;;
      old)  A='SBEMU /SC:1|UATONE|IDLEMTR 20 C:\OUT.TXT old'; X="--exe $T" ;;
      ac97) A='SBEMU /SC:1|UATONE|IDLEMTR 20 C:\OUT.TXT ac97'; X="" ;;
      usb)  A='SBEMU /SC:2|UATONE|IDLEMTR 20 C:\OUT.TXT usb'; X="" ;;
    esac
    n=$((n + 1))
    ( A2=$(echo "$A" | sed 's/IDLEMTR/C:\\IDLEMTR/'); RIGPORT=$((n * 40)) RIGICOUNT=${SHIFT:-5} timeout 400 python3 $H/ua.py $hc "$A2" 120 --ac97 --files $I $X --tag cpu$c > /dev/null 2>&1 ) &
  done
  wait
done
for hc in $HCS; do
  b=$(tr -d '\r' < $H/out-${hc}cpunone.txt 2>/dev/null | awk '$1=="none"{print $2}')
  for c in none old ac97 usb; do
    v=$(tr -d '\r' < $H/out-${hc}cpu$c.txt 2>/dev/null | awk -v c=$c '$1==c{print $2}')
    echo "$hc $c ${v:-?} $(awk -v b=${b:-0} -v v=${v:-0} 'BEGIN{ if (b > 0 && v > 0) printf "%.2f%%", (1 - v / b) * 100; else print "?" }') $(awk -v b=${b:-0} -v v=${v:-0} -v s=${SHIFT:-5} 'BEGIN{ if (b > 0 && v > 0) printf "%.0f insn/s", (1 - v / b) * 1e9 / 2^s }')"
  done
done
