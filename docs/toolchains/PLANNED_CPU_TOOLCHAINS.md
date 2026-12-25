# Planned CPU Toolchains on Windows 11

Research date: 2026-11-09. These are evaluation options for the planned
6809, 8088/8086, and 68000 ports. Only 65C02 and Z80 currently have JRE8BOS
system build targets. Tool discovery is preparation, not a completed port.

## Practical shortlist

There is no reliable usage census for homebrew computers. The choices below
are a practical shortlist based on project availability, retro target support,
and suitability for a custom ROM/OS, rather than a measured popularity ranking.
Windows here means a Windows-hosted cross compiler: the generated programs run
on the retro CPU, not on Windows. Windows 11 x64 cannot directly execute old
16-bit DOS compilers; those need DOSBox or another suitable environment.

| CPU | First evaluation choice | Other credible options | Windows 11 route |
|---|---|---|---|
| MC6809 / MC68B09P | CMOC + LWTOOLS | GCC6809; vbcc 6809 backend for comparison | CMOC in WSL2 or Cygwin; LWTOOLS also has Windows downloads |
| 8088 / 8086 | Open Watcom v2 16-bit C tools | IA-16 GCC; historical Turbo C/Borland C via DOSBox | Native Windows Watcom host tools; IA-16 GCC via WSL is the simpler alternative route |
| MC68000 | m68k-elf GCC + GNU Binutils | vbcc + vasm + vlink | Native Windows cross-toolchain package or source build; WSL fallback |

Recommendations are provisional until representative JRE8BOS code, startup,
ROM placement, ABI, and runtime helpers have passed the acceptance checks below.

## 6809

