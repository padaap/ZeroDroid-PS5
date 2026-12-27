.section .rodata
.macro resource symbol file
.balign 16
.global \symbol
\symbol:
.incbin "\file"
.global \symbol\()_end
\symbol\()_end:
.byte 0
.endm
resource zd_ca ../switch/romfs/cacert.pem
resource zd_regular assets/LiberationSans-Regular.ttf
resource zd_bold assets/LiberationSans-Bold.ttf
.section .note.GNU-stack,"",@progbits
