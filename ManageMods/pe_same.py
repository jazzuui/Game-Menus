# Are two builds of ManageMods.asi the same code? MSVC writes the build time
# into the file (COFF header, export directory, debug directory entries) and
# a checksum. It also names the source file's anonymous namespace
# ?A0x<8 hex digits> in the RTTI type names, a tag made from the folder the
# source was built in: builds a-g of 3.5.0, all built in one folder at
# different times, carry the same tag (0d192203), 3.4.0's folder gave
# 75296d59, and this folder gives b3c71e09. So two builds of the same source
# differ in those bytes only. This compares the files with those fields set
# to zero.
#   python -I pe_same.py <a.asi> <b.asi>
# Prints "same" (exit 0) or where they differ (exit 1).
import re
import struct
import sys


def masked(path):
    b = bytearray(open(path, 'rb').read())
    pe = struct.unpack_from('<I', b, 0x3C)[0]
    assert b[pe:pe + 4] == b'PE\0\0', path + ': not a PE file'
    coff = pe + 4
    sections = struct.unpack_from('<H', b, coff + 2)[0]
    opt_size = struct.unpack_from('<H', b, coff + 16)[0]
    opt = coff + 20
    b[coff + 4:coff + 8] = b'\0' * 4                     # COFF TimeDateStamp
    magic = struct.unpack_from('<H', b, opt)[0]
    b[opt + 64:opt + 68] = b'\0' * 4                     # CheckSum
    dirs = opt + (112 if magic == 0x20B else 96)          # data directories (PE32+ / PE32)
    sec = opt + opt_size

    def off(rva):
        for i in range(sections):
            s = sec + 40 * i
            vsize, va, rsize, raw = struct.unpack_from('<IIII', b, s + 8)
            if va <= rva < va + max(vsize, rsize):
                return raw + rva - va
        return None

    exp_rva, exp_size = struct.unpack_from('<II', b, dirs)
    if exp_rva and off(exp_rva) is not None:
        o = off(exp_rva)
        b[o + 4:o + 8] = b'\0' * 4                       # export directory TimeDateStamp
    dbg_rva, dbg_size = struct.unpack_from('<II', b, dirs + 6 * 8)
    if dbg_rva and off(dbg_rva) is not None:
        o = off(dbg_rva)
        for i in range(dbg_size // 28):
            e = o + 28 * i
            b[e + 4:e + 8] = b'\0' * 4                   # its TimeDateStamp
            kind, size, _, raw = struct.unpack_from('<IIII', b, e + 12)
            if kind in (2, 16) and raw:                  # CodeView (PDB id) / repro hash
                b[raw:raw + size] = b'\0' * size
    # The anonymous namespace's tag (same length, so nothing moves).
    return re.sub(rb'\?A0x[0-9a-f]{8}', b'?A0x00000000', bytes(b))


a, b = masked(sys.argv[1]), masked(sys.argv[2])
if a == b:
    print('same (%d bytes; build time, checksum and namespace tag aside)' % len(a))
    sys.exit(0)
diff = [i for i in range(min(len(a), len(b))) if a[i] != b[i]]
print('differ: sizes %d / %d, %d bytes differ, first at %s' % (len(a), len(b), len(diff), hex(diff[0]) if diff else '-'))
sys.exit(1)
