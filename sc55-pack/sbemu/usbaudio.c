/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU */
/* USB Audio Class 1.0 output (beta.136): a USB DAC or headset as SBEMU's sound card.
 *
 * usbpad.c finds the device (an interface of class 1 / subclass 2, AudioStreaming) and runs one isochronous OUT
 * stream on the controller it is on; this file does the class side:
 *   - descriptors: the AudioControl units (feature units on the path from the USB streaming terminal) and every
 *     AudioStreaming alternate setting with a Format Type I, PCM, 2 channels, 16-bit iso OUT endpoint, its rates
 *     (list or range), its sync type and explicit feedback endpoint (bSynchAddress, bRefresh);
 *   - the rate: SBEMU mixes at the device's own rate (the one asked for if the device has it, else 44.1, 48, 32,
 *     22.05 kHz), so there is no second resampler; SET_INTERFACE, SET_CUR SAMPLING_FREQ (stall = fixed rate),
 *     feature units: mute off, volume 0 dB;
 *   - packets: once per USB frame (1 ms) as many sample frames as the rate gives (Q16 accumulator: 44.1 kHz =
 *     44 x 9 + 45), or, with an asynchronous endpoint and a feedback endpoint, as many as the device asks for;
 *     taken out of the card's ring (SBEMU's DMA buffer) only as far as the mixer has written it, the rest of the
 *     packet zeros: an underrun is silence, never old data.
 * Integer arithmetic only (it runs in the interrupt). Descriptor layouts from the USB Audio 1.0 spec; the upstream
 * SBEMU sc_usbpcm.c (OHCI only, own host) was the reference for the request order. */
#include <string.h>
#include <stdio.h>
#include "usbpad.h"
#include "usbaudio.h"

#define MAXALT  8
#define MAXRATE 8
#define MAXUNIT 24
typedef struct
{
    int ifc, alt, ep, mps, sync, fbep, fbmps, refresh, ratectl, nrate;
    uint32_t rate[MAXRATE], rmin, rmax;   /* nrate 0 = continuous rmin..rmax */
} Alt;
typedef struct { int id, kind, src[4], nsrc; uint16_t ttype; } Unit;

static int      Dev = -1, Want, Running, SetUp, ACIfc = -1, NAlt, NUnit, Chosen = -1, Rate;
static Alt      Alts[MAXALT];
static Unit     Units[MAXUNIT];
static uint16_t Vid, Pid;
static char     Product[40], Where[48], Name[160];
static char*    Ring; static uint32_t RSize, Rd; static volatile unsigned long* Put;
static uint32_t Acc, Inc, Nominal, FbInc;
static uint32_t Under, Plugged, Unplugged, LastPolls;
static int      Opened;

static int alt_has(const Alt* a, uint32_t r)
{
    int i;
    if (!a->nrate) return r >= a->rmin && r <= a->rmax;
    for (i = 0; i < a->nrate; ++i) if (a->rate[i] == r) return 1;
    return 0;
}

