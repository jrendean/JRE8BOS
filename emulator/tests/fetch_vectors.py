"""Fetch pinned MIT SingleStepTests data to a user-selected test cache.

No runtime code is downloaded or executed. See VECTOR_TESTS.md for provenance.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import urllib.request
from urllib.parse import quote

PINS = {
    "6502": ("65x02", "2f6980a2d95757486c7bee24355c360e40e2a224", "wdc65c02/v1"),
    "z80": ("z80", "ebe1875d48f374bcfd4b505d8eb8ee751568b5f7", "v1"),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("machine", choices=PINS)
    parser.add_argument("cache", type=Path)
    args = parser.parse_args()
    repo, pin, directory = PINS[args.machine]
    root = args.cache / args.machine / pin
    root.mkdir(parents=True, exist_ok=True)
    base = f"https://raw.githubusercontent.com/SingleStepTests/{repo}/{pin}"
    request = urllib.request.Request(
        f"https://api.github.com/repos/SingleStepTests/{repo}/git/trees/{pin}?recursive=1",
        headers={"User-Agent": "JRE8BOS-conformance"})
    with urllib.request.urlopen(request, timeout=60) as response:
        tree = json.load(response)
    if tree.get("truncated"):
        raise ValueError("upstream tree was truncated")
    items = {item["path"].removeprefix(directory + "/"): item for item in tree["tree"]
             if (item["path"].startswith(directory + "/") and item["path"].endswith(".json"))
             or item["path"] == "LICENSE"}
    empty = [name for name, item in items.items() if item["size"] == 0]
    for name in empty:
        del items[name]
    if empty:
        print(f"Upstream empty fixtures (no coverage): {', '.join(sorted(empty))}", flush=True)

    def valid(data, item):
        return len(data) == item["size"] and hashlib.sha1(
            f"blob {len(data)}\0".encode() + data).hexdigest() == item["sha"]

    def fetch(name):
        target = root / name
        item = items[name]
        if target.exists() and valid(target.read_bytes(), item):
            return
        remote = f"{base}/LICENSE" if name == "LICENSE" else f"{base}/{directory}/{quote(name)}"
        temporary = target.with_suffix(target.suffix + ".part")
        with urllib.request.urlopen(remote, timeout=120) as response:
            data = response.read()
        if not valid(data, item):
            raise ValueError(f"{name}: upstream blob identity mismatch")
        if name != "LICENSE":
            json.loads(data)  # Publish only complete JSON files.
        temporary.write_bytes(data)
        temporary.replace(target)

    with ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(fetch, items))
    print(f"Fetched {len(items)-1} opcode files plus LICENSE to {root}")


if __name__ == "__main__":
    main()
