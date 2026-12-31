"""Makes a game's load plan: the patch of its running code that Asterwake applies for a package.

games/<id>/pane_feed.s is the code, and load_plan.json the instruction it takes the place of."""
import json
from pathlib import Path
import struct
import subprocess
import tempfile

# The runtime that knows code of a package's own ("format": 2)
MIN_RUNTIME = 19
NAME = "load_plan.json"


def assemble(source, ndk):
    """The code's bytes and the offsets of its labels, with the NDK's tools."""
    tools = next(Path(ndk).glob("toolchains/llvm/prebuilt/*/bin"))
    with tempfile.TemporaryDirectory() as folder:
        object_file, raw = Path(folder) / "code.o", Path(folder) / "code.bin"
        subprocess.run([tools / "clang", "--target=aarch64-linux-android", "-c", source, "-o", object_file], check=True)
        subprocess.run([tools / "llvm-objcopy", "-O", "binary", "-j", ".text", object_file, raw], check=True)
        symbols = subprocess.run([tools / "llvm-nm", object_file], capture_output=True, text=True, check=True).stdout
        labels = {name: int(at, 16) for at, _, name in (line.split() for line in symbols.splitlines())}
        return raw.read_bytes(), labels


def system_instruction(word):
    """What the runtime's reader refuses in a package's code; a plain no-op is the one it allows."""
    return word >> 24 == 0xD4 or (word >> 24 == 0xD5 and word != 0xD503201F)


def plan(title, settings, code, labels):
    """The plan as the runtime reads it. "settings" is the game's load_plan.json."""
    refused = [f"{word:08x}" for word, in struct.iter_unpack("<I", code) if system_instruction(word)]
    if refused:
        raise ValueError(f"The runtime takes no system instruction or supervisor call from a package: {', '.join(refused)}")
    site = settings["site"]
    # A branch to the code, filled in when the plan is applied
    jump = struct.pack("<I", 0x14000000).hex()
    relocations = [
        dict(offset=labels["mailbox_page"], kind="aarch64_adrp", target="mailbox"),
        dict(offset=labels["mailbox_low"], kind="aarch64_add_lo12", target="mailbox"),
        dict(offset=labels["back"], kind="aarch64_branch26", target="main", addend=site + 4),
    ]
    return dict(format=2, module="main", title_id=title, build_id=settings["build_id"], layout=settings["layout"],
                mailbox_size=settings["mailbox_size"], guest_code=dict(bytes=code.hex(), relocations=relocations),
                patches=[dict(offset=site, expected=settings["expected"], replacement=jump,
                              relocations=[dict(offset=0, kind="aarch64_branch26", target="code", addend=0)])])


def make(folder, title, ndk):
    """The plan of the game in "folder", or None when it has none."""
    settings = folder / NAME
    if not settings.is_file():
        return None
    code, labels = assemble(folder / "pane_feed.s", ndk)
    return plan(title, json.loads(settings.read_text()), code, labels)
