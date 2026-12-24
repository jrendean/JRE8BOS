"""Portable CLI acceptance with independently encoded overlay/replay fixtures.

Synthetic ROMs exercise CPU state across process boundaries without guest tools.
The wire formats are the project's J8OVL/J8INPUT version 1, not native structs.
"""
import hashlib
import gzip
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def run(exe, args, expected=0):
    result = subprocess.run([exe, *map(str, args)], capture_output=True, text=True)
    if result.returncode != expected:
        raise AssertionError(f"exit {result.returncode}, expected {expected}: {result.stdout}{result.stderr}")


def checked(payload):
    return payload + hashlib.sha256(payload).digest()


def test(exe, root, board):
    rom = root / f"{board}.rom"
    image = root / f"{board}.img"
    first, expected, actual = [root / f"{board}-{name}.state" for name in ("first", "expected", "actual")]
    overlay = root / f"{board}.ovl"
    code = bytes([0xA9, 0x37, 0x8D, 0, 2, 0xEE, 1, 2, 0x4C, 0, 0x80]) if board == "6502" else bytes(
        [0x3E, 0x37, 0x32, 0, 0x82, 0x21, 1, 0x82, 0x34, 0xC3, 0, 0])
    data = bytearray(32768)
    data[:len(code)] = code
    if board == "6502":
        data[0x7FFD] = 0x80
    rom.write_bytes(data)
    image.write_bytes(bytes(4096))
    base = image.read_bytes()
    overlay_bytes = checked(b"J8OVL\1\0\0" + hashlib.sha256(base).digest() + struct.pack("<II", 8, 1)
                            + struct.pack("<I", 3) + b"\x5a" * 512)
    overlay.write_bytes(overlay_bytes)
    common = ["--machine", board, "--rom", rom, "--cpu-hz", "10000000", "--sd-image", image]
    run(exe, common + ["--cycles", 748, "--sd-overlay-in", overlay, "--snapshot-out", expected])
    run(exe, common + ["--cycles", 17, "--sd-overlay-in", overlay, "--snapshot-out", first,
                       "--sd-overlay-out", overlay])
    assert overlay.read_bytes() == overlay_bytes, "overlay changed across reopen/save"
    run(exe, common + ["--cycles", 731, "--snapshot-in", first, "--snapshot-out", actual])
    assert actual.read_bytes() == expected.read_bytes(), "snapshot continuation differs"
    manifest = root / f"{board}.run"
    run(exe, common + ["--cycles", 731, "--snapshot-in", first, "--digest-out", manifest])
    fields = dict(line.split("=", 1) for line in manifest.read_text().splitlines())
    assert fields["format"] == "J8RUN1" and fields["cpu_hz"] == "10000000"
    assert fields["vera_profile"] == ("r48.156.1" if board == "6502" else "r48.156.1-z80")
    assert fields["rtc_present"] == ("0" if board == "6502" else "1")
    if board == "z80":
        reference = root / "z80-reference.run"
        run(exe, common + ["--cycles", 1, "--vera-profile", "r48.156.1", "--digest-out", reference])
        assert "vera_profile=r48.156.1\n" in reference.read_text()
    legacy = root / f"{board}-rev4.state"
    run(exe, common + ["--cycles", 17, "--vera-profile", "rev4", "--rtc", "present" if board == "6502" else "absent", "--snapshot-out", legacy])
    legacy_manifest = root / f"{board}-rev4.run"
    run(exe, common + ["--cycles", 1, "--snapshot-in", legacy, "--digest-out", legacy_manifest])
    assert "vera_profile=rev4\n" in legacy_manifest.read_text()
    assert f"rtc_present={'1' if board == '6502' else '0'}\n" in legacy_manifest.read_text()
    run(exe, common + ["--cycles", 1, "--vera-profile", "invalid"], 2)
    run(exe, common + ["--cycles", 1, "--rtc", "invalid"], 2)
    assert fields["state_sha256"] == expected.read_bytes()[-32:].hex()
    assert fields["rom_sha256"] == hashlib.sha256(data).hexdigest()
    assert fields["sd_base_sha256"] == hashlib.sha256(base).hexdigest()
    assert fields["frame_rgb8_sha256"] == hashlib.sha256(bytes(640 * 480 * 3)).hexdigest()
    assert fields["audio_frames"] == "3"
    assert fields["audio_s16le_sha256"] == hashlib.sha256(bytes(12)).hexdigest()
    before_manifest = manifest.read_bytes()
    run(exe, common + ["--cycles", 1, "--digest-out", manifest], 1)
    assert manifest.read_bytes() == before_manifest, "existing manifest replaced"
    run(exe, common + ["--cycles", 1, "--digest-out", rom], 2)

    # A wheel event and drain at the saved tick exercise actual input state.
    # The initial digest is the snapshot checksum, excluding its footer.
    initial = first.read_bytes()[-32:]
    events = struct.pack("<QIiii", 1700, 6, 2, 0, 0) + struct.pack("<QIiii", 1700, 5, 0, 0, 0)
    replay = root / f"{board}.replay"
    replay.write_bytes(checked(b"J8INPUT\1" + initial + struct.pack("<I", 2) + events))
    run(exe, common + ["--cycles", 731, "--snapshot-in", first, "--replay", replay, "--snapshot-out", actual])
    replayed = actual.read_bytes()
    assert replayed != expected.read_bytes(), "replay failed to affect input state"
    run(exe, common + ["--cycles", 731, "--snapshot-in", first, "--replay", replay, "--snapshot-out", actual])
    assert actual.read_bytes() == replayed, "replay is nondeterministic"
    run(exe, common + ["--cycles", 1, "--replay", replay], 1)  # initial-state mismatch
    replay.write_bytes(replay.read_bytes() + b"x")
    run(exe, common + ["--cycles", 1, "--snapshot-in", first, "--replay", replay], 1)
    overlay.write_bytes(overlay_bytes + b"x")
    run(exe, common + ["--cycles", 1, "--sd-overlay-in", overlay], 1)
    first.write_bytes(first.read_bytes()[:-1])
    run(exe, common + ["--cycles", 1, "--snapshot-in", first], 1)
    run(exe, common + ["--cycles", 1, "--snapshot-out", rom], 2)
    run(exe, common + ["--cycles", 1, "--sd-overlay-out", image], 2)
    assert rom.read_bytes() == data and image.read_bytes() == base, "input file modified"
    print(f"PASS: {board} CLI continuation, independent overlay/replay formats, corruption and identity rejection")


