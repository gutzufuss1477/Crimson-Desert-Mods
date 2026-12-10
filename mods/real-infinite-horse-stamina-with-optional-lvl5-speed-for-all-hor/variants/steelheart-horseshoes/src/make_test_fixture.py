"""Extract the four horseshoe test records from locally unpacked build 27279318 data."""
import argparse
from pathlib import Path
import struct


def read_rows(folder, stem):
    header = memoryview((folder / (stem + ".staticinfoheader")).read_bytes())
    body = (folder / (stem + ".staticinfobody")).read_bytes()
    wanted = {1000593: "HorseShoe_HorseArmor_Shoe_II", 1000594: "HorseShoe_HorseArmor_Shoe_III"}
    rows = {}
    position = 2
    for _ in range(struct.unpack_from("<H", header)[0]):
        key, length = struct.unpack_from("<II", header, position)
        position += 8
        name = bytes(header[position:position + length]).decode()
        position += length
        offset, size = struct.unpack_from("<II", header, position)
        position += 8
        if key in wanted:
            record = body[offset:offset + size]
            wire = struct.pack("<III", 1, 1000046, 4)
            if name != wanted[key] or struct.unpack_from("<I", record)[0] != key or record.count(wire) != 1:
                raise ValueError(f"Unexpected retail horseshoe record {key}")
            start = record.index(wire)
            rows[key] = struct.pack("<I", key) + record[start:start + len(wire)]
    return b"".join(rows[key] for key in wanted)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("current", type=Path, help="Root of extracted base and dlc/dlc_01 groups")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    directory = Path("0008/gamedata/binarystaticinfo__/bin")
    base = read_rows(args.current / directory, "iteminfo")
    dlc = read_rows(args.current / "dlc/dlc_01" / directory, "iteminfo.dlc_01")
    args.output.write_bytes(base + dlc)
