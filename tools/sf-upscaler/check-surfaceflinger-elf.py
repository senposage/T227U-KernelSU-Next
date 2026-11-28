import argparse
import re
import subprocess
from collections import deque
from pathlib import Path


def readelf(option, path):
    return subprocess.run(
        ["readelf", "-W", option, str(path)], check=True, text=True, capture_output=True,
    ).stdout


def needed(path):
    return set(re.findall(r"\(NEEDED\).*?\[([^]]+)\]", readelf("-d", path)))


def symbols(path):
    required = set()
    exported = set()
    for line in readelf("--dyn-syms", path).splitlines():
        parts = line.split()
        if len(parts) < 8 or not parts[0].rstrip(":").isdigit():
            continue
        if re.fullmatch(r"\(\d+\)", parts[-1]):
            parts.pop()
        binding, visibility, index, name = parts[-4:]
        if index == "UND" and binding not in {"WEAK", "LOCAL"}:
            required.add(name)
        if index != "UND" and binding != "LOCAL" and visibility in {"DEFAULT", "PROTECTED"}:
            exported.add(name.replace("@@", "@"))
            if "@@" in name:
                exported.add(name.split("@@", 1)[0])
    return required, exported


def stock_exports(roots, libraries):
    by_name = {}
    for root in roots:
        for path in root.glob("*.so"):
            if not path.is_file():
                continue
            by_name.setdefault(path.name, path)
    seen = set()
    available = set()
    missing = set()
    queue = deque(sorted(libraries))
    while queue:
        library = queue.popleft()
        if library in seen:
            continue
        seen.add(library)
        if library not in by_name:
            missing.add(library)
            continue
        path = by_name[library]
        available.update(symbols(path)[1])
        queue.extend(sorted(needed(path)))
    return available, missing


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("stock", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--library-dir", action="append", type=Path, default=[])
    args = parser.parse_args()

    header = readelf("-h", args.candidate)
    program = readelf("-l", args.candidate)
    if "AArch64" not in header or "ELF64" not in header or "DYN" not in header:
        raise SystemExit("Candidate is not an AArch64 ELF64 PIE")
    if "Requesting program interpreter: /system/bin/linker64" not in program:
        raise SystemExit("Candidate does not use Android's 64-bit linker")

    stock_deps, candidate_deps = needed(args.stock), needed(args.candidate)
    stock_symbols, candidate_symbols = symbols(args.stock)[0], symbols(args.candidate)[0]
    added_deps = candidate_deps - stock_deps
    added_symbols = candidate_symbols - stock_symbols
    removed_deps = stock_deps - candidate_deps
    print(f"DT_NEEDED stock={len(stock_deps)} candidate={len(candidate_deps)}")
    print("New libraries:", ", ".join(sorted(added_deps)) or "none")
    print("Removed libraries:", ", ".join(sorted(removed_deps)) or "none")
    print("New strong imports:", ", ".join(sorted(added_symbols)) or "none")
    if args.library_dir:
        exported, missing = stock_exports(args.library_dir, candidate_deps)
        unresolved = candidate_symbols - exported
        if missing:
            print("Unavailable library files:", ", ".join(sorted(missing)))
        if unresolved:
            print("Unresolved strong imports:", ", ".join(sorted(unresolved)))
        if missing or unresolved:
            raise SystemExit(1)
        print("PASS: all strong imports resolve in the reference GSI library closure")
    elif added_deps or added_symbols:
        raise SystemExit("Compare new imports against the reference GSI libraries")
    else:
        print("PASS: all candidate libraries and strong imports are in the tablet stock executable")


if __name__ == "__main__":
    main()