def test_legacy_snapshots(exe, root):
    image = root / "legacy.img"
    image.write_bytes(bytes(4096))
    firmware = root / "legacy-adapter.bin"
    firmware.write_bytes(bytes.fromhex("0c e0 07 bb 08 e0 08 bb ff cf"))
    fixtures = Path(__file__).parent / "snapshots"
    for version in range(1, 6):
        board = "z80" if version in (3, 5) else "6502"
        data = bytearray(b"\xff" * 32768)
        data[:3] = bytes([0xc3, 0, 0] if board == "z80" else [0x4c, 0, 0x80])
        data[0x7ffc:0x7ffe] = bytes([0, 0x80])
        rom, state, converted = [root / f"legacy-v{version}.{suffix}" for suffix in ("rom", "state", "converted")]
        rom.write_bytes(data)
        payload = gzip.decompress((fixtures / f"legacy-v{version}.state.gz").read_bytes())
        assert payload[:8] == b"J8STATE" + bytes([version])
        assert hashlib.sha256(payload[:-32]).digest() == payload[-32:]
        state.write_bytes(payload)
        args = ["--machine", board, "--rom", rom, "--sd-image", image, "--cpu-hz", 10000000]
        if version == 5:
            args += ["--adapter-firmware", firmware]
        run(exe, args + ["--cycles", 64, "--snapshot-in", state, "--snapshot-out", converted])
        assert converted.read_bytes()[:8] == b"J8STATE\x0a"
        run(exe, args + ["--cycles", 64, "--snapshot-in", converted])
    print("PASS: archived snapshot formats 1-5 migrate and resume in format 10")


if __name__ == "__main__":
    executable = str(Path(sys.argv[1]).resolve(strict=True))
    with tempfile.TemporaryDirectory(prefix="jre8emu cli ", dir=Path.cwd()) as directory:
        for cpu in ("6502", "z80"):
            test(executable, Path(directory), cpu)
        test_legacy_snapshots(executable, Path(directory))
