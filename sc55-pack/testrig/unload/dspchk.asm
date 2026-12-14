; SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-MUXED
; DSPCHK.COM - test rig only (SBEMU /U): a DIAGNOSE-style Sound Blaster DSP reset at 220h from real mode.
; 1 to 226h, wait, 0 to 226h, then up to ~100 ms for 0AAh at 22Ah (data ready = bit 7 of 22Eh).
; Prints "DSP 220h: found" (errorlevel 1) or "DSP 220h: none" (errorlevel 0). nasm -f bin -o DSPCHK.COM dspchk.asm
org 100h
        mov dx, 226h
        mov al, 1
        out dx, al
        mov cx, 100
.w1:    in al, dx                       ; ~3 us
        loop .w1
        xor al, al
        out dx, al
        mov bx, 2                       ; BIOS ticks (55 ms each): 1..2 ticks
        mov es, [cs:zero]
        mov si, [es:46Ch]
.poll:  mov dx, 22Eh
        in al, dx
        test al, 80h
        jz .t
        mov dx, 22Ah
        in al, dx
        cmp al, 0AAh
        je found
.t:     mov ax, [es:46Ch]
        sub ax, si
        cmp ax, bx
        jb .poll
        mov dx, none
        mov ah, 9
        int 21h
        mov ax, 4C00h
        int 21h
found:  mov dx, yes
        mov ah, 9
        int 21h
        mov ax, 4C01h
        int 21h
zero:   dw 0
none:   db 'DSP 220h: none', 13, 10, '$'
yes:    db 'DSP 220h: found', 13, 10, '$'
