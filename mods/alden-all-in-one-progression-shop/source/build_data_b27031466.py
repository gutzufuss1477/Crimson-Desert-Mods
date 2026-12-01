"""Rebuild one Alden ZIP from the prior release, current game localization and the new ASI."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import zipfile
import lz4.block


def sha(data):
    return hashlib.sha256(data).hexdigest()


def build(args):
    profiles = Path(__file__).resolve().parent / "native/profiles/b27031466"
    profile = profiles / args.variant
    recipe = json.loads((profile / "package.json").read_text())
    if sha(args.previous.read_bytes()) != recipe["previousSha256"]:
        raise ValueError("Provide the published 26949954 ZIP for the selected edition.")
    spec = importlib.util.spec_from_file_location("dmm_parser", args.parser)
    parser = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(parser)
    with zipfile.ZipFile(args.previous) as old:
        files = {name: old.read(name) for name in old.namelist()}
    member = "files/0031/gamedata/stringtable/binary__/zho-tw/localstringinfo.paloc"
    raw = (args.current / member.removeprefix("files/")).read_bytes()
    if sha(raw) != recipe["localizationInputSha256"]:
        raise ValueError("Unexpected Traditional Chinese localization for this build.")
    base = parser.parse_paloc_bytes(raw)
    labels = set(recipe["labels"])
    extra = [row for row in parser.parse_paloc_bytes(files[member]) if row["string_key"] in labels]
    if len(extra) != len(labels) or any(row["string_key"] in labels for row in base):
        raise ValueError("Unexpected category label keys.")
    payload = parser.serialize_paloc(base + extra)
    block = lz4.block.compress(payload, store_size=False)
    header = bytearray(raw[:512])
    struct.pack_into("<II", header, 9, len(block), len(payload))
    files[member] = bytes(header) + block
    if sha(files[member]) != recipe["localizationOutputSha256"]:
        raise ValueError("Localization output differs from the release.")
    files["Alden Category Tabs.asi"] = args.asi.read_bytes()
    for name in ("manifest.json", "README.txt"):
        files[name] = (profile / ("package-" + name + ".txt")).read_text(encoding="utf-8").encode()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    tmp = args.output.with_suffix(".tmp")
    with zipfile.ZipFile(tmp, "w") as archive:
        for name, data in sorted(files.items()):
            archive.writestr(zipfile.ZipInfo(name, tuple(recipe["zipTimestamp"])), data, compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(tmp) as archive:
        if archive.testzip() is not None:
            raise ValueError("ZIP integrity check failed.")
    tmp.replace(args.output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--variant", choices=("regular", "dlc"), required=True)
    for field in ("previous", "current", "parser", "asi", "output"):
        cli.add_argument("--" + field, type=Path, required=True)
    build(cli.parse_args())
