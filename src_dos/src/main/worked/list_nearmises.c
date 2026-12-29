struct point { int x; int y; };

/*
 * Pending C recovery: FUN_2000_2bd2 (image 0x12BD2, 47 B)
 * Current best (build_crew_index_current): 48 B vs target 47 B.
 *
 * Target asm:
 *   012BD2: 57           push di
 *   012BD3: 56           push si
 *   012BD4: a03914       mov al, byte ptr [0x1439]
 *   012BD7: 2ae4         sub ah, ah
 *   012BD9: a33a07       mov word ptr [0x73a], ax
 *   012BDC: bf0100       mov di, 1
 *   012BDF: 2bdb         sub bx, bx
 *   012BE1: 8a97ad2b     mov dl, byte ptr [bx + 0x2bad]
 *   012BE5: 2af6         sub dh, dh
 *   012BE7: 81faff00     cmp dx, 0xff
 *   012BEB: 7409         je 0x12bf6
 *   012BED: 8bf7         mov si, di
 *   012BEF: d1e6         shl si, 1
 *   012BF1: 89943a07     mov word ptr [si + 0x73a], dx
 *   012BF5: 47           inc di
 *   012BF6: 43           inc bx
 *   012BF7: 83fb1e       cmp bx, 0x1e
 *   012BFA: 7ce5         jl 0x12be1
 *   012BFC: 8bc7         mov ax, di
 *   012BFE: 5e           pop si
 *   012BFF: 5f           pop di
 *   012C00: cb           retf
 */
int _fastcall FUN_2000_2bd2(void)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_2000_2c01 (image 0x12C01, 40 B)
 * Current best (build_crew_index): 39 B vs target 40 B.
 *
 * Target asm:
 *   012C01: 57           push di
 *   012C02: 56           push si
 *   012C03: 2bff         sub di, di
 *   012C05: 8bdf         mov bx, di
 *   012C07: eb16         jmp 0x12c1f
 *   012C09: 8a97ad2b     mov dl, byte ptr [bx + 0x2bad]
 *   012C0D: 2af6         sub dh, dh
 *   012C0F: 81faff00     cmp dx, 0xff
 *   012C13: 7409         je 0x12c1e
 *   012C15: 8bf7         mov si, di
 *   012C17: d1e6         shl si, 1
 *   012C19: 89943a07     mov word ptr [si + 0x73a], dx
 *   012C1D: 47           inc di
 *   012C1E: 43           inc bx
 *   012C1F: 83fb1e       cmp bx, 0x1e
 *   012C22: 7ce5         jl 0x12c09
 *   012C24: 8bc7         mov ax, di
 *   012C26: 5e           pop si
 *   012C27: 5f           pop di
 *   012C28: cb           retf
 */
int _fastcall FUN_2000_2c01(void)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_2000_2dec (image 0x12DEC, 78 B)
 * Current best (within_fleet_range): 77 B vs target 78 B; dist in CX instead of [bp-2].
 *
 * Target asm:
 *   012DEC: 55           push bp
 *   012DED: 8bec         mov bp, sp
 *   012DEF: 50           push ax
 *   012DF0: 56           push si
 *   012DF1: 8b4606       mov ax, word ptr [bp + 6]
 *   012DF4: 8b1e6ec7     mov bx, word ptr [0xc76e]
 *   012DF8: 3907         cmp word ptr [bx], ax
 *   012DFA: 7d0a         jge 0x12e06
 *   012DFC: 8bd8         mov bx, ax
 *   012DFE: 8b366ec7     mov si, word ptr [0xc76e]
 *   012E02: 2b1c         sub bx, word ptr [si]
 *   012E04: eb04         jmp 0x12e0a
 *   012E06: 8b1f         mov bx, word ptr [bx]
 *   012E08: 2bd8         sub bx, ax
 *   012E0A: 8b4608       mov ax, word ptr [bp + 8]
 *   012E0D: 8b366ec7     mov si, word ptr [0xc76e]
 *   012E11: 394402       cmp word ptr [si + 2], ax
 *   012E14: 7d07         jge 0x12e1d
 *   012E16: 8bd0         mov dx, ax
 *   012E18: 2b5402       sub dx, word ptr [si + 2]
 *   012E1B: eb05         jmp 0x12e22
 *   012E1D: 8b5402       mov dx, word ptr [si + 2]
 *   012E20: 2bd0         sub dx, ax
 *   012E22: 3b5efe       cmp bx, word ptr [bp - 2]
 *   012E25: 7f0a         jg 0x12e31
 *   012E27: 3b56fe       cmp dx, word ptr [bp - 2]
 *   012E2A: 7f05         jg 0x12e31
 *   012E2C: b80100       mov ax, 1
 *   012E2F: eb02         jmp 0x12e33
 *   012E31: 2bc0         sub ax, ax
 *   012E33: 5e           pop si
 *   012E34: 8be5         mov sp, bp
 *   012E36: 5d           pop bp
 *   012E37: ca0400       retf 4
 */
