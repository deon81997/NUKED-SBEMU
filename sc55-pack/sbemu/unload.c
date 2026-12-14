/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU */
/* unload.c - SBEMU /U: unload the resident SBEMU without rebooting.
 *
 * Idea (upstream crazii/SBEMU 74517bc /U, reworked for this fork's much bigger TSR): the resident SBEMU is an HDPMI
 * client that never ended (INT 21h 31h from real mode). Ending a DPMI client is only safe while it is HDPMI's
 * CURRENT client, so the /U program never touches the resident copy itself:
 *   1. SBEMU /U asks the resident copy (AMIS function 0Bh) whether it can go: every vector it set must still point
 *      at it (or be reachable through a later handler's IBM ISP header), no program may have gone resident after
 *      it, /U must run at the DOS prompt (not from MENU / a game / a DOS box), no file may be open on its USB drive
 *      letters. Refused = nothing changed, the reason is printed, exit code 1.
 *   2. OK: /U builds a small real-mode stub in a DOS block of its own (fake PSP + code, unloadrm.asm), points its
 *      own PSP's terminate address there, prints the result and ends. HDPMI gives /U's client back; the resident
 *      SBEMU is the current client again.
 *   3. DOS "returns" into the stub: it makes its block the current PSP and calls AMIS function 0Ch. The resident
 *      SBEMU (main.c MAIN_Unload) checks again, undoes everything in reverse install order, frees its DOS memory
 *      and ends its DPMI client with exit(0) (HDPMI frees its extended memory, descriptors and callbacks). HDPMI
 *      ends the current PSP = the stub's block with INT 21h 4Ch, which frees it and returns to where /U would
 *      have returned (the shell, or the pad-layout INT 21h stub that ran /U's EXEC).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <go32.h>
#include <dpmi.h>
#include "dpmi/dpmi.h"
#include "dpmi/xms.h"
#include "unload.h"

#define PROG "SBEMU"
static const char UNLOAD_Sig[16] = "Crazii  SBEMU   ";

static int dos21(DPMI_REG* r) { return DPMI_CallRealModeINT(0x21, r) == 0 && !(r->w.flags & CPU_CFLAG); }

/* ------------------------------------------------------------------ MCB chain */
static uint16_t first_mcb(void)
{
    DPMI_REG r = {0};
    r.h.ah = 0x52;
    DPMI_CallRealModeINT(0x21, &r);
    return DPMI_LoadW(DPMI_SEGOFF2L(r.w.es, r.w.bx) - 2);
}
/* UMB link on while walking (DOS=UMB: upper blocks are in the same chain); returns the old state */
static int umb_link(int on)
{
    DPMI_REG r = {0};
    int old;
    r.w.ax = 0x5802;
    old = dos21(&r) ? r.h.al : 0;
    memset(&r, 0, sizeof r); r.w.ax = 0x5803; r.w.bx = (uint16_t)on;
    dos21(&r);
    return old;
}
/* calls fn for every block: seg = MCB segment, owner, paragraphs; fn returns 1 = stop */
typedef int (*mcb_fn)(uint16_t mcb, uint16_t owner, uint16_t paras, void* user);
static void mcb_walk(mcb_fn fn, void* user)
{
    int link = umb_link(1), hops;
    uint16_t m = first_mcb();
    for(hops = 0; hops < 4096; ++hops)
    {
        uint32_t l = (uint32_t)m << 4;
        uint8_t t = DPMI_LoadB(l);
        uint16_t owner = DPMI_LoadW(l + 1), paras = DPMI_LoadW(l + 3);
        if(t != 'M' && t != 'Z') break;
        if(fn(m, owner, paras, user)) break;
        if(t == 'Z') break;
        m = (uint16_t)(m + paras + 1);
    }
    umb_link(link);
}
static int is_psp(uint16_t seg)
{
    uint32_t mcb = ((uint32_t)seg - 1) << 4;
    if(seg < 0x40) return 0;
    if(DPMI_LoadB(mcb) != 'M' && DPMI_LoadB(mcb) != 'Z') return 0;
    return DPMI_LoadW(mcb + 1) == seg && DPMI_LoadW((uint32_t)seg << 4) == 0x20CD;
}
typedef struct { uint16_t seg, owner; } OwnerQ;
static int owner_cb(uint16_t mcb, uint16_t owner, uint16_t paras, void* user)
{
    OwnerQ* f = (OwnerQ*)user;
    if(f->seg > mcb && f->seg <= mcb + paras) { f->owner = owner; return 1; }
    return 0;
}
void UNLOAD_OwnerName(uint16_t seg, char* out, int n)
{
    OwnerQ f = { seg, 0 };
    int i;
    snprintf(out, n, "?");
    mcb_walk(owner_cb, &f);
    if(f.owner == 0) { snprintf(out, n, "free memory"); return; }
    if(f.owner == 8) { snprintf(out, n, "DOS"); return; }
    if(f.owner < 0x40 || !is_psp(f.owner)) { snprintf(out, n, "segment %04X", f.owner); return; }
    {
        char b[9];
        DPMI_LMemcpy(DPMI_PTR2L(b), (((uint32_t)f.owner - 1) << 4) + 8, 8);
        b[8] = 0;
        for(i = 0; i < 8 && b[i] >= ' '; ++i) {}
        b[i] = 0;
        snprintf(out, n, "%s", b[0] ? b : "a program");
    }
}

