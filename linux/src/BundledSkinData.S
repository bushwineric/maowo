.section .rodata
.global maowo_cartoon_start, maowo_cartoon_end
.hidden maowo_cartoon_start, maowo_cartoon_end
maowo_cartoon_start:
.incbin "../skins/builtin/cartoon-cat.kurocat"
maowo_cartoon_end:

.global maowo_realistic_start, maowo_realistic_end
.hidden maowo_realistic_start, maowo_realistic_end
maowo_realistic_start:
.incbin "../skins/builtin/realistic-cat.kurocat"
maowo_realistic_end:

.section .note.GNU-stack,""
