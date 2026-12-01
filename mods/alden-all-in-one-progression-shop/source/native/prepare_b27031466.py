"""Prepare the Alden native build for Steam 27031466 from local UI fixtures."""
import argparse
from pathlib import Path
import shutil
from prepare_b26949954 import prepare as prepare_ui


def replace_expected(path, changes):
    source = path.read_text(encoding="utf-8")
    for old, new in changes.items():
        if old not in source:
            raise ValueError(f"Unexpected source in {path.name}: {old}")
        source = source.replace(old, new)
    path.write_text(source, encoding="utf-8")


def main(args):
    prepare_ui(args)
    profile = Path(__file__).resolve().parent / "profiles/b27031466" / args.variant
    for name in ("profile_generated.hpp", "version_generated.h"):
        shutil.copyfile(profile / name, args.output / name)

    for name in ("native_tabs.cpp", "native_tests.cpp"):
        replace_expected(args.output / name, {"0x73fa5e8": "0x73fa568", "0x73f21d8": "0x73f2158"})
    previous, current = ("17.3.11", "17.3.12") if args.variant == "regular" else ("17.4.14", "17.4.15")
    replace_expected(args.output / "runtime_generated.hpp", {
        f"{previous} / Steam 26949954": f"{current} / Steam 27031466",
        "Deserialize=0x43dd5d0": "Deserialize=0x43dd4e0",
        "MemoryReaderVtable=0x5cd0888": "MemoryReaderVtable=0x5cd0858",
        "MemoryRead=0x16ce340": "MemoryRead=0x16ce230",
    })


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--variant", choices=("regular", "dlc"), required=True)
    for name in ("ui", "previous-fixtures", "minhook", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    main(parser.parse_args())
