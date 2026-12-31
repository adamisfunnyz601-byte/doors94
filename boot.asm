; Doors 94 loader: CD (El Torito no-emulation, whole image preloaded) or hard disk (reads itself)
bits 16
org 0x7C00
 jmp 0:s
s: cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0x7C00
 sti
 cld
 cmp dl,0x80
 jb ready
 cmp dl,0x90
 jae ready
 mov cx,(IMGSECT+63)/64
rd: mov si,dap
 mov ah,0x42
 int 13h
 jc $
 add word [dap+6],0x800
 add dword [dap+8],64
 loop rd
ready: jmp stage2
dap: db 16,0
 dw 64,0,0x7C0
 dq 0
 times 446-($-$$) db 0
 db 0x80,0,2,0,0xDA,0,0,0
 dd 1,IMGSECT
 times 510-($-$$) db 0
 dw 0xAA55
stage2:
 mov ax,0x1130
 mov bh,6
 int 10h          ; es:bp = BIOS 8x16 font
 push ds
 mov ax,es
 mov ds,ax
 mov si,bp
 xor ax,ax
 mov es,ax
 mov di,0x1000
 mov cx,4096
 rep movsb
 pop ds
 mov di,0x2000
 mov ax,0x4F00
 int 10h
 lfs si,[0x200E]
m: mov cx,[fs:si]
 add si,2
 cmp cx,0xFFFF
 je $
 mov ax,0x4F01
 mov di,0x3000
 int 10h
 cmp word [0x3012],1024
 jne m
 cmp word [0x3014],768
 jne m
 cmp byte [0x3019],32
 jne m
 test byte [0x3000],0x80
 jz m
 mov bx,cx
 or bx,0x4000
 mov ax,0x4F02
 int 10h
 mov eax,[0x3028]
 mov [0x500],eax
 movzx eax,word [0x3010]
 mov [0x504],eax
 in al,0x92
 or al,2
 out 0x92,al
 cli
 lgdt [gdtr]
 mov eax,cr0
 or al,1
 mov cr0,eax
 jmp 8:pm
gdt: dq 0, 0x00CF9A000000FFFF, 0x00CF92000000FFFF
gdtr: dw 23
 dd gdt
bits 32
pm: mov ax,16
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov fs,ax
 mov gs,ax
 mov esp,0x90000
 mov esi,0x7C00
 mov edi,0x600000          ; pristine copy, used to install
 mov ecx,IMGSECT*128
 rep movsd
 mov esi,0x7C00+2048
 mov edi,0x100000
 mov ecx,(IMGSECT-4)*128
 rep movsd
 mov eax,0x100000
 jmp eax
 times 2048-($-$$) db 0