/* ------------------------------------------------------------------ vectors */
static uint32_t ivt(int vec) { return DPMI_LoadD((uint32_t)vec * 4); }
static uint32_t far2lin(uint32_t f) { return ((f >> 16) << 4) + (f & 0xFFFF); }
/* IBM Interrupt Sharing Protocol header at f: EB 10 (jmp short) | next dd | 'KB' */
static int isp(uint32_t f) { uint32_t l = far2lin(f); return l && DPMI_LoadB(l) == 0xEB && DPMI_LoadW(l + 6) == 0x424B; }
/* the ISP handler whose "next" is ours: its linear address, 0 none */
static uint32_t isp_before(int vec, uint32_t ours)
{
    uint32_t h = ivt(vec);
    int hops;
    for(hops = 0; hops < 32 && h && h != ours && isp(h); ++hops)
    {
        uint32_t next = DPMI_LoadD(far2lin(h) + 2);
        if(next == ours) return far2lin(h);
        h = next;
    }
    return 0;
}
int UNLOAD_VecOurs(int vec, uint32_t ours, char* why, int n, const char* what)
{
    char name[24];
    uint32_t now = ivt(vec);
    if(now == ours) return 1;
    if(isp_before(vec, ours)) return 2;
    UNLOAD_OwnerName((uint16_t)(now >> 16), name, sizeof name);
    snprintf(why, n, "INT %02Xh (%s) was hooked after SBEMU by %s (%04X:%04X)", vec, what, name, (unsigned)(now >> 16), (unsigned)(now & 0xFFFF));
    return 0;
}
int UNLOAD_VecRestore(int vec, uint32_t ours, uint32_t old)
{
    uint32_t l;
    if(ivt(vec) == ours) { DPMI_StoreD((uint32_t)vec * 4, old); return 1; }
    if((l = isp_before(vec, ours)) != 0) { DPMI_StoreD(l + 2, old); return 1; }
    return 0;
}

