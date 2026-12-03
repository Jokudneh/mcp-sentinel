#!/usr/bin/env python3
"""Regenerate data/asset_ids.h from data/asset_index.csv, tolerating short rows."""
import csv, sys


def main(src="data/asset_index.csv", dst="data/asset_ids.h"):
    seen, skipped = set(), 0
    with open(src, newline="") as f, open(dst, "w") as out:
        out.write("#pragma once\n#include <cstdint>\nnamespace ath::ids {\n")
        for row in csv.reader(f):
            if len(row) < 8 or not row[0].startswith("0x"):
                skipped += 1
                continue
            name = row[1].replace("/", "_").replace(".", "_").replace(":", "_")
            if row[0] in seen:
                continue
            seen.add(row[0])
            out.write(f"inline constexpr uint32_t k{name} = {row[0]}u;\n")
        out.write("}\n")
    print(f"{len(seen)} ids, {skipped} rows skipped")


if __name__ == "__main__":
    main(*sys.argv[1:3])
