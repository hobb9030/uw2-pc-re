/*
 * Pending C recovery: FUN_1000_5e53 (image 0x05E53, 71 B)
 * Current best (map_tile_in_range): 82 B vs target 71 B.
 *
 * Target asm:
 *   005E53: 55           push bp
 *   005E54: 8bec         mov bp, sp
 *   005E56: 83ec04       sub sp, 4
 *   005E59: 50           push ax
 *   005E5A: 56           push si
 *   005E5B: a1f605       mov ax, word ptr [0x5f6]
 *   005E5E: 8b16f805     mov dx, word ptr [0x5f8]
 *   005E62: 0346fa       add ax, word ptr [bp - 6]
 *   005E65: 8bc8         mov cx, ax
 *   005E67: 40           inc ax
 *   005E68: 8bf0         mov si, ax
 *   005E6A: a0bec1       mov al, byte ptr [0xc1be]
 *   005E6D: 8ec2         mov es, dx
 *   005E6F: 8bd9         mov bx, cx
 *   005E71: 263807       cmp byte ptr es:[bx], al
 *   005E74: 731c         jae 0x5e92
 *   005E76: a0bdc1       mov al, byte ptr [0xc1bd]
 *   005E79: 263804       cmp byte ptr es:[si], al
 *   005E7C: 7208         jb 0x5e86
 *   005E7E: a0bec1       mov al, byte ptr [0xc1be]
 *   005E81: 263804       cmp byte ptr es:[si], al
 *   005E84: 720c         jb 0x5e92
 *   005E86: a0bfc1       mov al, byte ptr [0xc1bf]
 *   005E89: 263804       cmp byte ptr es:[si], al
 *   005E8C: 7304         jae 0x5e92
 *   005E8E: 2bc0         sub ax, ax
 *   005E90: eb03         jmp 0x5e95
 *   005E92: b80100       mov ax, 1
 *   005E95: 5e           pop si
 *   005E96: 8be5         mov sp, bp
 *   005E98: 5d           pop bp
 *   005E99: cb           retf
 */
int _fastcall FUN_1000_5e53(int off)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_1000_ae70 (image 0x0AE70, 64 B)
 * Current best (print_ship_status): 69 B vs target 64 B (char*/struct forms CSE p+0xC).
 *
 * Target asm:
 *   00AE70: 55           push bp
 *   00AE71: 8bec         mov bp, sp
 *   00AE73: 53           push bx
 *   00AE74: f6470c08     test byte ptr [bx + 0xc], 8
 *   00AE78: 7405         je 0xae7f
 *   00AE7A: b8f290       mov ax, 0x90f2
 *   00AE7D: eb0e         jmp 0xae8d
 *   00AE7F: f6470c04     test byte ptr [bx + 0xc], 4
 *   00AE83: 7405         je 0xae8a
 *   00AE85: b8ff90       mov ax, 0x90ff
 *   00AE88: eb03         jmp 0xae8d
 *   00AE8A: b80c91       mov ax, 0x910c
 *   00AE8D: 50           push ax
 *   00AE8E: 90           nop
 *   00AE8F: 0e           push cs
 *   00AE90: e8e49a       call 0x4977
 *   00AE93: 5b           pop bx
 *   00AE94: 8b5efe       mov bx, word ptr [bp - 2]
 *   00AE97: f6470c01     test byte ptr [bx + 0xc], 1
 *   00AE9B: 7405         je 0xaea2
 *   00AE9D: b81991       mov ax, 0x9119
 *   00AEA0: eb03         jmp 0xaea5
 *   00AEA2: b82091       mov ax, 0x9120
 *   00AEA5: 50           push ax
 *   00AEA6: 90           nop
 *   00AEA7: 0e           push cs
 *   00AEA8: e8cc9a       call 0x4977
 *   00AEAB: 5b           pop bx
 *   00AEAC: 8be5         mov sp, bp
 *   00AEAE: 5d           pop bp
 *   00AEAF: cb           retf
 */
void _fastcall FUN_1000_ae70(unsigned char *p)
{
    /* TODO: recover the exact C form; target asm is above. */
}

/*
 * Pending C recovery: FUN_2000_6508 (image 0x16508, 75 B)
 * Current best (init_rect_table): 74 B vs target 75 B; the target keeps shl per iteration (no strength reduction).
 *
 * Target asm:
 *   016508: 56           push si
 *   016509: 2bdb         sub bx, bx
 *   01650B: b103         mov cl, 3
 *   01650D: 8bf3         mov si, bx
 *   01650F: d3e6         shl si, cl
 *   016511: c7840cc2a800 mov word ptr [si - 0x3df4], 0xa8
 *   016517: c7840ec2d801 mov word ptr [si - 0x3df2], 0x1d8
 *   01651D: b104         mov cl, 4
 *   01651F: 8d4706       lea ax, [bx + 6]
 *   016522: d3e0         shl ax, cl
 *   016524: 898410c2     mov word ptr [si - 0x3df0], ax
 *   016528: 051000       add ax, 0x10
 *   01652B: 898412c2     mov word ptr [si - 0x3dee], ax
 *   01652F: 43           inc bx
 *   016530: 83fb0a       cmp bx, 0xa
 *   016533: 7cd6         jl 0x1650b
 *   016535: b103         mov cl, 3
 *   016537: d3e3         shl bx, cl
 *   016539: c7870cc2a800 mov word ptr [bx - 0x3df4], 0xa8
 *   01653F: c7870ec2d801 mov word ptr [bx - 0x3df2], 0x1d8
 *   016545: c78710c23000 mov word ptr [bx - 0x3df0], 0x30
 *   01654B: c78712c25001 mov word ptr [bx - 0x3dee], 0x150
 *   016551: 5e           pop si
 *   016552: cb           retf
 */