[CMOC](http://sarrazip.com/dev/cmoc.html) is aimed at 6809 retro systems and
implements a C-like language with documented limitations. Its author documents
Unix-like hosts including WSL and Cygwin and requires LWTOOLS. For Windows 11,
start with WSL2 and keep CMOC, LWTOOLS, and all associated libraries in the same
Linux environment. Cygwin is another route; native CMOC packaging should be
verified before treating it as a portable Windows ZIP. Evaluate its generic
`--void-target` support rather than using a CoCo/Dragon/Vectrex runtime for
our custom machine. Check the installed manual for the exact release options.

[LWTOOLS](https://www.lwtools.ca/) supplies `lwasm`, `lwlink`, and `lwar`;
it is an assembler/linker suite, not a C compiler. The project now lists 4.25
Windows 32/64-bit archives, while explicitly qualifying Windows binary support.
Native LWASM is useful for first ROM diagnostics even when CMOC runs in WSL.
For C builds, use a coherent CMOC/LWTOOLS installation in one host environment.

[GCC6809](https://github.com/jmatzen/gcc6809) is an alternative port, separate
from upstream GCC. Forks and release ages vary: record the exact source revision
and runtime, and do not assume an ordinary desktop GCC supports 6809. Evaluate
code size and build reproducibility before choosing it over CMOC. vbcc's 6809
backend is a further comparison candidate; verify its supplied target/runtime
and current Windows packaging independently.

## 8088 and 8086

[Open Watcom v2](https://github.com/open-watcom/open-watcom-v2) is the first
choice for a primarily native Windows workflow. Install the Windows-hosted
command-line tools, including **wcc**, wasm, wlink, and wlib. `wcc386` generates
32-bit code and is not the compiler for these machines. The
[official C tools manual](https://open-watcom.github.io/open-watcom-v2-wikidocs/ctools.pdf)
documents `-0` for 8088/8086 instructions and the 16-bit memory models.

Start code-generation experiments with `wcc -0 -ms`: small-model near pointers
are simpler for the first RAM/UART diagnostics. This is not the final OS memory
model. Far pointers, segment placement, stack ownership, and calls across ROM,
resident code, and applications require an explicit ABI decision. Provide
custom startup, linker directives, and runtime support; normal DOS library
calls, BIOS interrupts, and DOS executable startup do not exist on this board.
Use wasm for Watcom OMF objects. [NASM](https://www.nasm.us/) is an additional
assembly-only ROM option: use `BITS 16`, `CPU 8086`, and flat binary output.
NASM's flat binary cannot be linked directly as a Watcom OMF object.

[IA-16 GCC](https://github.com/tkchia/gcc-ia16) is a maintained alternative
fork with far-pointer support; its project points to Ubuntu binaries and build
scripts. Evaluate in WSL if a GNU workflow is preferred. Ordinary MinGW GCC,
MSVC, and GCC `-m16` are not substitutes for an original 8086 code generator.
Historical Turbo C/Borland C compilers are useful for period DOS development,
but require a suitable host environment and legitimate distribution source;
they are not the preferred foundation for a new reproducible Windows build.

## 68000

Use a **bare-metal** `m68k-elf` GCC/Binutils installation for the first C port.
The [ddraig68k toolchain project](https://github.com/ddraig68k/m68k-elf-toolchain)
has source build scripts and Windows releases. Its prebuilt releases are older;
record the package date/version and verify operation on this Windows machine.
A Windows download is not a claim that the package has been tested here.
If a current native build is impractical, build the same target in WSL.

Always select `-m68000` (see [GCC target options](https://gcc.gnu.org/onlinedocs/gcc/M680x0-Options.html)).
Begin with `-ffreestanding -fno-builtin -m68000` and a custom linker script/startup.
Choose matching 68000 runtime helpers and inspect their instructions too.
Use `m68k-elf-objcopy` to create ROM bytes, then split even bytes to the upper
lane and odd bytes to the lower lane as specified in the hardware plan.
Linux-targeted m68k GCC and Amiga/Atari SDK defaults add different runtime and
executable assumptions; they are not drop-in bare-metal configurations.

[vbcc](http://www.compilers.de/vbcc.html) with
[vasm](http://sun.hasenbraten.de/vasm/) and
[vlink](http://sun.hasenbraten.de/vlink/) is the main alternative, especially
for a Motorola-syntax workflow. Windows host packages have been distributed;
verify the current downloads and license terms. The vbcc download hosts could
not be fetched during this review, so exact available package versions remain
unverified. Select the m68k backend and a custom bare-metal target configuration;
a default Amiga or Atari target library is not a JRE8BOS runtime. vasm/vlink
alone provide assembly/linking, not C compilation. EASy68K is an educational
assembler/simulator option, not a C compiler or the selected C build pipeline.

## Installation layout and discovery

Keep optional native installations under the existing root. Preserve complete
compiler distributions, including headers, libraries, configuration, and DLLs.
Normalize only the directory layout below; do not copy isolated compiler EXEs.

```text
C:\JRE8BOS-Tools\
  cmoc\bin\cmoc.exe                  only if a working native package is obtained
  lwtools\bin\lwasm.exe              plus lwlink.exe and lwar.exe
  watcom\binnt64\wcc.exe             or binnt\ for the supplied host tools
  watcom\h\
  watcom\lib286\
  nasm\nasm.exe
  m68k-elf\bin\m68k-elf-gcc.exe       plus complete Binutils/runtime
  vbcc\bin\vc.exe                    plus vbccm68k, vasm, vlink and configuration
```

The activation script opts in to these folders and sets WATCOM/VBCC when their
root directories exist. It does not set a global INCLUDE or change compiler
memory models. Use explicit project include paths when adding the port.

```powershell
. .\scripts\utils\activate_toolchain.ps1 -IncludePlanned
.\scripts\validation\check_planned_toolchains.ps1 -Target 808x -Strict
.\scripts\validation\check_planned_toolchains.ps1 -Target 68000 -Strict
# Use the actual name reported by wsl --list --quiet:
.\scripts\validation\check_planned_toolchains.ps1 -Target 6809 -WslDistribution Ubuntu -Strict
```

Without `-Strict`, missing tools are informational. With it, a missing tool
from the selected first-choice baseline raises an error. vbcc and NASM are
reported as optional alternatives, so a vbcc-only setup will not pass the
GCC baseline check. These checks locate executables only; they do not prove
version compatibility or execute generated code. The WSL option checks only
6809 tools in the named distribution; x86/68000 checks remain native. Activate
the shell paths inside WSL as needed; Windows PATH does not install Linux tools.
No installer, distro installation, or tool download is performed by the scripts.

Inside a POSIX shell, optional directory activation is:

```sh
export JRE8BOS_INCLUDE_PLANNED=1
. ./scripts/utils/activate_toolchain.sh
cmoc --version
lwasm --version
lwlink --version
```

For native tools, record versions using `m68k-elf-gcc --version`,
`m68k-elf-objcopy --version`, and `nasm -v`. Watcom displays its compiler
banner/help when invoked without an input file; record the installed release
identifier as well. Keep download URLs, SHA-256 hashes, source revisions,
licenses, and target-library configuration alongside the eventual port setup.

## Acceptance before adding system build targets

1. Assemble a ROM-only reset diagnostic at the hardware plan's actual vectors.
2. Compile representative FAT, shell, and driver C; record language changes,
   text/data/BSS sizes, helper calls, stack use, and endian assumptions.
3. Link without host OS startup or services, emit a map, verify vectors and
   ROM bounds, and produce/split byte-lane images where required.
4. Inspect instructions for the original CPU; test memory copies, integer
   arithmetic, callbacks, assembly calls, and the intended OS/app ABI.
5. Demonstrate reset, RAM, and polled UART on hardware before shared drivers.
6. Add startup, linker files, target-local compiler flags, size validation,
   and explicit `make 6809`, `make 8088`, `make 8086`, or `make 68000` targets
   only when each port actually builds. Preserve existing default targets.
