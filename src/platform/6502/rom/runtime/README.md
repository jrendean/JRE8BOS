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

History follow-up, 2026-12-11: the earliest available startup is commit
`768c239cffe81c8cb1c0e5b61fa1e825f4c14203`, then at
`platform/6502/system/crt0.s`. It establishes a local history boundary, not
the upstream download revision. This missing historical metadata does not
reopen the completed archive reconstruction below.

Investigation completed 2026-12-05: `sbc.lib` is the cc65 `supervision.lib` base
at `cc3c40c54e51b2d9a22b63c85c418a2b11763377` with only `crt0.o` replaced.
All other 508 members match the installed base byte for byte. Reassembling the
checked-in startup and relinking the reconstructed library produces the exact
hardware-accepted ROM. The original command history/archive metadata are not
reconstructed; this is proof of linked output and archive composition.

See [provenance, hashes and reproduction](../../../../../docs/completed/audit/RUNTIME_6502_PROVENANCE.md).
Run `powershell -File scripts/validation/audit_6502_runtime.ps1 -VerifyRom` from the repo
root after a normal ROM build. Reconstruction uses ignored output only; the
accepted library and ROM stay unchanged. No hardware retest is needed.

The example's BRK handler stops execution, while NMI/ordinary IRQ return. WAI/STP
are emitted as raw opcodes for the historical assembler configuration. This
does not establish a usable interrupt service in the current polling hardware.
