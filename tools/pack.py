#!/usr/bin/env python3
"""Pack a directory tree into a zip, storing already-compressed formats."""
import os, sys, zipfile

STORE = {".pak", ".bank", ".astrm", ".pcapng"}


def pack(src, dst):
    with zipfile.ZipFile(dst, "w", allowZip64=True) as z:
        for root, dirs, files in os.walk(src):
            dirs.sort()
            for name in sorted(files):
                p = os.path.join(root, name)
                arc = os.path.relpath(p, os.path.dirname(src)).replace(os.sep, "/")
                stored = os.path.splitext(name)[1] in STORE
                z.write(p, arc, zipfile.ZIP_STORED if stored else zipfile.ZIP_DEFLATED, None if stored else 3)


if __name__ == "__main__":
    pack(sys.argv[1], sys.argv[2])
