# BASIC retained-input and device-state audit

2026-12-05. Bounded follow-up to the [parser audit](PARSER_CODE_AUDIT.md).
Committed with the VI/parser audit batch on 2026-12-05. The source
baseline for `basic_app.c` is `69245d7`; fresh frontend baselines use the matching
A19 parser overlays, so the measurements isolate this input fix from A19.

## Confirmed fixes

**A21: loss-marker ordering.** The frontend checked `event_lost` before capture.
Capture could then overflow the retained ring, discard its backlog, and retain
a fresh button state in the same batch. The event reader returned that new state
first and its loss marker on the next call. The shared reducer consequently
cleared the fresh state. Capture now precedes the loss check, and a single
marker path runs before any retained event or coalesced mouse delta is returned.

**A22: retained-bank read failure.** On 6502, a failed ring read discarded the
backlog and set the loss flag, but returned no event. POLL ended without a loss
indication and could leave old held controls visible until the next sample.
The same marker path now reports loss immediately. No uncertain packet bytes
are returned and no recursive retry or additional buffer is introduced.

`tests/basic/frontend_input.c` includes the actual fixed frontend and uses an
independent adapter/catalog-bank fake. It fills the ring metadata, injects an
overflow followed by a fresh button state in one capture batch, and verifies
marker-before-state ordering through the existing shared SDK reducer. It also
checks normal press/release, failed bank writes followed by fresh state, and an
immediate marker on a failed bank read. The old frontend fails the overflow
ordering assertion; the corrected fixture passes on both compiler targets.
Bank-specific fault cases run on 6502; Z80 exercises its real fixed event ring
and mouse coalescer. These are C-level fixtures, not hardware timing simulations.

## Review scope and retained separation

Reviewed `basic_app.c` capture, cancellation, character/event queues, cache
restore checkpoints and device dispatch; `basic_mouse_queue.c/.h`; the full
`basic_device.c` dispatch/POLL/frame/graphics/PSG cleanup path; and shared
`app_input_state.c`, `app_input.h`, `app_input.c` and `app_graphics_session.c`.
This is not a full audit of sprite/file loaders, bitmap algorithms, audio
transport, native assembly or every SDK consumer.

- The SDK owns held-state reduction, sample resets, loss reset, signed sample
  accumulation and button edges. BASIC continues to call it rather than adding
  another state reducer or private hardware interface.
- BASIC's retained ring/coalescer serves overlay-replacement lifetime. Native
  games may consume shared input directly; they do not need BASIC's banked
  retention, character queue or overlay machinery.
- Z80 coalescing rejects overflow and resets uncertain deltas; sample reduction
  instead saturates totals. These are distinct policies and remain separate.
  FIFO overflow discards an uncertain backlog; historical movement/text/click
  edges are not reconstructed. No new keyboard/button replay protocol is added.
- Ctrl-C remains prioritized ahead of INPUT's buffered characters. Capture and
  POLL budgets remain bounded, and capture continues between overlay chunks.
  Bank buffers stay in fixed RAM while resident services map the backing store.
- Device state is restored/published through the existing bank service. Failed
  state restore recovers the shared console/PSG state; graphics/audio errors
  still use the shared stop/restore helpers. No new cleanup implementation,
  serialized layout, allocation, runtime dependency or CPU assembly is needed.

## Cost and deployment

Fresh production `-FrontendOnly` builds against matching parser-candidate maps:

| CPU | BASIC.COM before → after | Fixed BSS | Fixed end before → after |
| --- | ---: | ---: | --- |
| 6502 | 4723 → 4723 | 56 | $3FAB → $3FAB |
| Z80 | 4194 → 4193 | 415 | $3F01 → $3F00 |

The fix costs no payload bytes on 6502 and saves one on Z80. BSS, banks,
private/public ABI, wire protocol, capture budgets and hardware clock delays
are unchanged. Both platform memory gates pass. All eight companion modules
are byte-identical to the preceding parser candidate. The current
[nine-file manifest](INPUT_AUDIT_MANIFEST.csv) supersedes only the frontend hash
in [the parser manifest](PARSER_AUDIT_MANIFEST.csv).

Both normal output and `output/sd/<cpu>/OS/BASIC.COM` contain the tested image;
managed emulator images are refreshed. Existing ROM, SYSTEM, ATtiny and VI
images are unchanged by this slice. Deploy the matching BASIC package as usual.

## Validation and reproduction

Both-compiler frontend regressions and existing device fixtures pass. The
existing mouse accumulator fixture covers signed limits, chunking and loss
reset, and now runs in the standard BASIC suite. Its build uses the shared
contained-object compiler helper, keeping interrupted-build objects in output.

The existing emulator passes three focused cases on each CPU:

- `retention-overflow`: real queue fill/wrap, button/movement recovery and INPUT
  cancellation without reboot.
- `controls-sustained`: exact signed movement, wheel/buttons and 3,400 reports
  at 80 Hz with zero loss. The clock-phase minimum remains at least 1,200 cycles
  at simulated 10 MHz (observed minima: 1,343 on 6502 and 1,229 on Z80).
- `batch-script`: string/input/report execution and repeat-run handling.

Final relabeling of a C jump target rebuilds to the identical guest-tested
binary on both CPUs. No emulated device model was changed to obtain these
results. No physical acceptance or hardware timing measurement is claimed.
No mandatory manual retest remains; deliberate overflow/bank fault reproduction
is automated rather than a request to flood a physical keyboard/mouse queue.

```powershell
scripts/test/test_portable_fixture.ps1 -Name basic-frontend-input -Sources @('tests/basic/frontend_input.c','src/apps/common/app_input_state.c') -SourcesZ80 @('src/apps/os/basic/basic_mouse_queue.c') -SymbolPrefix frontend_input -Z80Define FRONTEND_INPUT_Z80
scripts/test/test_basic_mouse_queue.ps1
scripts/test/test_basic_media.ps1
# Existing matching module maps are needed for frontend-only builds:
scripts/build/build_basic.ps1 -Machine 6502 -FrontendOnly
scripts/build/build_basic.ps1 -Machine z80 -FrontendOnly
tests/basic/smoke.ps1 -Case retention-overflow,controls-sustained,batch-script
scripts/validation/validate_memory.ps1
```

The frontend regression is also included in `scripts/test/test_basic.ps1`. Fresh
baseline frontend builds are under `output/experiments/basic-input-audit/before`;
logs use `output/logs/basic-input-audit-*`. No external code is introduced.
Continue remaining media/resource and app/SDK audit coverage separately.
