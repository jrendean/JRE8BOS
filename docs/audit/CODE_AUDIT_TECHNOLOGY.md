# Language and framework disposition

2026-12-05. Decision record for [the code audit](CODE_AUDIT.md). This evaluates
boundaries and migration costs; it does not claim unperformed C#/Rust/browser
benchmarks or resume paused emulator feature development.

| Area | Decision | Concrete reason |
| --- | --- | --- |
| Guest ROM/OS/apps/BASIC | Retain portable C, existing C ABI and measured private CPU kernels. | Both supported compilers, placement/link gates, overlays and physical acceptance already exist. The audit found correctness and size wins through shared C; changing language would require new target/runtime/banking evidence. |
| ATtiny | Retain AVR C and the existing interrupt/foreground split. | The accepted main HEX fits its flash/RAM budget and deterministic protocol fixtures. A different language would need equivalent ISR latency, register ownership, flash/stack evidence and programming recipes. |
| GAL/CPLD | Retain maintained PLD equations and vendor fitting tools. | Software language changes do not replace fitted pin assignments or electrical timing validation. Generated reports remain distinct from source. |
| Emulator CPU/device core | Retain C and pinned CPU cores. | One deterministic implementation already serves native presentation and headless guest tests. Fix integration/model defects here; duplicating devices in a second language would create two truth sources. |
| Desktop frontend | C#/.NET is the preferred candidate for a later bounded UI prototype. Retain current Win32 frontend now. | It aligns with contributor preference and offers a managed UI boundary. It still needs a native-core wrapper, resource ownership, audio/input latency, packaging and supported-host decisions. No measured speed or memory advantage is established. |
| Memory-sensitive host components | Consider Rust for a demonstrated parser/ownership problem, not a wholesale conversion. | Safe internal buffers could reduce a class of mistakes, but CPU cores, native callbacks and existing C models remain foreign boundaries. Introducing Cargo/FFI and a second test/build path must earn its maintenance cost. |
| Browser frontend | Evaluate one WebAssembly build of the same C core when emulator work resumes. Defer UI-framework choice. | Sharing a core can preserve deterministic device behavior; browser audio scheduling, asynchronous persistence and file access still require adapters and tests. A JavaScript rewrite of CPU/devices is unnecessary for presentation. |
| Build/test tooling | Retain PowerShell/CMake/make and consolidate repeated helpers first. | Current Windows discovery, compiler invocation, staged images and test recipes are reproducible. A C# CLI is worth considering only for a specific slow or fragile tool with an accepted cross-platform deployment plan. |

The guest compiler contracts are documented by [cc65's guide](https://cc65.github.io/doc/cc65.html)
and [z88dk's maintained documentation](https://github.com/z88dk/z88dk/wiki).
The repository's source lists and map gates, rather than host-language
availability, establish what currently targets each board. Future processors
need the same ABI, startup and constrained-memory acceptance evidence.

## Smallest useful prototypes and acceptance criteria

**C# presentation:** expose an opaque native session with batched run/input,
snapshot/framebuffer copy, audio drain and destruction calls. Keep scheduling,
FAT/SD models and CPU state in the existing core. Microsoft's
[P/Invoke documentation](https://learn.microsoft.com/en-us/dotnet/standard/native-interop/pinvoke)
describes calling native functions, structs and callbacks from managed code;
that mechanism does not remove native lifetime obligations. Do not marshal a
large mutable machine struct or make a managed/native call for every CPU tick.
First demonstrate boot, held-key/focus releases, pause/reset, two-CPU switching
and clean audio disposal against the same ROM/SD hashes and virtual-time trace.
Measure startup/package size, host CPU/RSS, frame pacing and input/audio latency
against Win32. Preserve the headless executable and keep rollback to Win32 cheap.

**Rust component:** choose one owned, bounded component with a reproducible fault
or maintenance problem, such as an image parser. Keep its public C interface and
an independent malformed-input corpus. The
[Rust FFI guide](https://doc.rust-lang.org/nomicon/ffi.html) documents unsafe
foreign calls, C-compatible representations and callback/lifetime obligations.
Inventory every unsafe/native boundary; compare allocation bounds, fuzz results,
throughput and contributor setup. Reject an integration that merely wraps all
existing unchecked pointers without reducing the problematic ownership surface.

**Browser/Wasm:** compile the current core with an opaque wrapper; render its
framebuffer and buffer its audio in a worker-compatible presentation adapter.
[Emscripten's interoperation guide](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html)
describes JavaScript/native calls and exported runtime entry points. First prove
matching virtual traces, bounded memory, pause/resume, sample continuity,
focus-loss releases and explicit SD save/reload. Measure real-time headroom for
both CPUs, audio underruns and cross-browser setup before picking a UI framework.
Browser persistence must preserve the read-only base/volatile-write-overlay
contract or expose an explicit export action. No duplicate hardware models.

All prototypes require pinned dependencies/notices, documented ownership and
error cleanup, an ordinary human build command, matching fixture identities and
an explicit adoption decision. Memory safety and UI convenience do not establish
emulator timing accuracy. None of these prototypes is required to close the
current source audit; implementation remains future work under the emulator pause.
