/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-MUXED
 * DSPCHKP.EXE - test rig only (SBEMU /U): the same DSP reset as DSPCHK.COM from protected mode (DJGPP under
 * HDPMI32I: SBEMU's protected-mode port trap). Errorlevel 1 + "found", 0 + "none".
 * i586-pc-msdosdjgpp-gcc -O2 -o DSPCHKP.EXE dspchkp.c */
#include <stdio.h>
#include <pc.h>
#include <time.h>
int main(void)
{
    int i;
    clock_t t0;
    outportb(0x226, 1);
    for(i = 0; i < 100; ++i) inportb(0x226);
    outportb(0x226, 0);
    t0 = clock();
    while(clock() - t0 < CLOCKS_PER_SEC / 10 + 1)
        if((inportb(0x22E) & 0x80) && inportb(0x22A) == 0xAA) { printf("DSP 220h (protected mode): found\n"); return 1; }
    printf("DSP 220h (protected mode): none\n");
    return 0;
}