/* configuration descriptor -> Alts / Units */
static int parse(const uint8_t* b, int len)
{
    int pos, ifc = -1, alt = 0, cls = 0, sub = 0, haveas = 0, n;
    Alt cur;
    NAlt = NUnit = 0; ACIfc = -1;
    memset(&cur, 0, sizeof(cur));
    for (pos = 0; pos + 2 <= len && b[pos] >= 2 && pos + b[pos] <= len; pos += b[pos])
    {
        const uint8_t* p = b + pos;
        int bl = p[0], bt = p[1];
        if (bt == 4 && bl >= 9)
        {
            if (haveas && cur.ep && NAlt < MAXALT) Alts[NAlt++] = cur;
            haveas = 0;
            ifc = p[2]; alt = p[3]; cls = p[5]; sub = p[6];
            if (cls == 1 && sub == 1 && ACIfc < 0) ACIfc = ifc;
            if (cls == 1 && sub == 2 && alt) { memset(&cur, 0, sizeof(cur)); cur.ifc = ifc; cur.alt = alt; cur.sync = -1; }
        }
        else if (bt == 0x24 && cls == 1 && sub == 1 && bl >= 4 && NUnit < MAXUNIT && p[2] >= 2 && p[2] <= 6)
        {   /* AudioControl: input terminal 2, output terminal 3, mixer 4, selector 5, feature unit 6 */
            Unit* u = &Units[NUnit++];
            int k;
            memset(u, 0, sizeof(*u)); u->kind = p[2]; u->id = p[3];
            if (p[2] == 2 && bl >= 6) u->ttype = (uint16_t)(p[4] | p[5] << 8);
            else if (p[2] == 3 && bl >= 8) { u->ttype = (uint16_t)(p[4] | p[5] << 8); u->src[0] = p[7]; u->nsrc = 1; }
            else if (p[2] == 6 && bl >= 5) { u->src[0] = p[4]; u->nsrc = 1; }
            else if ((p[2] == 4 || p[2] == 5) && bl >= 5) for (k = 0; k < p[4] && k < 4 && 5 + k < bl; ++k) u->src[u->nsrc++] = p[5 + k];
        }
        else if (bt == 0x24 && cls == 1 && sub == 2 && alt && bl >= 8 && p[2] == 2)
        {   /* FORMAT_TYPE: type I, 2 channels, 2-byte subframe, 16 bits */
            haveas = p[3] == 1 && p[4] == 2 && p[5] == 2 && p[6] == 16;
            cur.nrate = p[7];
            if (p[7] == 0 && bl >= 14)
            {
                cur.rmin = p[8] | p[9] << 8 | (uint32_t)p[10] << 16;
                cur.rmax = p[11] | p[12] << 8 | (uint32_t)p[13] << 16;
            }
            else for (n = 0; n < p[7] && n < MAXRATE && 10 + 3 * n < bl; ++n)
                cur.rate[n] = p[8 + 3 * n] | p[9 + 3 * n] << 8 | (uint32_t)p[10 + 3 * n] << 16;
            if (cur.nrate > MAXRATE) cur.nrate = MAXRATE;
        }
        else if (bt == 0x24 && cls == 1 && sub == 2 && alt && bl >= 7 && p[2] == 1)
        {   /* AS_GENERAL: wFormatTag PCM only */
            if ((p[5] | p[6] << 8) != 1) haveas = 0, cur.ep = -1;
        }
        else if (bt == 5 && bl >= 7 && cls == 1 && sub == 2 && alt && (p[3] & 3) == 1)
        {
            int mps = (p[4] | p[5] << 8) & 0x7FF;
            if (!(p[2] & 0x80))
            {   /* the data endpoint */
                if (cur.ep == 0) { cur.ep = p[2] & 0x0F; cur.mps = mps; cur.sync = (p[3] >> 2) & 3; cur.fbep = bl >= 9 ? p[8] & 0x0F : 0; }
            }
            else if (cur.fbep && (p[2] & 0x0F) == cur.fbep)
            {   /* the feedback endpoint (iso IN, usage "feedback") */
                cur.fbmps = mps; cur.refresh = bl >= 8 ? p[7] : 0;
            }
        }
        else if (bt == 0x25 && bl >= 4 && p[2] == 1 && cls == 1 && sub == 2 && alt && cur.ep > 0)
            cur.ratectl = p[3] & 1;                                    /* EP_GENERAL: sampling frequency control */
    }
    if (haveas && cur.ep > 0 && NAlt < MAXALT) Alts[NAlt++] = cur;
    for (n = 0; n < NAlt; ++n) if (Alts[n].ep <= 0) { Alts[n] = Alts[--NAlt]; --n; }
    for (n = 0; n < NAlt; ++n) if (Alts[n].fbep && !Alts[n].fbmps) Alts[n].fbep = 0;   /* bSynchAddress without the endpoint */
    return NAlt;
}