/* ------------------------------------------------------------------ programs */
#define UNLOAD_SNAP 96
static uint16_t Snap[UNLOAD_SNAP];
static int SnapN;
static int snap_cb(uint16_t mcb, uint16_t owner, uint16_t paras, void* user)
{
    int i;
    (void)mcb; (void)paras;
    if(owner < 0x40 || owner == *(uint16_t*)user) return 0;
    for(i = 0; i < SnapN; ++i) if(Snap[i] == owner) return 0;
    if(SnapN < UNLOAD_SNAP) Snap[SnapN++] = owner;
    return 0;
}
void UNLOAD_Snapshot(uint16_t self_psp)
{
    SnapN = 0;
    mcb_walk(snap_cb, &self_psp);
}
static int ancestor(uint16_t caller, uint16_t p)
{
    int hops;
    for(hops = 0; hops < 24 && caller >= 0x40; ++hops)
    {
        uint16_t parent;
        if(caller == p) return 1;
        parent = DPMI_LoadW(((uint32_t)caller << 4) + 0x16);
        if(parent == caller) break;
        caller = parent;
    }
    return 0;
}
typedef struct { uint16_t self, caller, found; } LaterQ;
static int later_cb(uint16_t mcb, uint16_t owner, uint16_t paras, void* user)
{
    LaterQ* q = (LaterQ*)user;
    int i;
    (void)mcb; (void)paras;
    if(owner < 0x40 || owner == q->self || !is_psp(owner) || ancestor(q->caller, owner)) return 0;
    for(i = 0; i < SnapN; ++i) if(Snap[i] == owner) return 0;
    q->found = owner;
    return 1;
}
int UNLOAD_LaterTsr(uint16_t self_psp, uint16_t caller_psp, char* name, int n)
{
    LaterQ q = { self_psp, caller_psp, 0 };
    mcb_walk(later_cb, &q);
    if(!q.found) return 0;
    UNLOAD_OwnerName(q.found, name, n);
    return 1;
}
int UNLOAD_CallerAtPrompt(uint16_t caller_psp, char* why, int n)
{
    uint16_t parent = DPMI_LoadW(((uint32_t)caller_psp << 4) + 0x16), pp;
    char name[24];
    if(parent < 0x40) return 1;
    pp = DPMI_LoadW(((uint32_t)parent << 4) + 0x16);
    if(pp == parent || pp < 0x40) return 1;                     /* parent = the primary shell */
    UNLOAD_OwnerName(parent, name, sizeof name);
    snprintf(why, n, "SBEMU /U was started from %s: run it at the DOS prompt (quit MENU, shells and games first)", name);
    return 0;
}
int UNLOAD_Windows(void)
{
    DPMI_REG r = {0};
    r.w.ax = 0x1600;
    DPMI_CallRealModeINT(0x2F, &r);
    return r.h.al != 0 && r.h.al != 0x80;
}

/* ------------------------------------------------------------------ drives, files */
int UNLOAD_DrivesBusy(uint32_t mask, char* why, int n)
{
    DPMI_REG r = {0};
    uint32_t lol, sft;
    int hops;
    if(!mask) return 0;
    r.h.ah = 0x19;
    DPMI_CallRealModeINT(0x21, &r);
    if(mask & (1UL << r.h.al)) { snprintf(why, n, "%c: (a USB drive of SBEMU) is the current drive: change to another drive first", 'A' + r.h.al); return 1; }
    memset(&r, 0, sizeof r); r.h.ah = 0x52;
    DPMI_CallRealModeINT(0x21, &r);
    lol = DPMI_SEGOFF2L(r.w.es, r.w.bx);
    sft = DPMI_LoadD(lol + 4);
    for(hops = 0; hops < 64 && (sft & 0xFFFF) != 0xFFFF; ++hops)
    {
        uint32_t t = far2lin(sft);
        int cnt = DPMI_LoadW(t + 4), i, esz = 0x3B;
        for(i = 0; i < cnt; ++i)
        {
            uint32_t e = t + 6 + (uint32_t)i * esz;
            uint16_t refs = DPMI_LoadW(e), info = DPMI_LoadW(e + 5);
            int drv = info & 0x3F;
            if(refs == 0 || refs == 0xFFFF || (info & 0x80)) continue;   /* free / a device */
            if(drv < 32 && (mask & (1UL << drv)))
            {
                char nm[12];
                DPMI_LMemcpy(DPMI_PTR2L(nm), e + 0x20, 11); nm[11] = 0;
                snprintf(why, n, "a file is open on %c: (%.8s.%.3s, a USB drive of SBEMU): close it first", 'A' + drv, nm, nm + 8);
                return 1;
            }
        }
        sft = DPMI_LoadD(t);
    }
    return 0;
}

