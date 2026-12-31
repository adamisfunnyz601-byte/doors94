bits 32
global _start, irq0, irq1, irq12, fault, yield
extern kmain, sched, swtch, onkey, onmouse, onfault, __bss0, __bss1
section .start
_start: mov edi,__bss0
 mov ecx,__bss1
 sub ecx,edi
 xor eax,eax
 rep stosb
 call kmain
section .text
irq0: pushad
 push esp
 call sched
 mov esp,eax
 mov al,0x20
 out 0x20,al
 popad
 iretd
yield: int 0x40
 ret
global soft
soft: pushad
 push esp
 call swtch
 mov esp,eax
 popad
 iretd
irq1: pushad
 call onkey
 popad
 iretd
irq12: pushad
 call onmouse
 popad
 iretd
fault: cli
 call onfault
 push esp
 call swtch
 mov esp,eax
 popad
 iretd
