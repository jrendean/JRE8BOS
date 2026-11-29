; Private fastcall byte reader. L = port-B shadow; return L = LSB-first byte.
; Preserve I2C/LCD/latch bits. BC uses full 16-bit I/O addresses; IX/IY untouched.
; Clock phases exceed 120 us at 10 MHz, without the C per-bit call overhead.
PUBLIC _input_adapter_z80_read_byte
SECTION code_driver
_input_adapter_z80_read_byte:
        ld      d,l
        res     5,d
        ld      e,0
        ld      h,8
        ld      b,0
read_bit:
        ld      c,$42
        in      a,(c)
        rrca
        rr      e
        ld      c,$41
        ld      a,d
        or      $20
        out     (c),a
        call    clock_wait
        ld      a,d
        out     (c),a
        call    clock_wait
        dec     h
        jr      nz,read_bit
        ld      l,e
        ld      h,0
        ret
clock_wait:
        ld      l,74
wait_loop:
        dec     l
        jr      nz,wait_loop
        ret
