/*
 * Pending C recovery: FUN_1000_d1e1 (image 0x0D1E1, 102 B)
 * Current best (best_crew_field): 100 B vs target 102 B (i save/register allocation).
 *
 * Target asm:
 *   00D1E1: 55           push bp
 *   00D1E2: 8bec         mov bp, sp
 *   00D1E4: 83ec04       sub sp, 4
 *   00D1E7: 50           push ax
 *   00D1E8: 56           push si
 *   00D1E9: 2ae4         sub ah, ah
 *   00D1EB: 8bf0         mov si, ax
 *   00D1ED: 8b1f         mov bx, word ptr [bx]
 *   00D1EF: 8a4014       mov al, byte ptr [bx + si + 0x14]
 *   00D1F2: 8846ff       mov byte ptr [bp - 1], al
 *   00D1F5: 3b1e0ec7     cmp bx, word ptr [0xc70e]
 *   00D1F9: 7544         jne 0xd23f
 *   00D1FB: b003         mov al, 3
 *   00D1FD: 90           nop
 *   00D1FE: 0e           push cs
 *   00D1FF: e84088       call 0x5a42
 *   00D202: 3cff         cmp al, 0xff
 *   00D204: 7417         je 0xd21d
 *   00D206: 90           nop
 *   00D207: 0e           push cs
 *   00D208: e84787       call 0x5952
 *   00D20B: 8bf0         mov si, ax
 *   00D20D: 8a5efa       mov bl, byte ptr [bp - 6]
 *   00D210: 2aff         sub bh, bh
 *   00D212: 8a4014       mov al, byte ptr [bx + si + 0x14]
 *   00D215: 3a46ff       cmp al, byte ptr [bp - 1]
 *   00D218: 7603         jbe 0xd21d
 *   00D21A: 8846ff       mov byte ptr [bp - 1], al
 *   00D21D: b005         mov al, 5
 *   00D21F: 90           nop
 *   00D220: 0e           push cs
 *   00D221: e81e88       call 0x5a42
 *   00D224: 3cff         cmp al, 0xff
 *   00D226: 7417         je 0xd23f
 *   00D228: 90           nop
 *   00D229: 0e           push cs
 *   00D22A: e82587       call 0x5952
 *   00D22D: 8bf0         mov si, ax
 *   00D22F: 8a5efa       mov bl, byte ptr [bp - 6]
 *   00D232: 2aff         sub bh, bh
 *   00D234: 8a4014       mov al, byte ptr [bx + si + 0x14]
 *   00D237: 3a46ff       cmp al, byte ptr [bp - 1]
 *   00D23A: 7603         jbe 0xd23f
 *   00D23C: 8846ff       mov byte ptr [bp - 1], al
 *   00D23F: 8a46ff       mov al, byte ptr [bp - 1]
 *   00D242: 5e           pop si
 *   00D243: 8be5         mov sp, bp
 *   00D245: 5d           pop bp
 *   00D246: cb           retf
 */
unsigned char _fastcall FUN_1000_d1e1(unsigned char i, unsigned char **pp)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_1000_d4a3 (image 0x0D4A3, 79 B)
 * Current best (calc_damage): 79 B vs target 79 B; p goes to SI instead of BX.
 *
 * Target asm:
 *   00D4A3: 55           push bp
 *   00D4A4: 8bec         mov bp, sp
 *   00D4A6: 50           push ax
 *   00D4A7: 53           push bx
 *   00D4A8: 3ad0         cmp dl, al
 *   00D4AA: 751a         jne 0xd4c6
 *   00D4AC: 8b5f02       mov bx, word ptr [bx + 2]
 *   00D4AF: 8a4705       mov al, byte ptr [bx + 5]
 *   00D4B2: 8a5efe       mov bl, byte ptr [bp - 2]
 *   00D4B5: 2aff         sub bh, bh
 *   00D4B7: f6a76ca0     mul byte ptr [bx - 0x5f94]
 *   00D4BB: b96400       mov cx, 0x64
 *   00D4BE: 2bd2         sub dx, dx
 *   00D4C0: f7f1         div cx
 *   00D4C2: 0405         add al, 5
 *   00D4C4: eb28         jmp 0xd4ee
 *   00D4C6: 8a5efe       mov bl, byte ptr [bp - 2]
 *   00D4C9: 2aff         sub bh, bh
 *   00D4CB: 80bf6ca003   cmp byte ptr [bx - 0x5f94], 3
 *   00D4D0: 721a         jb 0xd4ec
 *   00D4D2: 8b5efc       mov bx, word ptr [bp - 4]
 *   00D4D5: 8b5f02       mov bx, word ptr [bx + 2]
 *   00D4D8: b005         mov al, 5
 *   00D4DA: f66704       mul byte ptr [bx + 4]
 *   00D4DD: b96400       mov cx, 0x64
 *   00D4E0: 2bd2         sub dx, dx
 *   00D4E2: f7f1         div cx
 *   00D4E4: 8bc8         mov cx, ax
 *   00D4E6: b00a         mov al, 0xa
 *   00D4E8: 2ac1         sub al, cl
 *   00D4EA: eb02         jmp 0xd4ee
 *   00D4EC: b005         mov al, 5
 *   00D4EE: 8be5         mov sp, bp
 *   00D4F0: 5d           pop bp
 *   00D4F1: cb           retf
 */
unsigned char _fastcall FUN_1000_d4a3(unsigned char a, unsigned char d, unsigned char **p)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}
