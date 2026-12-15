/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
 * UATEST [seconds] [rate]: test tool for the USB audio stream without SBEMU and without an IRQ (polled):
 * plays a 1 kHz sine (left, right, both, with silence between) through sbemu/usbaudio.c, then prints the stream stats
 * and the USB trace. Built by testrig/usbaudio/build-uatest.sh, not by the makefile. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <go32.h>
#include <sys/farptr.h>
#include "usbpad.h"
#include "usbaudio.h"

static uint64_t tsc(void) { uint32_t lo, hi; __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi)); return ((uint64_t)hi << 32) | lo; }
void TRACE_Event(int kind, const char* fmt, ...) { (void)kind; (void)fmt; }
static uint32_t ticks(void) { return _farpeekl(_dos_ds, 0x46C); }

int main(int argc, char** argv)
{
    int secs = argc > 1 ? atoi(argv[1]) : 6, want = argc > 2 ? atoi(argv[2]) : 48000, rate, i;
    const char* msg = "";
    uint32_t t = ticks(), size, put = 0;
    uint64_t c0, cps, end, now;
    volatile unsigned long lastput = 0;
    char* ring;
    double ph = 0;
    USBAUD_Stats s;
    uint64_t tirq = 0, tpoll = 0; uint32_t nirq = 0, npoll = 0;
    while (ticks() == t) ;
    t = ticks(); c0 = tsc();
    while (ticks() - t < 4) ;
    cps = (tsc() - c0) * 1000 / 220;           /* 4 ticks = 219.7 ms */
    if (!USBAUD_Open(cps, 3000, &msg)) { printf("no USB audio device: %s\n%s\n", msg, USBPAD_Trace()); return 1; }
    printf("%s\n", USBAUD_Name());
    rate = USBAUD_PickRate(want);
    if (USBAUD_SetRate(rate)) { printf("SetRate %d failed\n%s\n", rate, USBPAD_Trace()); return 1; }
    size = (rate * 4 * 32 / 1000 + 63) & ~63u;
    ring = calloc(1, size);
    USBAUD_Ring(ring, size, &lastput);
    i = USBAUD_Start();
    printf("rate %d, ring %lu bytes, start %d\n", rate, (unsigned long)size, i);
    end = tsc() + cps * secs;
    while ((now = tsc()) < end)
    {
        uint32_t rd = USBAUD_ReadPos(), space = (rd + size - put - 4) % size;
        int part = (int)(5 * (secs * cps - (end - now)) / (secs * cps));   /* L, -, R, -, both */
        while (space >= 4)
        {
            short v = (short)(sin(ph) * 8000);
            ph += 2 * M_PI * 1000 / rate;
            if (ph > 2 * M_PI) ph -= 2 * M_PI;
            ((short*)(ring + put))[0] = part == 0 || part == 4 ? v : 0;
            ((short*)(ring + put))[1] = part == 2 || part == 4 ? v : 0;
            put = (put + 4) % size;
            space -= 4;
        }
        lastput = put;
        {   /* cost per call (TSC; with QEMU -icount = instruction time) */
            uint64_t a = tsc(), b;
            int mine = USBAUD_Irq();
            b = tsc();
            if (mine) { tirq += b - a; ++nirq; }
            a = tsc(); USBPAD_Poll(); tpoll += tsc() - a; ++npoll;
        }
    }
    USBAUD_GetStats(&s);
    printf("rate %d sync %d fb %d attached %d frames %lu under %lu late %lu errors %lu resyncs %lu irqs %lu fbok %lu fbbad %lu gaps %lu gapmax %lu q16 %lu\n",
        s.rate, s.sync, s.feedback, s.attached, (unsigned long)s.frames, (unsigned long)s.under, (unsigned long)s.late, (unsigned long)s.errors,
        (unsigned long)s.resyncs, (unsigned long)s.irqs, (unsigned long)s.fbok, (unsigned long)s.fbbad, (unsigned long)s.gaps,
        (unsigned long)s.gapmax, (unsigned long)s.q16);
    printf("cost: interrupt+refill %lu ns x %lu, full USBPAD_Poll %lu ns x %lu\n", (unsigned long)(nirq ? tirq * 1000000000ULL / cps / nirq : 0), (unsigned long)nirq,
        (unsigned long)(npoll ? tpoll * 1000000000ULL / cps / npoll : 0), (unsigned long)npoll);
    USBAUD_Close();
    printf("--- trace\n%s\n", USBPAD_Trace());
    return 0;
}