static int from_usb(int id, int depth)           /* unit id is fed (through units) from the USB streaming terminal */
{
    int i, k;
    if (depth > 8) return 0;
    for (i = 0; i < NUnit; ++i)
    {
        if (Units[i].id != id) continue;
        if (Units[i].kind == 2) return Units[i].ttype == 0x0101;
        for (k = 0; k < Units[i].nsrc; ++k) if (from_usb(Units[i].src[k], depth + 1)) return 1;
        return 0;
    }
    return 0;
}

static void get_name(int di)
{
    uint8_t d[64];
    int i, n;
    Product[0] = 0;
    if (USBPAD_DevControl(di, 0x80, 6, 0x0100, 0, 18, d) != 0 || !d[15]) return;
    i = d[15];
    if (USBPAD_DevControl(di, 0x80, 6, (uint16_t)(0x0300 | i), 0x0409, 64, d) != 0 || d[1] != 3) return;
    for (n = 0, i = 2; i + 1 < d[0] && i < 64 && n < (int)sizeof(Product) - 1; i += 2)
        Product[n++] = d[i] >= 32 && d[i] < 127 && !d[i + 1] ? (char)d[i] : '?';
    Product[n] = 0;
    while (n > 0 && Product[n - 1] == ' ') Product[--n] = 0;
}

static void make_name(void)
{
    int n, i, k;
    static const uint32_t show[] = { 22050, 32000, 44100, 48000 };
    n = snprintf(Name, sizeof(Name), "USB Audio: %s (%04X:%04X) on %s,", Product[0] ? Product : "device", Vid, Pid, Where);
    for (k = 0; k < 4; ++k)
    {
        for (i = 0; i < NAlt && !alt_has(&Alts[i], show[k]); ++i) {}
        if (i < NAlt) n += snprintf(Name + n, sizeof(Name) - n, " %lu", (unsigned long)show[k]);
    }
    snprintf(Name + n, sizeof(Name) - n, " Hz");
}

/* ---- usbpad callbacks */
static int cb_probe(int di, const uint8_t* cfg, int len)
{
    uint16_t v, p;
    char w[48];
    if (Dev >= 0) return 0;                                         /* one at a time */
    if (!USBPAD_DevInfo(di, &v, &p, w, sizeof(w))) return 0;
    if (Opened && (v != Vid || p != Pid))
    {   /* a re-plug: another device must play the rate SBEMU already mixes at */
        Alt save[MAXALT]; Unit su[MAXUNIT]; int sn = NAlt, snu = NUnit, sac = ACIfc, i;
        memcpy(save, Alts, sizeof(save)); memcpy(su, Units, sizeof(su));
        if (!parse(cfg, len)) { memcpy(Alts, save, sizeof(save)); memcpy(Units, su, sizeof(su)); NAlt = sn; NUnit = snu; ACIfc = sac; return 0; }
        for (i = 0; i < NAlt && !alt_has(&Alts[i], (uint32_t)Rate); ++i) {}
        if (Rate && i == NAlt) { memcpy(Alts, save, sizeof(save)); memcpy(Units, su, sizeof(su)); NAlt = sn; NUnit = snu; ACIfc = sac; return 0; }
    }
    else if (!parse(cfg, len)) return 0;
    Dev = di; Vid = v; Pid = p; snprintf(Where, sizeof(Where), "%s", w);
    get_name(di);
    make_name();
    ++Plugged;
    if (Running && Rate)                                            /* re-plugged while SBEMU runs: on again */
    {
        if (USBAUD_SetRate(Rate) == 0) USBAUD_Start();
    }
    return 1;
}
static void cb_gone(int di) { if (di == Dev) { Dev = -1; SetUp = 0; ++Unplugged; FbInc = 0; } }
static int cb_fill(uint8_t* buf, int max)
{
    uint32_t n, bytes, avail, take, put, a;
    Acc += FbInc ? FbInc : Inc;
    n = Acc >> 16; Acc &= 0xFFFF;
    bytes = n * 4;
    if ((int)bytes > (max & ~3)) bytes = (uint32_t)(max & ~3);
    if (!Ring || !RSize) { if (buf) memset(buf, 0, bytes); return (int)bytes; }
    put = (uint32_t)*Put;
    if (put >= RSize) put = 0;
    avail = put >= Rd ? put - Rd : RSize - Rd + put;
    take = avail < bytes ? avail : bytes;
    if (take < bytes) ++Under;
    if (buf)
    {
        a = RSize - Rd;
        if (take <= a) memcpy(buf, Ring + Rd, take);
        else { memcpy(buf, Ring + Rd, a); memcpy(buf + a, Ring, take - a); }
        if (take < bytes) memset(buf + take, 0, bytes - take);
        if (Dev < 0) memset(buf, 0, bytes);                         /* no device (UHCI: TDs to nobody): silence */
    }
    Rd += take; if (Rd >= RSize) Rd -= RSize;
    return (int)bytes;
}
static void cb_feedback(uint32_t v, int len)
{   /* 10.14 (full speed, 3 bytes) or 16.16; accepted within +-12.5 % of the nominal rate */
    uint32_t c[3], lo = Nominal - Nominal / 8, hi = Nominal + Nominal / 8;
    int i;
    c[0] = v << 2; c[1] = v; c[2] = v << 3;
    if (len == 3) c[1] = c[2] = 0;
    for (i = 0; i < 3; ++i) if (c[i] >= lo && c[i] <= hi) { FbInc = c[i]; return; }
}
static const USBPAD_AudioOps Ops = { cb_probe, cb_gone, cb_fill, cb_feedback };

