/*
 * Pending C recovery: FUN_1000_d302 (image 0x0D302, 108 B)
 * Current best (oct_distance): 98 B vs target 108 B; extra spills / register allocation.
 *
 * Target asm:
 *   00D302: 55           push bp
 *   00D303: 8bec         mov bp, sp
 *   00D305: 83ec08       sub sp, 8
 *   00D308: 53           push bx
 *   00D309: 52           push dx
 *   00D30A: 50           push ax
 *   00D30B: 57           push di
 *   00D30C: 8946fc       mov word ptr [bp - 4], ax
 *   00D30F: b90200       mov cx, 2
 *   00D312: 99           cdq
 *   00D313: f7f9         idiv cx
 *   00D315: 8bda         mov bx, dx
 *   00D317: 8b46f4       mov ax, word ptr [bp - 0xc]
 *   00D31A: d1e0         shl ax, 1
 *   00D31C: 03d8         add bx, ax
 *   00D31E: 8b46f6       mov ax, word ptr [bp - 0xa]
 *   00D321: 8946fa       mov word ptr [bp - 6], ax
 *   00D324: 99           cdq
 *   00D325: f7f9         idiv cx
 *   00D327: 8bfa         mov di, dx
 *   00D329: 8b4606       mov ax, word ptr [bp + 6]
 *   00D32C: d1e0         shl ax, 1
 *   00D32E: 03f8         add di, ax
 *   00D330: 8b46f2       mov ax, word ptr [bp - 0xe]
 *   00D333: 3946f6       cmp word ptr [bp - 0xa], ax
 *   00D336: 7f08         jg 0xd340
 *   00D338: 8b46fc       mov ax, word ptr [bp - 4]
 *   00D33B: 2b46fa       sub ax, word ptr [bp - 6]
 *   00D33E: eb06         jmp 0xd346
 *   00D340: 8b46fa       mov ax, word ptr [bp - 6]
 *   00D343: 2b46fc       sub ax, word ptr [bp - 4]
 *   00D346: 8946fe       mov word ptr [bp - 2], ax
 *   00D349: 3bfb         cmp di, bx
 *   00D34B: 7f06         jg 0xd353
 *   00D34D: 8bc3         mov ax, bx
 *   00D34F: 2bc7         sub ax, di
 *   00D351: eb04         jmp 0xd357
 *   00D353: 8bc7         mov ax, di
 *   00D355: 2bc3         sub ax, bx
 *   00D357: 3b46fe       cmp ax, word ptr [bp - 2]
 *   00D35A: 7d03         jge 0xd35f
 *   00D35C: 8b46fe       mov ax, word ptr [bp - 2]
 *   00D35F: 0346fe       add ax, word ptr [bp - 2]
 *   00D362: 99           cdq
 *   00D363: 2bc2         sub ax, dx
 *   00D365: d1f8         sar ax, 1
 *   00D367: 5f           pop di
 *   00D368: 8be5         mov sp, bp
 *   00D36A: 5d           pop bp
 *   00D36B: ca0200       retf 2
 */
int _fastcall FUN_1000_d302(int a, int b, int c, int d)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_1000_d36e (image 0x0D36E, 40 B)
 * Current best: 40 B but prologue order differs (push dx; push ax vs push ax; push dx).
 *
 * Target asm:
 *   00D36E: 55           push bp
 *   00D36F: 8bec         mov bp, sp
 *   00D371: 50           push ax
 *   00D372: 52           push dx
 *   00D373: 8b4704       mov ax, word ptr [bx + 4]
 *   00D376: b93400       mov cx, 0x34
 *   00D379: 8bd8         mov bx, ax
 *   00D37B: 99           cdq
 *   00D37C: f7f9         idiv cx
 *   00D37E: 8bd0         mov dx, ax
 *   00D380: 8bc3         mov ax, bx
 *   00D382: 8bda         mov bx, dx
 *   00D384: 99           cdq
 *   00D385: f7f9         idiv cx
 *   00D387: 8bc2         mov ax, dx
 *   00D389: 8bd3         mov dx, bx
 *   00D38B: 8b5efe       mov bx, word ptr [bp - 2]
 *   00D38E: 0e           push cs
 *   00D38F: e870ff       call 0xd302
 *   00D392: 8be5         mov sp, bp
 *   00D394: 5d           pop bp
 *   00D395: cb           retf
 */
unsigned char _fastcall FUN_1000_d36e(int a, int b, int *p)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_1000_d396 (image 0x0D396, 61 B)
 * Current best: 59 B vs target 61 B; argument evaluation order.
 *
 * Target asm:
 *   00D396: 55           push bp
 *   00D397: 8bec         mov bp, sp
 *   00D399: 53           push bx
 *   00D39A: 56           push si
 *   00D39B: 8bd8         mov bx, ax
 *   00D39D: 8b4704       mov ax, word ptr [bx + 4]
 *   00D3A0: b93400       mov cx, 0x34
 *   00D3A3: 8bd8         mov bx, ax
 *   00D3A5: 99           cdq
 *   00D3A6: f7f9         idiv cx
 *   00D3A8: 50           push ax
 *   00D3A9: 8b76fe       mov si, word ptr [bp - 2]
 *   00D3AC: 8b4404       mov ax, word ptr [si + 4]
 *   00D3AF: 8bf0         mov si, ax
 *   00D3B1: 99           cdq
 *   00D3B2: f7f9         idiv cx
 *   00D3B4: 8bd0         mov dx, ax
 *   00D3B6: 8bc3         mov ax, bx
 *   00D3B8: 8bda         mov bx, dx
 *   00D3BA: 99           cdq
 *   00D3BB: f7f9         idiv cx
 *   00D3BD: 8bc6         mov ax, si
 *   00D3BF: 8bf2         mov si, dx
 *   00D3C1: 99           cdq
 *   00D3C2: f7f9         idiv cx
 *   00D3C4: 8bc2         mov ax, dx
 *   00D3C6: 8bd3         mov dx, bx
 *   00D3C8: 8bde         mov bx, si
 *   00D3CA: 0e           push cs
 *   00D3CB: e834ff       call 0xd302
 *   00D3CE: 5e           pop si
 *   00D3CF: 8be5         mov sp, bp
 *   00D3D1: 5d           pop bp
 *   00D3D2: cb           retf
 */
int _fastcall FUN_1000_d396(int *p, int *q)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}

/*
 * Pending C recovery: FUN_1000_d5a3 (image 0x0D5A3, 15 B)
 * Matches 15 B standalone, but is blocked by the 0xD36E/0xD302 cluster.
 *
 * Target asm:
 *   00D5A3: 0e           push cs
 *   00D5A4: e8c7fd       call 0xd36e
 *   00D5A7: fec8         dec al
 *   00D5A9: 7504         jne 0xd5af
 *   00D5AB: b80100       mov ax, 1
 *   00D5AE: cb           retf
 *   00D5AF: 2bc0         sub ax, ax
 *   00D5B1: cb           retf
 */
int _fastcall FUN_1000_d5a3(int a, int b, int *p)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}
