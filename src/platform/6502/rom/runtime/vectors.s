; Adapted/integrated from Bruce Reidenbach's cc65 custom-target guide.
; https://cc65.github.io/doc/customizing.html
; See README.md and LICENSE.cc65 here for source comparison and attribution.

; ---------------------------------------------------------------------------
; vectors.s
; ---------------------------------------------------------------------------
;
; Defines the interrupt vector table.

.import    _init
.import    _nmi_int, _irq_int

.segment  "VECTORS"

.addr      _nmi_int    ; NMI vector
.addr      _init       ; Reset vector
.addr      _irq_int    ; IRQ/BRK vector