/* ---- the card */
int USBAUD_Open(uint64_t cps, int wait_ms, const char** msg)
{
    const char* m = "";
    USBPAD_SetAudio(&Ops);
    if (!Opened)
    {
        if (!USBPAD_Init(cps, wait_ms, USBPAD_F_AUDIO, &m)) { *msg = m; USBPAD_SetAudio(NULL); return 0; }
        Opened = 1;
    }
    *msg = m;
    return Dev >= 0;
}

void USBAUD_Close(void)
{
    if (!Opened) return;
    USBAUD_Stop();
    USBPAD_Shutdown();
    USBPAD_SetAudio(NULL);
    Opened = 0; Dev = -1; SetUp = 0;
}

const char* USBAUD_Name(void) { return Dev >= 0 ? Name : "USB Audio: no device"; }

int USBAUD_PickRate(int want)
{
    static const uint32_t pref[] = { 44100, 48000, 32000, 22050 };
    int i, k;
    if (want > 0) for (i = 0; i < NAlt; ++i) if (alt_has(&Alts[i], (uint32_t)want)) return want;
    for (k = 0; k < 4; ++k) for (i = 0; i < NAlt; ++i) if (alt_has(&Alts[i], pref[k])) return (int)pref[k];
    return NAlt ? (int)(Alts[0].nrate ? Alts[0].rate[0] : Alts[0].rmin) : 0;
}

