"""Run pinned external JSON instruction fixtures against the production adapter.

No networking is performed. Dataset provenance and fetching: VECTOR_TESTS.md.
"""
import argparse
import ctypes
import gzip
import json
from pathlib import Path


def z80_state(state):
    values = {key: state[key] for key in ("pc", "sp", "ix", "iy", "wz", "im", "iff1", "iff2")}
    for key in ("af", "bc", "de", "hl", "ir"):
        values[key] = (state[key[0]] << 8) | state[key[1]]
    for key in ("af_", "bc_", "de_", "hl_"):
        values[key] = state[key]
    values["q"] = state["q"]
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("fixtures", type=Path, nargs="+")
    parser.add_argument("--machine", choices=("6502", "z80"), default="6502")
    parser.add_argument("--report", type=Path, help="write per-file counts and first discrepancies as JSON")
    args = parser.parse_args()
    library = ctypes.CDLL(str(args.library.resolve()))
    run = getattr(library, "vector_" + args.machine)
    word = ctypes.c_uint16
    byte = ctypes.c_uint8
    run.argtypes = [ctypes.POINTER(word), ctypes.POINTER(byte), ctypes.POINTER(word), ctypes.c_uint]
    run.restype = ctypes.c_int
    keys = (("pc", "s", "a", "x", "y", "p") if args.machine == "6502" else
            ("pc", "sp", "af", "bc", "de", "hl", "ix", "iy", "af_", "bc_", "de_", "hl_", "ir", "wz", "im", "iff1", "iff2"))
    passed = failed = 0
    report = []
    for path in args.fixtures:
        contents = gzip.decompress(path.read_bytes()) if path.suffix == ".gz" else path.read_bytes()
        cases = json.loads(contents)
        entry = {"file": path.name, "passed": 0, "failed": 0, "examples": []}
        for case in cases:
            memory = (byte * 65536)()
            for address, value in case["initial"]["ram"]:
                memory[address] = value
            initial = case["initial"] if args.machine == "6502" else z80_state(case["initial"])
            final = case["final"] if args.machine == "6502" else z80_state(case["final"])
            regs = (word * (len(keys)+1))(*(initial[key] for key in keys),initial.get("q",0))
            count = len(case["cycles"])
            trace = (word * (count * 3))()
            if args.machine == "z80":
                port = case.get("ports", [])
                if len(port) > 1:
                    raise ValueError("multiple I/O transactions require an extended bridge")
                if port:
                    trace[0], trace[1], direction = port[0]
                    trace[2], trace[3] = int(direction == "w"), 1
            error = run(regs, memory, trace, count)
            problems = []
            if error:
                problems.append(f"instruction boundary: {error}, expected {count}")
            for index, key in enumerate(keys):
                if regs[index] != final[key]:
                    problems.append(f"{key}={regs[index]:04x}, expected {final[key]:04x}")
            for address, expected in case["final"]["ram"]:
                if memory[address] != expected:
                    problems.append(f"memory[{address:04x}]={memory[address]:02x}, expected {expected:02x}")
            for index, (address, value, direction) in enumerate(case["cycles"]):
                if args.machine != "6502":
                    break  # Z80 corpus uses different bus-strobe sampling; compare total T states.
                expected = (address, value, int(direction == "write"))
                actual = tuple(trace[index * 3:index * 3 + 3])
                if actual != expected:
                    problems.append(f"cycle {index}: {actual}, expected {expected}")
                    break
            if problems:
                failed += 1
                entry["failed"] += 1
                if len(entry["examples"]) < 3:
                    entry["examples"].append({"name": case["name"], "problems": problems})
                if failed <= 12:
                    print(f"FAIL {path.name} {case['name']}: {'; '.join(problems)}")
            else:
                passed += 1
                entry["passed"] += 1
        report.append(entry)
        print(f"{path.name}: cumulative {passed} passed, {failed} failed", flush=True)
    print(f"External vectors: {passed} passed, {failed} failed")
    if args.report:
        args.report.write_text(json.dumps({"machine": args.machine, "passed": passed,
                                          "failed": failed, "files": report}, indent=2) + "\n", encoding="utf-8")
    return int(failed != 0)


if __name__ == "__main__":
    raise SystemExit(main())
