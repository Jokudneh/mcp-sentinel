#!/usr/bin/env python3
"""Report #include "..." directives that resolve to no file under include/ or src/."""
import os, re, sys

RX = re.compile(r'#include\s+"([^"]+)"')


def main(root="."):
    have = set()
    for base in ("include", "src"):
        for d, _, fs in os.walk(os.path.join(root, base)):
            for f in fs:
                have.add(os.path.relpath(os.path.join(d, f), os.path.join(root, base)).replace(os.sep, "/"))
    bad = 0
    for d, _, fs in os.walk(os.path.join(root, "src")):
        for f in fs:
            p = os.path.join(d, f)
            with open(p, encoding="utf-8", errors="replace") as fh:
                for n, line in enumerate(fh, 1):
                    m = RX.search(line)
                    if m and m.group(1) not in have:
                        bad += 1
                        print(f"{p}:{n}: missing {m.group(1)}")
    print(f"{bad} unresolved includes")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:2]))
