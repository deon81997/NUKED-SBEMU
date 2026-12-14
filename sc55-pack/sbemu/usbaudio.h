/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU */
#ifndef SBEMU_USBAUDIO_H
#define SBEMU_USBAUDIO_H
/* USB Audio Class 1.0 output for SBEMU (beta.136): the class side (descriptors, alternate setting, sample rate,
 * feature units, packet sizes, feedback) over usbpad.c's isochronous stream. Used by the "USB Audio" sound card
 * (mpxplay/au_cards/sc_usbaud.c), which only SBEMU /SC:N selects. See usbaudio.c. */
#include <stdint.h>

/* starts the USB stack (if SBEMU /JOY has not yet: it is shared) and waits up to wait_ms for a USB audio output
 * device. 1 = one is there (USBAUD_Name etc. say which), 0 = none (msg says why) */
int  USBAUD_Open(uint64_t cps, int wait_ms, const char** msg);
void USBAUD_Close(void);                   /* stream off, USB stack released (SBEMU /JOY may still use it) */
const char* USBAUD_Name(void);             /* "USB Audio: <product> (vvvv:pppp) on UHCI 1 port 2, 44.1/48 kHz" */
int  USBAUD_PickRate(int want);            /* the rate SBEMU will mix at: want if the device has it, else 44100, 48000, 32000, 22050 */
int  USBAUD_SetRate(int rate);             /* alternate setting + SET_CUR sampling frequency + unmute; 0 = done */
/* the card's buffer: SBEMU's mixer writes it (card_dmalastput), the stream reads it (USBAUD_ReadPos) */
void USBAUD_Ring(char* buf, uint32_t size, volatile unsigned long* lastput);
int  USBAUD_Start(void);                   /* stream on: 0 = done */
void USBAUD_Stop(void);
uint32_t USBAUD_ReadPos(void);             /* byte offset of the next byte the stream takes out of the ring */
void USBAUD_Clear(void);                   /* ring emptied (read position = write position) */
int  USBAUD_Irq(void);                     /* the card IRQ: 1 = ours (acknowledged) */
void USBAUD_Service(void);                 /* end of SBEMU's interrupt: polls USB when nobody else did */
int  USBAUD_IrqLine(uint8_t* bus, uint8_t* dev, uint8_t* func);   /* PCI interrupt line of the stream's controller */
typedef struct
{
    int rate, sync, feedback;              /* sync: 1 async, 2 adaptive, 3 synchronous, 0 none */
    uint32_t frames, under, late, errors, resyncs, irqs, fbok, fbbad, gaps, gapmax, plugged, unplugged;
    uint32_t q16;                          /* samples per frame now (Q16) */
    int attached;
} USBAUD_Stats;
void USBAUD_GetStats(USBAUD_Stats* s);
#endif