int _fastcall FUN_2000_2dec(int dist, struct point pos)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_2000_2f0e (image 0x12F0E, 61 B)
 * Current best (build_port_index): 71 B vs target 61 B; strength reduction.
 *
 * Target asm:
 *   012F0E: 55           push bp
 *   012F0F: 8bec         mov bp, sp
 *   012F11: 83ec04       sub sp, 4
 *   012F14: 57           push di
 *   012F15: 56           push si
 *   012F16: 2ac0         sub al, al
 *   012F18: 9aee590000   lcall 0, 0x59ee
 *   012F1D: 8946fe       mov word ptr [bp - 2], ax
 *   012F20: 2bf6         sub si, si
 *   012F22: 8bde         mov bx, si
 *   012F24: eb17         jmp 0x12f3d
 *   012F26: 8b7efe       mov di, word ptr [bp - 2]
 *   012F29: f6451310     test byte ptr [di + 0x13], 0x10
 *   012F2D: 7409         je 0x12f38
 *   012F2F: 8bfb         mov di, bx
 *   012F31: d1e7         shl di, 1
 *   012F33: 89b53a07     mov word ptr [di + 0x73a], si
 *   012F37: 43           inc bx
 *   012F38: 8346fe14     add word ptr [bp - 2], 0x14
 *   012F3C: 46           inc si
 *   012F3D: 81fe8200     cmp si, 0x82
 *   012F41: 7ce3         jl 0x12f26
 *   012F43: 8bc3         mov ax, bx
 *   012F45: 5e           pop si
 *   012F46: 5f           pop di
 *   012F47: 8be5         mov sp, bp
 *   012F49: 5d           pop bp
 *   012F4A: cb           retf
 */
int _fastcall FUN_2000_2f0e(void)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_2000_2f4b (image 0x12F4B, 81 B)
 * Current best (build_portmeta_index): 84/85 B vs target 81 B; strength reduction/array access.
 *
 * Target asm:
 *   012F4B: 55           push bp
 *   012F4C: 8bec         mov bp, sp
 *   012F4E: 83ec06       sub sp, 6
 *   012F51: 57           push di
 *   012F52: 56           push si
 *   012F53: a0320e       mov al, byte ptr [0xe32]
 *   012F56: 9afe590000   lcall 0, 0x59fe
 *   012F5B: 8946fc       mov word ptr [bp - 4], ax
 *   012F5E: 803e370706   cmp byte ptr [0x737], 6
 *   012F63: 720c         jb 0x12f71
 *   012F65: 803e370709   cmp byte ptr [0x737], 9
 *   012F6A: 7305         jae 0x12f71
 *   012F6C: ba0400       mov dx, 4
 *   012F6F: eb03         jmp 0x12f74
 *   012F71: ba0300       mov dx, 3
 *   012F74: 2bff         sub di, di
 *   012F76: 8bf7         mov si, di
 *   012F78: eb16         jmp 0x12f90
 *   012F7A: 8b5efc       mov bx, word ptr [bp - 4]
 *   012F7D: 8a401d       mov al, byte ptr [bx + si + 0x1d]
 *   012F80: 3cff         cmp al, 0xff
 *   012F82: 740b         je 0x12f8f
 *   012F84: 2ae4         sub ah, ah
 *   012F86: 8bdf         mov bx, di
 *   012F88: d1e3         shl bx, 1
 *   012F8A: 89873a07     mov word ptr [bx + 0x73a], ax
 *   012F8E: 47           inc di
 *   012F8F: 46           inc si
 *   012F90: 3bd6         cmp dx, si
 *   012F92: 7fe6         jg 0x12f7a
 *   012F94: 8bc7         mov ax, di
 *   012F96: 5e           pop si
 *   012F97: 5f           pop di
 *   012F98: 8be5         mov sp, bp
 *   012F9A: 5d           pop bp
 *   012F9B: cb           retf
 */
int _fastcall FUN_2000_2f4b(void)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}
