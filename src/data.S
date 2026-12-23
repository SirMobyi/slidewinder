#ifdef __APPLE__
.section __TEXT,__const
#define N(x) _##x
.private_extern _slw_samples
.private_extern _slw_html
#else
.section .rodata
#define N(x) x
.hidden slw_samples
.hidden slw_html
#endif
.globl N(slw_samples)
.p2align 4
N(slw_samples):
.incbin "assets/samples.bin"
.globl N(slw_html)
.p2align 4
N(slw_html):
.incbin "build/ui.html"
.byte 0
#ifndef __APPLE__
.section .note.GNU-stack,"",%progbits
#endif
