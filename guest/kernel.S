.global _start
.align 4

_start:
    /* x0 = Character to print */
    /* x1 = UART Address (0x09000000) */
    mov x1, #0x0900
    lsl x1, x1, #16  /* x1 = 0x09000000 */

    /* Print 'H' */
    mov w0, #'H'
    strb w0, [x1]

    /* Print 'e' */
    mov w0, #'e'
    strb w0, [x1]

    /* Print 'l' */
    mov w0, #'l'
    strb w0, [x1]

    /* Print 'l' */
    mov w0, #'l'
    strb w0, [x1]

    /* Print 'o' */
    mov w0, #'o'
    strb w0, [x1]

    /* Print ' ' */
    mov w0, #' '
    strb w0, [x1]

    /* Print 'W' */
    mov w0, #'W'
    strb w0, [x1]

    /* Print 'o' */
    mov w0, #'o'
    strb w0, [x1]

    /* Print 'r' */
    mov w0, #'r'
    strb w0, [x1]

    /* Print 'l' */
    mov w0, #'l'
    strb w0, [x1]

    /* Print 'd' */
    mov w0, #'d'
    strb w0, [x1]

    /* Print '\n' */
    mov w0, #10
    strb w0, [x1]

loop:
    b loop
