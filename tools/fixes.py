"""Fixes to upstream code that cannot be made from outside it, applied to the staged copy only.

A game that needs one has a fixes.py in its folder: REPLACEMENTS lists the file of the upstream package,
the exact upstream text and what stands in its place."""
import runpy


def replacements(folder):
    path = folder / "fixes.py"
    return runpy.run_path(str(path))["REPLACEMENTS"] if path.is_file() else []


def apply(package, folder):
    for name, old, new in replacements(folder):
        path = package / name
        text = path.read_text()
        if text.count(old) != 1:
            raise SystemExit(f"{name}: the upstream text to replace changed; check {folder.name}/fixes.py")
        path.write_text(text.replace(old, new))