/* ------------------------------------------------------------------ DOS memory */
typedef struct { uint16_t psp; int ns; uint32_t bytes; uint16_t segs[128]; } OwnedQ;
static int owned_cb(uint16_t mcb, uint16_t owner, uint16_t paras, void* user)
{
    OwnedQ* q = (OwnedQ*)user;
    if(owner != q->psp) return 0;
    q->bytes += ((uint32_t)paras + 1) * 16;
    if(q->ns < 128) q->segs[q->ns++] = (uint16_t)(mcb + 1);
    return 0;
}
uint32_t UNLOAD_DosOwned(uint16_t psp, int free_them)
{
    static OwnedQ q;
    int i, ns;
    uint16_t* segs = q.segs;
    q.psp = psp; q.ns = 0; q.bytes = 0;
    mcb_walk(owned_cb, &q);
    ns = q.ns;
    if(free_them)
    {
        for(i = 0; i < ns; ++i)                                 /* the PSP block last */
            if(segs[i] != psp) UNLOAD_FreeHigh(segs[i]);
        for(i = 0; i < ns; ++i)
            if(segs[i] == psp) UNLOAD_FreeHigh(segs[i]);
    }
    return q.bytes;
}
void UNLOAD_FreeHigh(uint32_t seg)
{
    DPMI_REG r = {0};
    if(!seg) return;
    if((seg & 0xFFFF0000UL) != 0xFFFF0000UL)
    {
        r.h.ah = 0x49; r.w.es = (uint16_t)seg;
        if(dos21(&r)) return;
    }
    XMS_FreeUMB((uint16_t)seg);
}
void UNLOAD_CloseHandles(uint16_t psp)
{
    DPMI_REG r = {0};
    uint16_t cur, n, i;
    uint32_t jft;
    r.h.ah = 0x62; DPMI_CallRealModeINT(0x21, &r); cur = r.w.bx;
    n = DPMI_LoadW(((uint32_t)psp << 4) + 0x32);
    jft = far2lin(DPMI_LoadD(((uint32_t)psp << 4) + 0x34));
    if(n > 255 || !jft) return;
    memset(&r, 0, sizeof r); r.h.ah = 0x50; r.w.bx = psp; DPMI_CallRealModeINT(0x21, &r);
    for(i = 0; i < n; ++i)
        if(DPMI_LoadB(jft + i) != 0xFF)
        {
            memset(&r, 0, sizeof r); r.h.ah = 0x3E; r.w.bx = i; DPMI_CallRealModeINT(0x21, &r);
        }
    memset(&r, 0, sizeof r); r.h.ah = 0x50; r.w.bx = cur; DPMI_CallRealModeINT(0x21, &r);
}

/* ------------------------------------------------------------------ SBEMU /U (the program that asks) */
/* testrig/unload/unloadrm.asm, the code part (bytes 100h..18Fh of the block; the rest is zeros) */
static const uint8_t UNLOAD_Stub[0x90] = {
0x8C, 0xC8, 0x8E, 0xD8, 0x8E, 0xC0, 0xFA, 0x8E, 0xD0, 0xBC, 0x90, 0x08, 0xFB, 0x89, 0xC3, 0xB4, 0x50, 0xCD, 0x21, 0xA1,
0x28, 0x01, 0xBB, 0x90, 0x01, 0xF9, 0xCD, 0x2D, 0xBA, 0x2A, 0x01, 0xB4, 0x09, 0xCD, 0x21, 0xB8, 0x01, 0x4C, 0xCD, 0x21,
0x00, 0x00, 0x0D, 0x0A, 0x53, 0x42, 0x45, 0x4D, 0x55, 0x20, 0x2F, 0x55, 0x3A, 0x20, 0x74, 0x68, 0x65, 0x20, 0x6C, 0x6F,
0x61, 0x64, 0x65, 0x64, 0x20, 0x53, 0x42, 0x45, 0x4D, 0x55, 0x20, 0x72, 0x65, 0x66, 0x75, 0x73, 0x65, 0x64, 0x20, 0x61,
0x74, 0x20, 0x74, 0x68, 0x65, 0x20, 0x6C, 0x61, 0x73, 0x74, 0x20, 0x73, 0x74, 0x65, 0x70, 0x20, 0x61, 0x6E, 0x64, 0x20,
0x73, 0x74, 0x61, 0x79, 0x73, 0x20, 0x6C, 0x6F, 0x61, 0x64, 0x65, 0x64, 0x20, 0x28, 0x73, 0x65, 0x65, 0x20, 0x53, 0x42,
0x45, 0x4D, 0x55, 0x20, 0x2F, 0x55, 0x20, 0x61, 0x67, 0x61, 0x69, 0x6E, 0x29, 0x2E, 0x0D, 0x0A, 0x24, 0x90, 0x90, 0x90,
0x90, 0x90, 0x90, 0x90 };
#define UNLOAD_STUB_AMIS  0x128      /* block offset of the "amis" word */
#define UNLOAD_STUB_PARAS 0x89       /* 100h PSP + 790h code, exit memory, stack */

