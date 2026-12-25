# BASIC string commit placement and shared comparisons

Measured 2026-12-01 against hardware-accepted `4b7f586` (documentation-only
`c4a6e96` does not change those binaries). Hardware acceptance passes on both CPUs through the combined batch
by user report (2026-12-02). Audio/PSG remains paused.

## Implementation

- Numeric and string comparisons share one `basic_compare` implementation.
  Numeric callers compare operands without signed subtraction; string callers
  supply their existing ordering sign. All six relations still return -1/0.
- String commits/MID$ edits move from BASICMEM to BASICCTL, after evaluation
  unwinds. The same `basic_string_apply` source is used by native fixtures;
  no second commit algorithm or CPU-specific language implementation is added.
  The selector is still published after the inactive data record is written.
- String-record lookup is placed with shared storage helpers so BASICCTL can
  link it without pulling in target parsing or the numeric evaluator. The
  uncalled `basic_string_store` scalar wrapper is removed.
- Preparation detection recognizes optional LET before string/MID$ assignment.
  These operands already execute inside BASICSTR, so the preliminary
  BASIC -> BASICSTR -> BASIC preparation trip did no useful work. Other numeric
  preparation still uses the existing implementation and depth rules.
- Fixed code sends COMMIT to the control lifecycle callback. That callback
  rebinds its storage adapters, applies the mailbox and requests engine resume.
  It does not call back into overwritten engine/string code. API table layouts,
  private format 14, public OS ABI and kernels are unchanged.

The old control cache allowed 4096 bytes at BASIC-A offset $8400, with unused
space through $9FFF. It now permits 7168 bytes, ending exactly before the input
ring at $A000. A frontend compile-time assertion checks the offset difference;
profile checks verify actual cached payload lengths. The actual control images
use 5787/4127 bytes on 6502/Z80. Source, state, input ring, other code caches,
peak 14 banks/four catalog slots and string/source capacities are unchanged.
No new memory region is introduced or stack reservation reduced.

## Region and package tradeoffs

| Region | 6502 before -> after, payload/BSS | Z80 before -> after, payload/BSS |
|---|---|---|
| Frontend | 4326/510 -> 4341/510 | 3646/896 -> 3671/896 |
| Engine | 14984/0 -> 14999/0 | 13037/2 -> 12991/2 |
| Control | 2927/0 -> 5787/256 | 1995/2 -> 4127/258 |
| Device | 14458/634 -> 14414/634 | 12595/636 -> 12526/636 |
| I/O | 15089/10 -> 15055/10 | 13634/12 -> 13565/12 |
| String | 15102/0 -> 14945/0 | 13167/2 -> 12924/2 |
| Memory | 14739/258 -> 13585/258 | 12147/260 -> 11279/260 |

The shared comparison change alone recovers 157/243 string payload bytes;
6502 BASICSTR reserve rises from two to 159 bytes. Final 6502 engine and memory
reserves are 105/1261 bytes, with 13 fixed frontend bytes free (Z80: 297).
The control module adds a 256-byte work buffer, with Z80's existing two BSS
bytes alongside it. The largest live overlay BSS remains the device module.

This is hot-region recovery and a speed/placement tradeoff, not a reduction
in total stored package size: the eight files grow 1501 bytes on 6502 and 862
on Z80. Storage initialization/adapters share source but must still be linked
where a swapped module needs them; this is not a new resident library. Further
sharing must account for both binary copies and call/transfer cost.
FWRITE and its minimum 64-byte fixed workspace are unchanged.

## Runtime measurements

Same host harness, 10 MHz emulator, IRQ disconnected; identical workloads run
against both frozen baseline and candidate snapshots. All 26 measured rows
pass result, exclusive-cycle conservation and cached-byte checks. Warm cases
retain zero SD reads. See [before](STRING_PLACEMENT_BEFORE.csv),
[after](STRING_PLACEMENT_PROFILE.csv) and [transfer edges](STRING_PLACEMENT_TRANSITIONS.csv).

| Warm workload | 6502 cycles before -> after (millions) | Z80 cycles before -> after (millions) | Change |
|---|---:|---:|---|
| String mutation | 23.022 -> 20.214 | 19.867 -> 17.295 | 12.2% / 12.9% fewer cycles |
| LET string mutation | 32.966 -> 19.967 | 28.120 -> 16.848 | 39.4% / 40.1% fewer |
| Scalar loop | 8.966 -> 9.270 | 8.298 -> 8.516 | 3.4% / 2.6% more |
| Numeric array | 10.017 -> 10.166 | 8.750 -> 8.814 | 1.5% / 0.7% more |
| LEN preparation | 15.153 -> 15.405 | 13.254 -> 13.366 | 1.7% / 0.8% more |
| Three PRINTs | 5.279 -> 5.479 | 5.089 -> 5.225 | 3.8% / 2.7% more |
| Graphics | 35.716 -> 35.976 | 53.647 -> 53.754 | 0.7% / 0.2% more |

Four string commits now copy the smaller control payload instead of the memory
payload. LET also removes four redundant preparation round trips in this sample.
The larger control image adds a fixed prompt/reporting copy cost to other short
workloads, and LET recognition adds detector work. Cold string cases improve
7.3%/6.7%, cold LET strings 35.8%/34.7%; other cold samples range from a 0.7%
regression to a 2.5% improvement. These are sample emulator cycles, not new
physical timing evidence or a promise for every program.

```powershell
.\scripts\performance\profile_basic.ps1 -Warm -IncludeDevice -IncludeStrings -Label string-placement
```

`-IncludeStrings` is optional and adds a cold/warm LET workload; prior default
workloads and their assertions remain intact. Failed experiments using the
first four-argument comparison helper grew tight 6502 modules and were discarded;
no limits were relaxed to accept them. Full commit co-location inside BASICSTR
was not attempted after measurement: even its recovered space cannot contain
the storage path; the smaller control-module transfer is the bounded alternative.

## Validation

Both compiler memory gates, all 13 simulator and 13 native language suites,
and both production-compiler media/overlay fixtures pass. Signed extrema exercise
the numeric relation path; existing unsigned/binary string comparisons exercise
the same result helper. The added `string-commit` guest covers LET/MID$, nested
LEN indexes, cold/warm reruns, failed-value preservation, trailing syntax and
IF/ELSE. All 130 frozen release cases pass (65 per CPU), with unchanged candidate hashes.
The [manifest](STRING_PLACEMENT_MANIFEST.csv) and [results](STRING_PLACEMENT_RESULTS.csv)
identify the candidate. Frozen local roots are `ac6a94d41614447f93aa96c34c8515fd`
(6502) and `212bdaf03ced41d990d3cf9d57671843` (Z80).
Deployment will be combined with subsequent work within the six-check hardware batch.

## Minimum hardware checks

Use the [combined batch guide](BASIC_VALIDATION_BATCH.md), which supersedes this
report's earlier inline commands. BATCHCHK.BAS now checks string/MID$/comparison
behavior itself, then prompts for one INPUT word and reports PASS/FAIL. Direct
mode is not specifically changed by this optimization, so no typed BASIC
statement replay is required. The user confirms the combined batch checks pass on both CPUs (2026-12-02).
