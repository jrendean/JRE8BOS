# cc65 custom-target runtime examples

`crt0.s`, `interupt.s` (local historical spelling), `vectors.s` and `wait.s`
come from Bruce Reidenbach's **Defining a Custom cc65 Target** examples:

- [Published guide](https://cc65.github.io/doc/customizing.html)
- [Verified source revision](https://github.com/cc65/cc65/blob/1380f3b1ca380a0467b297453e9a9df731eb0f12/doc/customizing.sgml)
- [cc65 license](LICENSE.cc65), retained without alteration

Audit 2026-12-04: all four instruction/directive streams match those examples
after removing comments/whitespace. The verified revision is a reference used
for comparison, not a reconstructed original import date. Local filenames,
formatting and integration differ; these are not claimed as original project
authorship. Current builds explicitly link interrupt/vector/wait sources.
Startup is supplied by the existing `sbc.lib` archive, rather than compiling
the adjacent `crt0.s` directly.

The roughly 1.38-MB `sbc.lib` is an existing cc65-style runtime archive. Its exact
toolchain revision, source inputs and reproducible build recipe are not recorded.
Do not silently replace it during attribution cleanup: the live ROM links it.
That build-provenance issue remains in the audit ledger.

The example's BRK handler stops execution, while NMI/ordinary IRQ return. WAI/STP
are emitted as raw opcodes for the historical assembler configuration. This
does not establish a usable interrupt service in the current polling hardware.