/* the primary shell's environment: NAME=... taken out (utility.c's setenv only adds / replaces) */
static void env_remove(const char* name)
{
    DPMI_REG r = {0};
    uint16_t psp, parent, env, size;
    int nl = (int)strlen(name), i = 0;
    char* b;
    r.h.ah = 0x62; DPMI_CallRealModeINT(0x21, &r);
    parent = r.w.bx;
    do { psp = parent; parent = DPMI_LoadW(((uint32_t)psp << 4) + 0x16); } while(parent != psp && parent >= 0x40);
    env = DPMI_LoadW(((uint32_t)psp << 4) + 0x2C);
    if(env < 0x40) return;
    size = (uint16_t)(DPMI_LoadW(((uint32_t)(env - 1) << 4) + 3) << 4);
    if(!(b = (char*)malloc(size + 2))) return;
    DPMI_LMemcpy(DPMI_PTR2L(b), (uint32_t)env << 4, size);
    b[size] = b[size + 1] = 0;
    while(i < size && b[i])
    {
        int len = (int)strlen(b + i) + 1;
        if(!strnicmp(b + i, name, nl) && b[i + nl] == '=')
        {
            memmove(b + i, b + i + len, size - i - len);
            memset(b + size - len, 0, len);
            DPMI_LMemcpy((uint32_t)env << 4, DPMI_PTR2L(b), size);
            break;
        }
        i += len;
    }
    free(b);
}

static int find_resident(void)
{
    int id;
    for(id = 1; id <= 0xFF; ++id)
    {
        DPMI_REG r = {0};
        char s[16];
        r.h.ah = (uint8_t)id;
        DPMI_CallRealModeINT(0x2D, &r);
        if(r.h.al != 0xFF) continue;
        DPMI_LMemcpy(DPMI_PTR2L(s), DPMI_SEGOFF2L(r.w.dx, r.w.di), 16);
        if(!memcmp(s, UNLOAD_Sig, 16)) return id;
    }
    return -1;
}

