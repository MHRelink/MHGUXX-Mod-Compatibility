.section .data.controller,"",@
.globl controller
.p2align 4
controller:
.incbin "guest.bin"
.size controller, .-controller
