/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
 * UATONE [ON|OFF]: test tool: OPL3 1 kHz sine on both channels (as SBDIAG TONE), left sounding after it exits, so
 * another program (MPUPLAY, a game) runs while SBEMU's output plays. Built by build-uatest.sh. */
#include <stdio.h>
#include <string.h>
#include <pc.h>
static void opl(int bank, int reg, int val)
{
    int p = 0x388 + bank * 2, i;
    outportb(p, (unsigned char)reg); for (i = 0; i < 6; ++i) (void)inportb(p);
    outportb(p + 1, (unsigned char)val); for (i = 0; i < 35; ++i) (void)inportb(p);
}
int main(int argc, char** argv)
{
    int i, on = !(argc > 1 && !strcmp(argv[1], "OFF"));
    for (i = 0; i < 0xF6; ++i) { opl(0, i, 0); opl(1, i, 0); }
    if (!on) { printf("tone off\n"); return 0; }
    opl(1, 0x05, 1);
    opl(0, 0x20, 0x21); opl(0, 0x23, 0x21);
    opl(0, 0x40, 0x3F); opl(0, 0x43, 0x04);
    opl(0, 0x60, 0xF0); opl(0, 0x63, 0xF0);
    opl(0, 0x80, 0x0F); opl(0, 0x83, 0x0F);
    opl(0, 0xE0, 0); opl(0, 0xE3, 0);
    opl(0, 0xC0, 3 << 4);
    opl(0, 0xA0, 659 & 0xFF);
    opl(0, 0xB0, 0x20 | (5 << 2) | (659 >> 8));               /* 1000 Hz, key on */
    printf("1 kHz tone on (both)\n");
    return 0;
}
