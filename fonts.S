    .section .rdata,"dr"
    .globl font_regular, font_regular_end, font_bold, font_bold_end
font_regular:     .incbin "DejaVuSans.ttf"
font_regular_end: .byte 0
font_bold:        .incbin "DejaVuSans-Bold.ttf"
font_bold_end:    .byte 0
