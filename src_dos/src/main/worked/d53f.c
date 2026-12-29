/*
 * Pending C recovery: FUN_1000_d53f (image 0x0D53F, 100 B)
 * Current best: 101 B vs target 100 B (v/q register allocation, 1 byte short).
 *
 * Target asm:
 *   00D53F: 55           push bp
 *   00D540: 8bec         mov bp, sp
 *   00D542: 53           push bx
 *   00D543: 56           push si
 *   00D544: b001         mov al, 1
 *   00D546: 0e           push cs
 *   00D547: e88bfc       call 0xd1d5
 *   00D54A: 8ac8         mov cl, al
 *   00D54C: 2aed         sub ch, ch
 *   00D54E: 8b5efe       mov bx, word ptr [bp - 2]
 *   00D551: 8b7702       mov si, word ptr [bx + 2]
 *   00D554: 8a4405       mov al, byte ptr [si + 5]
 *   00D557: f62673a0     mul byte ptr [0xa073]
 *   00D55B: 8bd1         mov dx, cx
 *   00D55D: b103         mov cl, 3
 *   00D55F: d3e0         shl ax, cl
 *   00D561: b99600       mov cx, 0x96
 *   00D564: 8bf2         mov si, dx
 *   00D566: 2bd2         sub dx, dx
 *   00D568: f7f1         div cx
 *   00D56A: 051400       add ax, 0x14
 *   00D56D: f7e6         mul si
 *   00D56F: b96400       mov cx, 0x64
 *   00D572: 2bd2         sub dx, dx
 *   00D574: f7f1         div cx
 *   00D576: 8bf0         mov si, ax
 *   00D578: 8b1f         mov bx, word ptr [bx]
 *   00D57A: 8a471c       mov al, byte ptr [bx + 0x1c]
 *   00D57D: 2ae4         sub ah, ah
 *   00D57F: f7e6         mul si
 *   00D581: b90f00       mov cx, 0xf
 *   00D584: 2bd2         sub dx, dx
 *   00D586: f7f1         div cx
 *   00D588: 8bd0         mov dx, ax
 *   00D58A: 03d6         add dx, si
 *   00D58C: b81900       mov ax, 0x19
 *   00D58F: 90           nop
 *   00D590: 0e           push cs
 *   00D591: e8c075       call 0x14b54
 *   00D594: 8bd0         mov dx, ax
 *   00D596: b80a00       mov ax, 0xa
 *   00D599: 90           nop
 *   00D59A: 0e           push cs
 *   00D59B: e8bd75       call 0x14b5b
 *   00D59E: 5e           pop si
 *   00D59F: 8be5         mov sp, bp
 *   00D5A1: 5d           pop bp
 *   00D5A2: cb           retf
 */
int _fastcall FUN_1000_d53f(char **pp)
{
    /* TODO: recover the exact C form; target asm is above. */
    return 0;
}
