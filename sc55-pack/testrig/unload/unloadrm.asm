; SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
; unloadrm.asm - SBEMU /U real-mode stub (nasm -f bin -o unloadrm.bin unloadrm.asm; bytes in sbemu/unload.c).
; SBEMU /U puts this in a DOS block of its own (block = fake PSP at 0, this code at 100h, owner = the block) and points
; its own PSP's terminate address (PSP:0Ah) here. When the /U program has ended (HDPMI gave its DPMI client back, so the
; resident SBEMU is HDPMI's current client again), DOS comes here: the block becomes the current PSP, INT 2Dh function
; 0Ch asks the resident SBEMU to undo everything and end its DPMI client - HDPMI then ends this PSP with INT 21h 4Ch,
; which frees this block and returns where /U would have returned (copied to our PSP:0Ah). Only on failure we come back.
bits 16
org 100h
start:
        mov ax, cs
        mov ds, ax
        mov es, ax
        cli
        mov ss, ax
        mov sp, stktop
        sti
        mov bx, ax
        mov ah, 50h                     ; set PSP: this block
        int 21h
        mov ax, [amis]                  ; AH = SBEMU's multiplex id, AL = 0Ch
        mov bx, exitmem                 ; DS:BX = memory for the DPMI client's exit (1 KB stack at its start)
        stc
        int 2Dh                         ; does not come back when it worked
        mov dx, failmsg
        mov ah, 9
        int 21h
        mov ax, 4C01h
        int 21h
        align 2
amis:   dw 0                            ; patched by SBEMU /U (offset written in unload.c: UNLOAD_STUB_AMIS)
failmsg: db 13, 10, 'SBEMU /U: the loaded SBEMU refused at the last step and stays loaded (see SBEMU /U again).', 13, 10, '$'
        align 16
exitmem: times 1280 db 0
        times 512 db 0
stktop:
