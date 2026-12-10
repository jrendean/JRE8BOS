; The private engine owns this buffer. Alignment keeps all 144 source rows
; on one page, allowing the painters' checked INC L paths. No ABI change.
PUBLIC _rc_column_buffer
; Reserve the worst-case padding inside the existing auxiliary BSS region.
; z80asm ALIGN in a relocatable section aligns its offset, not its final base.
; The link-time expression instead rounds the final storage address upward.
SECTION bss_compiler
storage: defs 144+255
defc _rc_column_buffer = (storage + 255) & $FF00