void _fastcall FUN_2000_6508(void)
{
    /* TODO: recover the exact C form; target asm is above. */
}

/*
 * Pending C recovery: FUN_3000_32f0 (image 0x232F0, 45 B)
 * Current best (hit_test_72): 44 B (or 49 B nested variant) vs target 45 B.
 *
 * Target asm:
 *   0232F0: 56           push si
 *   0232F1: 8b36eec1     mov si, word ptr [0xc1ee]
 *   0232F5: a0cc08       mov al, byte ptr [0x8cc]
 *   0232F8: 2ae4         sub ah, ah
 *   0232FA: b930fd       mov cx, 0xfd30
 *   0232FD: f7e1         mul cx
 *   0232FF: 2b06eac1     sub ax, word ptr [0xc1ea]
 *   023303: 0307         add ax, word ptr [bx]
 *   023305: 3d4800       cmp ax, 0x48
 *   023308: 730f         jae 0x23319
 *   02330A: 2b7702       sub si, word ptr [bx + 2]
 *   02330D: f7de         neg si
 *   02330F: 83fe48       cmp si, 0x48
 *   023312: 7305         jae 0x23319
 *   023314: b80100       mov ax, 1
 *   023317: 5e           pop si
 *   023318: cb           retf
 *   023319: 2bc0         sub ax, ax
 *   02331B: 5e           pop si
 *   02331C: cb           retf
 */
int _fastcall FUN_3000_32f0(int *p)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_3000_43e0 (image 0x243E0, 30 B)
 * Current best (in_table_19): 24 B vs target 30 B.
 *
 * Target asm:
 *   0243E0: 56           push si
 *   0243E1: 2bdb         sub bx, bx
 *   0243E3: 83fb13       cmp bx, 0x13
 *   0243E6: 7312         jae 0x243fa
 *   0243E8: 8bf3         mov si, bx
 *   0243EA: d1e6         shl si, 1
 *   0243EC: 3984b2b3     cmp word ptr [si - 0x4c4e], ax
 *   0243F0: 7403         je 0x243f5
 *   0243F2: 43           inc bx
 *   0243F3: ebee         jmp 0x243e3
 *   0243F5: b80100       mov ax, 1
 *   0243F8: 5e           pop si
 *   0243F9: cb           retf
 *   0243FA: 2bc0         sub ax, ax
 *   0243FC: 5e           pop si
 *   0243FD: cb           retf
 */
int _fastcall FUN_3000_43e0(int v)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_3000_fac0 (image 0x2FAC0, 51 B)
 * Current best (find_duplicate_byte): 60 B vs target 51 B.
 *
 * Target asm:
 *   02FAC0: 57           push di
 *   02FAC1: 56           push si
 *   02FAC2: 2bd2         sub dx, dx
 *   02FAC4: 8bfb         mov di, bx
 *   02FAC6: 8bc8         mov cx, ax
 *   02FAC8: 83fa04       cmp dx, 4
 *   02FACB: 7d23         jge 0x2faf0
 *   02FACD: 8bf2         mov si, dx
 *   02FACF: eb12         jmp 0x2fae3
 *   02FAD1: 8bda         mov bx, dx
 *   02FAD3: 8a01         mov al, byte ptr [bx + di]
 *   02FAD5: 8bde         mov bx, si
 *   02FAD7: 03df         add bx, di
 *   02FAD9: 3807         cmp byte ptr [bx], al
 *   02FADB: 7506         jne 0x2fae3
 *   02FADD: 8bda         mov bx, dx
 *   02FADF: 3809         cmp byte ptr [bx + di], cl
 *   02FAE1: 7509         jne 0x2faec
 *   02FAE3: 46           inc si
 *   02FAE4: 83fe05       cmp si, 5
 *   02FAE7: 7ce8         jl 0x2fad1
 *   02FAE9: 42           inc dx
 *   02FAEA: ebdc         jmp 0x2fac8
 *   02FAEC: 8a01         mov al, byte ptr [bx + di]
 *   02FAEE: 2ae4         sub ah, ah
 *   02FAF0: 5e           pop si
 *   02FAF1: 5f           pop di
 *   02FAF2: cb           retf
 */
int _fastcall FUN_3000_fac0(int value, unsigned char *p)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}
