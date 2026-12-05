org 0x2D00

section code_crt_init
section code_crt_init_exit
section code_crt_main
section code_crt_exit
section code_crt_exit_exit
section code_crt_return
section code_crt_common
; Empty for other apps. MODPLAY contributes a page-aligned C state object here.
section data_pcm_low
section code_driver
section code_font
section code_clib
; Compiler-emitted small memory/arithmetic helpers must be inside the COM too.
section code_l
section code_l_sdcc
section code_l_sccz80
section code_math
section code_error
section code_string
section code_lib
section code_home
section code_compiler
section code_user

section rodata_align_256
align 256

section rodata_align_128
align 128

section rodata_align_64
align 64

section rodata_align_32
align 32

section rodata_align_16
align 16

section rodata_align_8
align 8

section rodata_align_4
align 4

section rodata_align_2
align 2

section rodata_driver
section rodata_font
section rodata_clib
section rodata_lib
section rodata_compiler
section rodata_pcm_levels
; zsdcc strings associated with initialized data in code_crt_common. Keep
; these initialized bytes before fixed BSS so they are included in the COM.
section rocode_crt_common
section rodata_user

section data_driver
section data_font
section data_clib
section data_lib
section data_compiler
section data_user

SECTION BSS
org 0x7800

section bss_align_256
align 256

section bss_align_128
align 128

section bss_align_64
align 64

section bss_align_32
align 32

section bss_align_16
align 16

section bss_align_8
align 8

section bss_align_4
align 4

section bss_align_2
align 2

section bss_crt
section bss_driver
section bss_font
section bss_clib
section bss_error
section bss_lib
section bss_compiler
section bss_user

section BSS_UNINITIALIZED