int USBAUD_SetRate(int rate)
{
    int i, u, ch;
    Alt* a;
    uint8_t f[3];
    if (Dev < 0) { Rate = rate; return -1; }
    for (i = 0; i < NAlt; ++i)                                     /* the first alt with this rate; adaptive/sync first */
        if (alt_has(&Alts[i], (uint32_t)rate) && Alts[i].sync != 1) break;
    if (i == NAlt) for (i = 0; i < NAlt && !alt_has(&Alts[i], (uint32_t)rate); ++i) {}
    if (i == NAlt) return -1;
    a = &Alts[i]; Chosen = i; Rate = rate;
    if (USBPAD_DevControl(Dev, 0x01, 11, (uint16_t)a->alt, (uint16_t)a->ifc, 0, NULL) != 0) return -2;   /* SET_INTERFACE */
    f[0] = (uint8_t)rate; f[1] = (uint8_t)(rate >> 8); f[2] = (uint8_t)(rate >> 16);
    if (a->ratectl || a->nrate != 1) USBPAD_DevControl(Dev, 0x22, 1, 0x0100, (uint16_t)a->ep, 3, f);   /* stall: fixed rate */
    if (ACIfc >= 0)
        for (u = 0; u < NUnit; ++u)
        {
            if (Units[u].kind != 6 || !from_usb(Units[u].id, 0)) continue;   /* only the playback path */
            for (ch = 0; ch <= 2; ++ch)
            {
                uint8_t z[2] = { 0, 0 };
                uint16_t idx = (uint16_t)(Units[u].id << 8 | ACIfc);
                USBPAD_DevControl(Dev, 0x21, 1, (uint16_t)(0x0100 | ch), idx, 1, z);   /* mute off */
                USBPAD_DevControl(Dev, 0x21, 1, (uint16_t)(0x0200 | ch), idx, 2, z);   /* volume 0 dB */
            }
        }
    Nominal = Inc = (uint32_t)(((uint64_t)rate << 16) / 1000);
    FbInc = 0;
    SetUp = 1;
    return 0;
}

void USBAUD_Ring(char* buf, uint32_t size, volatile unsigned long* lastput)
{
    Ring = buf; RSize = size; Put = lastput; Rd = 0; Acc = 0;
}

int USBAUD_Start(void)
{
    USBPAD_IsoCfg c;
    Alt* a;
    Running = 1;
    if (Dev < 0 || !SetUp || Chosen < 0) return -1;
    a = &Alts[Chosen];
    memset(&c, 0, sizeof(c));
    c.dev = Dev; c.ifc = a->ifc; c.alt = a->alt; c.ep = a->ep; c.mps = a->mps;
    if (a->sync == 1 && a->fbep)
    {
        int r = a->refresh < 1 ? 1 : a->refresh > 4 ? 4 : a->refresh;
        c.fbep = a->fbep; c.fbmps = a->fbmps; c.fbper = 1 << r;
    }
    return USBPAD_IsoStart(&c);
}

void USBAUD_Stop(void) { Running = 0; USBPAD_IsoStop(); }
uint32_t USBAUD_ReadPos(void) { return Rd; }
void USBAUD_Clear(void) { if (Put) Rd = (uint32_t)*Put < RSize ? (uint32_t)*Put : 0; }
int USBAUD_Irq(void)
{   /* ours: the queue is refilled here, not only in writedata, which SBEMU's mixer skips while the ring looks full */
    if (!USBPAD_IsoIrq()) return 0;
    USBPAD_IsoService();
    return 1;
}

void USBAUD_Service(void)
{   /* SBEMU /JOY polls USB in every card interrupt (VJOY_Tick); without it, this does */
    uint32_t p = USBPAD_PollCount();
    if (p == LastPolls) USBPAD_Poll();
    LastPolls = USBPAD_PollCount();
}

int USBAUD_IrqLine(uint8_t* bus, uint8_t* dev, uint8_t* func)
{
    int irq, type;
    if (Dev < 0 || !USBPAD_IsoHc(Dev, bus, dev, func, &irq, &type)) return -1;
    return irq;
}

void USBAUD_GetStats(USBAUD_Stats* s)
{
    USBPAD_IsoInfoT i;
    USBPAD_IsoInfo(&i);
    memset(s, 0, sizeof(*s));
    s->rate = Rate; s->attached = i.attached;
    if (Chosen >= 0) { s->sync = Alts[Chosen].sync; s->feedback = Alts[Chosen].sync == 1 && Alts[Chosen].fbep; }
    s->frames = i.frames; s->under = Under; s->late = i.late; s->errors = i.errors; s->resyncs = i.resyncs; s->irqs = i.irqs;
    s->fbok = i.fbok; s->fbbad = i.fbbad; s->gaps = i.gaps; s->gapmax = i.gapmax; s->plugged = Plugged; s->unplugged = Unplugged;
    s->q16 = FbInc ? FbInc : Inc;
}
