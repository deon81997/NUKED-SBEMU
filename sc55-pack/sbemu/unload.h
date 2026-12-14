/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU */
/* unload.h - SBEMU /U: take the resident SBEMU out of memory without a reboot (see unload.c). */
#ifndef SBEMU_UNLOAD_H
#define SBEMU_UNLOAD_H
#include <stdint.h>

/* AMIS functions of the resident SBEMU (INT 2Dh, AH = its multiplex id) */
#define UNLOAD_AMIS_CHECK 0x0B   /* EBX = linear text buffer, ECX = its size, EDX = caller's PSP. CF clear + AL=0 = can go;
                                  * CF set = refused (the reason is in the buffer). Out: EDX = DOS bytes SBEMU holds,
                                  * ESI = extended memory KB (about), EDI = SBEMU's PSP segment */
#define UNLOAD_AMIS_DO    0x0C   /* from the real-mode stub only (DS:BX = 1.25 KB for the DPMI exit), after the /U
                                  * program has ended: everything undone, the DPMI client ends; returns only on failure (CF) */

/* SBEMU /U: the whole run of the non-resident program. Returns the exit code (0 = the resident SBEMU will be gone
 * the moment this program ends, 1 = refused / not loaded, nothing changed). */
int UNLOAD_Main(void);

/* ---- helpers for the resident side (main.c) ---- */
/* a real-mode vector we set to OURS: 1 = still ours, 2 = a later handler with an IBM ISP header chains to us (it can
 * be taken out of the chain), 0 = someone else hooked it (why: "INT 21h: hooked by NAME after SBEMU") */
int  UNLOAD_VecOurs(int vec, uint32_t ours, char* why, int n, const char* what);
/* put OLD back where OURS is: in the IVT, or in the ISP header of the handler that chains to us. 1 done */
int  UNLOAD_VecRestore(int vec, uint32_t ours, uint32_t old);
/* the programs that own memory now (PSP segments), kept when SBEMU goes resident */
void UNLOAD_Snapshot(uint16_t self_psp);
/* a program that went resident after SBEMU (not one of the caller's parents): 1 + its name */
int  UNLOAD_LaterTsr(uint16_t self_psp, uint16_t caller_psp, char* name, int n);
/* the caller must run at the DOS prompt: 1 = its parent is the primary shell */
int  UNLOAD_CallerAtPrompt(uint16_t caller_psp, char* why, int n);
/* files open on, or the current drive being, one of the drive letters in mask (bit 0 = A:): 1 + why */
int  UNLOAD_DrivesBusy(uint32_t mask, char* why, int n);
/* DOS memory blocks owned by psp: bytes (with their MCBs); free = 1 frees them too (the PSP block last) */
uint32_t UNLOAD_DosOwned(uint16_t psp, int free);
/* close every handle in psp's file table (the resident's stdin/out/err + files it opened) */
void UNLOAD_CloseHandles(uint16_t psp);
/* DOS block from DPMI_HighMalloc / DOS 48h (segment only): DOS free, else XMS UMB free */
void UNLOAD_FreeHigh(uint32_t seg);
/* the 8-byte MCB name of the program that owns segment seg ("?" if none) */
void UNLOAD_OwnerName(uint16_t seg, char* out, int n);
/* Windows (enhanced mode) running: 1 */
int  UNLOAD_Windows(void);

#endif
