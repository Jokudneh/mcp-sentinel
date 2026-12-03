#!/usr/bin/env python3
"""List and verify .pak files (ath format, engine 41.30-beta)."""
import struct, sys, zlib

HDR = "<8sHH8sIQQ"
HSZ = struct.calcsize(HDR)


def read_pak(path, verify=False):
    with open(path, "rb") as f:
        magic, major, minor, chan, count, toc_off, total = struct.unpack(HDR, f.read(HSZ))
        if not magic.startswith(b"ATHPAK"):
            raise ValueError("bad magic")
        f.seek(0, 2)
        real = f.tell()
        if real < total:
            print(f"warning: truncated, header says {total} bytes, file has {real}")
            return []
        f.seek(toc_off)
        out = []
        for i in range(count):
            off, size, crc, flags, nh = struct.unpack("<QQIIQ", f.read(32))
            if verify:
                pos = f.tell()
                f.seek(off)
                c, left = 0, size
                while left:
                    b = f.read(min(left, 1 << 20))
                    c = zlib.crc32(b, c)
                    left -= len(b)
                f.seek(pos)
                if c != crc:
                    print(f"entry {i}: crc mismatch")
            out.append((i, off, size, flags))
        return out


if __name__ == "__main__":
    for entry in read_pak(sys.argv[1], "--verify" in sys.argv):
        print("%4d  off=%-12d size=%-10d flags=%d" % entry)
