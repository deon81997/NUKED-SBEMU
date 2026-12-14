; SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-MUXED
; HOOK2D.COM - test rig only (SBEMU /U): a TSR that hooks INT 2Dh (SBEMU's AMIS vector) the plain way (no IBM ISP
; header), so SBEMU /U must refuse and leave everything as it was. nasm -f bin -o HOOK2D.COM hook2d.asm
org 100h
        jmp start
old:    dd 0
h2d:    jmp far [cs:old]
start:  mov ax, 352Dh
        int 21h
        mov [old], bx
        mov [old+2], es
        mov ax, 252Dh
        mov dx, h2d
        int 21h
        mov es, [2Ch]
        mov ah, 49h
        int 21h
        mov dx, msg
        mov ah, 9
        int 21h
        mov dx, (start - $$ + 100h + 15) / 16
        mov ax, 3100h
        int 21h
msg:    db 'HOOK2D: INT 2Dh hooked, resident', 13, 10, '$'