int UNLOAD_Main(void)
{
    DPMI_REG r = {0};
    uint16_t me = (uint16_t)(_go32_info_block.linear_address_of_original_psp >> 4), seg;
    uint32_t blk, dosbytes, extkb, tb = _go32_info_block.linear_address_of_transfer_buffer;
    int id = find_resident(), i;
    char why[400];

    if(id < 0) { printf("%s is not loaded: nothing to unload.\n", PROG); return 1; }
    memset(why, 0, sizeof why);
    DPMI_LMemcpy(tb, DPMI_PTR2L(why), sizeof why);
    r.h.ah = (uint8_t)id; r.h.al = UNLOAD_AMIS_CHECK;
    r.d.ebx = tb; r.d.ecx = sizeof why; r.d.edx = me;
    r.w.flags |= CPU_CFLAG;
    DPMI_CallRealModeINT(0x2D, &r);
    if(r.h.al == UNLOAD_AMIS_CHECK)
    {
        printf("%s: the loaded %s is older and cannot be unloaded: reboot to remove it.\n", PROG, PROG);
        return 1;
    }
    DPMI_LMemcpy(DPMI_PTR2L(why), tb, sizeof why);
    why[sizeof why - 1] = 0;
    if(r.w.flags & CPU_CFLAG)
    {
        printf("%s was NOT unloaded (nothing changed): %s.\n", PROG, why[0] ? why : "the loaded SBEMU refused");
        return 1;
    }
    dosbytes = r.d.edx; extkb = r.d.esi;
    {   /* BLASTER as it was before SBEMU set it (at 256 in the answer; "\1" = there was none) */
        char old[128];
        memcpy(old, why + 256, sizeof old); old[sizeof old - 1] = 0;
        if(old[0] == 1) env_remove("BLASTER");
        else if(old[0]) { env_remove("BLASTER"); setenv("BLASTER", old, 1); }
    }

    /* the stub's block: allocated with DOS itself (not DPMI 0100h, which HDPMI may take back with this client) */
    memset(&r, 0, sizeof r); r.h.ah = 0x48; r.w.bx = UNLOAD_STUB_PARAS;
    if(!dos21(&r)) { printf("%s was NOT unloaded (nothing changed): no %u bytes of DOS memory for the unload step.\n", PROG, UNLOAD_STUB_PARAS * 16); return 1; }
    seg = r.w.ax; blk = (uint32_t)seg << 4;
    {
        uint8_t z[256];
        uint32_t mine = (uint32_t)me << 4;
        memset(z, 0, sizeof z);
        for(i = 0; i < UNLOAD_STUB_PARAS * 16; i += 256) DPMI_LMemcpy(blk + i, DPMI_PTR2L(z), 256);
        DPMI_StoreW(blk + 0x00, 0x20CD);
        DPMI_StoreW(blk + 0x02, (uint16_t)(seg + UNLOAD_STUB_PARAS));
        DPMI_LMemcpy(blk + 0x05, mine + 0x05, 5);             /* CALL FAR to DOS */
        DPMI_LMemcpy(blk + 0x0A, mine + 0x0A, 12);            /* INT 22h (where /U returns), 23h, 24h */
        DPMI_StoreW(blk + 0x16, DPMI_LoadW(mine + 0x16));     /* parent */
        for(i = 0; i < 20; ++i) DPMI_StoreB(blk + 0x18 + i, 0xFF);   /* no open handles */
        DPMI_StoreW(blk + 0x2C, 0);                           /* no environment */
        DPMI_StoreW(blk + 0x32, 20);
        DPMI_StoreD(blk + 0x34, ((uint32_t)seg << 16) | 0x18);
        DPMI_StoreD(blk + 0x38, 0xFFFFFFFFUL);
        DPMI_StoreB(blk + 0x50, 0xCD); DPMI_StoreB(blk + 0x51, 0x21); DPMI_StoreB(blk + 0x52, 0xCB);
        DPMI_StoreB(blk + 0x81, 0x0D);
        DPMI_LMemcpy(blk + 0x100, DPMI_PTR2L((void*)UNLOAD_Stub), sizeof UNLOAD_Stub);
        DPMI_StoreW(blk + UNLOAD_STUB_AMIS, (uint16_t)((id << 8) | UNLOAD_AMIS_DO));
        DPMI_StoreW(blk - 16 + 1, seg);                       /* owner = itself: survives the end of /U */
        DPMI_LMemcpy(blk - 16 + 8, DPMI_PTR2L("SBEMU-U\0"), 8);
        DPMI_StoreD(mine + 0x0A, ((uint32_t)seg << 16) | 0x100);   /* /U ends -> the stub */
    }
    printf("%s unloaded: %lu KB of DOS memory (conventional + upper) and about %lu KB of extended memory are free again.\n",
        PROG, (unsigned long)((dosbytes + 1023) / 1024), (unsigned long)extkb);
    fflush(stdout);
    return 0;
}
