# Completed BASIC milestones

For current launch commands use the [SD program guide](../../../assets/basic/README.md).
The examples below use today's paths. Dated deployment CSVs retain their original
filenames, byte counts and hashes as evidence of what was installed at the time.

[Loading/transfer batch](TRANSFER_BATCH.md): shared table-free CRC and bounded engine prefix reuse improve measured cold RUNs by 7-12% and warm RUNs by 3-9%. CACHECHK.BAS passed on both physical systems by user report, 2026-12-06. Private format 17; no further hardware check remains.

[Engine atom fast path](ENGINE_ATOMS.md): warm scalar loops improve 1.66%/2.08% (6502/Z80), costing 28/14 engine bytes. ATOMCHK.BAS passed on both physical systems by user report, 2026-12-06; automatic profile/stack/bounds evidence is archived alongside.

[Integer release checklist](BASIC_RELEASE_CHECKLIST.md): selected gates complete on both systems (2026-12-02). [Earlier candidate evidence](BASIC_RELEASE_EVIDENCE.md) retains its frozen manifests/results and resolved findings. [Bitmap entry/clear](SCREEN_CLEAR.md) is also accepted; its hardware procedure is historical.

[Scrolling and sprite resources](GRAPHICS_RESOURCES.md): explicit SCROLL, four independent sprite images and shared native services. GFXCHK.BAS passed on both physical systems (2026-12-02); implementation commit 282af2a. This closes the selected integer BASIC milestone.

[Math helpers](MATH_HELPERS.md): ABS, SGN, MOD, seeded RND/RANDOMIZE and parser/code-space recovery. MATHCHK.BAS passed on both physical systems (2026-12-02); commit 8720e4b.

[Session/parser and loader recovery](SESSION_SPACE.md): smaller fixed frontends and engines on both CPUs, decoder validation and matching emulator packages. Automated cleanup complete (2026-12-02); no additional hardware scenario.

[Sequential read channels](READ_CHANNELS.md): OPEN/CLOSE, LINE INPUT and EOF; READCHK.BAS passed on both physical systems by user report (2026-12-02).

[Command dispatch recovery](COMMAND_DISPATCH.md): 387/558 engine bytes recovered
on 6502/Z80, with faster measured workloads. CMDCHK.BAS passed on both systems
by user report (2026-12-02); profile/result/hash evidence is archived beside it.

[FILES and parser recovery](FILE_SERVICES.md): directory listing, shared line
references and SAVE guard/stack reduction. FILECHK.BAS passed on both systems
by user report (2026-12-02); its CSV evidence is archived beside the report.

[String DATA/READ](STRING_DATA.md): mixed typed DATA, shared commits and existing
scalar/array destinations. STRDATA.BAS passed on both physical systems by user
report (2026-12-02). Measurements, package hashes and guest results are beside it.

These reports record completed, bounded performance or input milestones. They
remain useful for measurements, tradeoffs, failed experiments and acceptance
history. CSV manifests/results/profiles stay beside their reports; generated
binaries and full logs remain under `output/`.

| Report | Completed scope | Physical acceptance |
|---|---|---|
| [Six-scenario batch](BASIC_VALIDATION_BATCH.md) | Strings, graphical PRINT/LOCATE, four sprite instances, native reuse and contained build objects | Both CPUs; accepted 2026-12-02 |
| [String placement](STRING_PLACEMENT.md) | Shared comparisons and string/control placement | Accepted through the combined batch |
| [Parser calls and token matching](CALL_CONVENTION.md) | Shared token matching and internal register calls | Both CPUs; three focused commands |
| [Lexer code-space recovery](CODE_SPACE.md) | Shared ASCII/whitespace helpers | Both CPUs |
| [Array writes](ARRAY_WRITE.md) | Remove engine/memory overlay round trips | Both CPUs |
| [Module-transition profile](MODULE_TRANSITIONS.md) | Host counters and measured copy paths | No guest binary changes; no hardware test needed |
| [6502 bank-copy loop](BANK_COPY_6502.md) | Resident C copy loop | 6502; unchanged Z80 excluded |
| [Z80 restore buffer](BASIC_RESTORE_BUFFER.md) | Dedicated frontend restore buffer | Z80; unchanged 6502 excluded |
| [Warm profile](BASIC_WARM_PROFILE.md) | Baseline host measurements | No guest binary changes; no hardware test needed |
| [Overlay reads](OVERLAY_READ_PERFORMANCE.md) | Sector-aligned cold loading | Both CPUs |
| [Input/stack performance](INPUT_STACK_PERFORMANCE.md) | Transport, retention, shared FAT cursors and input recovery | Both CPUs |

Hardware procedures describe what was checked for those candidates. They are
not a cumulative checklist for future patches. Keep manual checks proportional
to the affected behavior and CPU ports; use automation for unchanged behavior.
Preserve actual acceptance history rather than rewriting it as a smaller test
that was never performed. Profiles' proposed next experiments are historical;
several were implemented by later reports in this folder.

The [active BASIC index](../README.md) retains language references, plans and
the still-open release checklist. Completing one report does not close the
whole language roadmap or paused audio work. Current priorities and unresolved
acceptance are maintained in [NEXT_WORK](../../NEXT_WORK.md) and
[WORK_STATUS](../../WORK_STATUS.md).
