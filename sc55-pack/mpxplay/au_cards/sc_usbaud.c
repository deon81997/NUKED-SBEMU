// SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
//**************************************************************************
//  "USB Audio" sound card (beta.136): a USB Audio Class 1.0 DAC or headset on SBEMU's own USB host (usbpad.c,
//  usbaudio.c). Opt-in: never picked by autodetect - only SBEMU /SC:N with its number from SBEMU /SCL, which lists
//  "USB Audio: <product> ..." when such a device is plugged in. The card IRQ is the interrupt of the USB host
//  controller the device is on (an isochronous TD every 4 ms asks for it), see handoff/pending/usb-audio.md.
//  The upstream SBEMU sc_usbpcm.c (own OHCI host) is not linked.
//**************************************************************************
#include "au_cards.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <go32.h>
#include <sys/farptr.h>
#include "dmairq.h"
#include "pcibios.h"
#include "../../sbemu/usbaudio.h"

#define USBAUD_RING_MS 32
#define USBAUD_INT_MS  4

static pci_config_s UA_Pci;
static char* UA_Buf;

static uint64_t ua_tsc(void) { uint32_t lo, hi; __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi)); return ((uint64_t)hi << 32) | lo; }
static uint64_t ua_cps(void)
{   // TSC cycles per second from 4 BIOS ticks (~220 ms), integer only
    uint32_t tk = _farpeekl(_dos_ds, 0x46C);
    uint64_t a;
    while (_farpeekl(_dos_ds, 0x46C) == tk) {}
    a = ua_tsc(); tk = _farpeekl(_dos_ds, 0x46C);
    while (_farpeekl(_dos_ds, 0x46C) - tk < 4) {}
    return (ua_tsc() - a) * 18206 / 4000;
}

static void USBAUD_close(struct mpxplay_audioout_info_s *aui);

static int USBAUD_detect(struct mpxplay_audioout_info_s *aui)
{
    const char* msg = "";
    uint8_t b, d, f;
    int irq;
    // opt-in: only when /SCL lists the cards or /SC:N picked exactly this one (it is last: no other number moves)
    if (!(aui->card_controlbits & AUINFOS_CARDCNTRLBIT_TESTCARD) && aui->card_select_index != aui->card_test_index)
        return 0;
    if (!USBAUD_Open(ua_cps(), 3000, &msg))
    {
        USBAUD_Close();
        return 0;
    }
    irq = USBAUD_IrqLine(&b, &d, &f);
    if (irq < 0 || irq > 15)
    {
        printf("USB Audio: the device is on a controller without a usable PCI interrupt line (%d): not used.\n", irq);
        USBAUD_Close();
        return 0;
    }
    memset(&UA_Pci, 0, sizeof(UA_Pci));
    UA_Pci.bBus = b; UA_Pci.bDev = d; UA_Pci.bFunc = f;
    UA_Pci.vendor_id = pcibios_ReadConfig_Word(&UA_Pci, 0); UA_Pci.device_id = pcibios_ReadConfig_Word(&UA_Pci, 2);
    UA_Pci.device_name = "USB host";
    aui->card_pci_dev = &UA_Pci;
    aui->card_irq = (unsigned char)irq;
    aui->card_wave_id = MPXPLAY_WAVEID_PCM_SLE;
    aui->chan_card = 2;
    aui->bits_card = 16;
    aui->card_private_data = &UA_Pci;
    return 1;
}

static void USBAUD_card_info(struct mpxplay_audioout_info_s *aui)
{
    pds_textdisplay_printf((char*)USBAUD_Name());
}

static void USBAUD_setrate(struct mpxplay_audioout_info_s *aui)
{
    int rate = USBAUD_PickRate((int)aui->freq_card);
    uint32_t size;
    if (rate <= 0) rate = 48000;
    USBAUD_Stop();
    if (USBAUD_SetRate(rate) != 0) printf("USB Audio: setting %d Hz failed (the device may play another rate).\n", rate);
    aui->freq_card = rate;
    aui->chan_card = 2;
    aui->bits_card = 16;
    aui->card_wave_id = MPXPLAY_WAVEID_PCM_SLE;
    size = (uint32_t)rate * 4 * USBAUD_RING_MS / 1000;
    size = (size + 63) & ~63UL;
    if (UA_Buf) free(UA_Buf);
    UA_Buf = (char*)calloc(1, size);
    aui->card_DMABUFF = UA_Buf;
    aui->card_dmasize = UA_Buf ? size : 0;
    aui->card_dma_buffer_size = aui->card_dmasize;
    aui->card_bytespersign = 4;
    if (!aui->card_outbytes) aui->card_outbytes = PCM_OUTSAMPLES * 4;
    aui->card_dma_lastgoodpos = 0;
    aui->card_dmalastput = 0;
    aui->card_dmafilled = 0;
    aui->card_dmaspace = aui->card_dmasize;
    aui->card_samples_per_int = rate * USBAUD_INT_MS / 1000;
    USBAUD_Ring(UA_Buf, aui->card_dmasize, &aui->card_dmalastput);
}

static void USBAUD_start(struct mpxplay_audioout_info_s *aui)
{
    int r = USBAUD_Start();
    if (r == -2) printf("USB Audio: the device is on an EHCI (behind a USB 2.0 hub?): not supported - plug it into a port of the PC.\n");
}

static void USBAUD_stop(struct mpxplay_audioout_info_s *aui) { USBAUD_Stop(); }

static void USBAUD_close(struct mpxplay_audioout_info_s *aui)
{
    USBAUD_Close();
    if (UA_Buf) { free(UA_Buf); UA_Buf = NULL; }
    aui->card_DMABUFF = NULL;
    aui->card_private_data = NULL;
}

static void USBAUD_writedata(struct mpxplay_audioout_info_s *aui, char *src, unsigned long left)
{
    MDma_writedata(aui, src, left);
    USBAUD_Service();                  // USB polled once per card interrupt (SBEMU /JOY does it already: then nothing)
}

static long USBAUD_getbufpos(struct mpxplay_audioout_info_s *aui)
{
    long p = (long)USBAUD_ReadPos();
    if (p >= (long)aui->card_dmasize) p = 0;
    aui->card_dma_lastgoodpos = p;
    return p;
}

static void USBAUD_clearbuf(struct mpxplay_audioout_info_s *aui)
{
    if (aui->card_DMABUFF && aui->card_dmasize) memset(aui->card_DMABUFF, 0, aui->card_dmasize);
}

static int USBAUD_IRQRoutine(struct mpxplay_audioout_info_s *aui)
{
    return USBAUD_Irq();
}

one_sndcard_info USBAUD_sndcard_info = {
    "USB Audio",
    SNDCARD_LOWLEVELHAND,
    NULL,
    NULL,                   // no init
    &USBAUD_detect,         // /SC:N or /SCL only (see USBAUD_detect)
    &USBAUD_card_info,
    &USBAUD_start,
    &USBAUD_stop,
    &USBAUD_close,
    &USBAUD_setrate,
    &USBAUD_writedata,
    &USBAUD_getbufpos,
    &USBAUD_clearbuf,
    NULL,
    &USBAUD_IRQRoutine,
    NULL,                   // no mixer: SBEMU's own volumes apply; the device's feature units are set to 0 dB
    NULL,
    NULL
};
