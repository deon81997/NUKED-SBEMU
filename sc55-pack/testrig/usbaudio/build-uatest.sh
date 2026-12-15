#!/bin/sh
# builds output/uatest.exe + output/uatone.exe (test tool, not shipped): run from sc55-pack with DJGPP on PATH
set -e
i586-pc-msdosdjgpp-gcc -O2 -march=i586 -fcommon -D__DOS__ -DSBEMU -DDEBUG=0 -DNDEBUG -I./mpxplay -I./sbemu -I./drivers/include \
  -o output/uatest.exe testrig/usbaudio/uatest.c sbemu/usbaudio.c sbemu/usbpad.c sbemu/padmap.c sbemu/padconvl.c \
  mpxplay/au_cards/pcibios.c mpxplay/au_cards/au_base.c sbemu/dpmi/dpmi.c sbemu/dpmi/dpmi_dj2.c sbemu/dpmi/xms.c \
  sbemu/dpmi/dbgutil.c sbemu/dpmi/dpmi_tsr.c sbemu/pic.c sbemu/serial.c sbemu/untrapio.c output/packver.o -lm -s
i586-pc-msdosdjgpp-gcc -O2 -o output/uatone.exe testrig/usbaudio/uatone.c -s
