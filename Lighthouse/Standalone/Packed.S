#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.balign 16
.global cove_bytes
cove_bytes:
.incbin "assets.bin"
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
