#!/usr/bin/env python3
"""Build a tiny synthetic Crash Bandicoot level (NSD + NSF) for the GOOL tests.

Fields are written in the byte order given on the command line. 'le' is the real PS1
format. 'be' writes every field byte-swapped, which lets an x86 test build that forces
CRASH_HOST_BIG_ENDIAN=1 exercise the exact swap the GameCube performs on real data.
Writes <out>.nsd, <out>.nsf and <out>.h (C arrays + constants).
"""
import struct
import sys

order = sys.argv[1]
out = sys.argv[2]
E = '<' if order == 'le' else '>'

ALPHA = '0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_!'
def eid(s):
    v = 0
    for c in s[:5]:
        v = (v << 6) | ALPHA.index(c)
    return ((v << 1) | 1) & 0xFFFFFFFF

EID_NONE = 0x6396347F
GOOL_EID = eid('TestC')
ZONE_EID = eid('ZoneZ')
WGEO_EID = eid('WrldW')
TPAG_EID = eid('TextT')
TGEO_EID = eid('ModlG')
SVTX_EID = eid('ModlV')
EXEC_IDX = 7
LID = 0x09

def u32(*v): return b''.join(struct.pack(E + 'I', x & 0xFFFFFFFF) for x in v)
def s32(*v): return b''.join(struct.pack(E + 'i', x) for x in v)
def u16(*v): return b''.join(struct.pack(E + 'H', x & 0xFFFF) for x in v)
def s16(*v): return b''.join(struct.pack(E + 'h', x) for x in v)
def pad4(b): return b + b'\0' * (-len(b) % 4)

# ---------------------------------------------------------------- GOOL bytecode
def ins(op, a=0, b=0): return (op << 24) | ((a & 0xFFF) << 12) | (b & 0xFFF)
LIT = lambda n: 0x800 | (n & 0x1FF)        # integer literal n (<< 8)
POOL = lambda i: i & 0x3FF                 # executable constant pool word i
REG = lambda r: 0xE00 | r                  # own register r
PUSHPOP = 0xE1F
FPVAR = lambda i: 0xB00 | (i & 0x3F)       # frame variable fp[i]
MEM0, MEM1 = 63, 64

def anim_wait(wait=1):   # change anim: frame 0, anim 0, wait frames
    return (0x83 << 24) | (wait << 16)
def branch(offset):      # unconditional branch (relative to the next instruction)
    return (0x82 << 24) | (offset & 0x3FF)
RETURN = (0x82 << 24) | (2 << 22)
def ret_nostate_if_pop():  # 0x88: conditional (pop) return with no state
    return (0x88 << 24) | (2 << 22) | (1 << 20) | (0x1F << 14)

FROM_EE_TOGGLE = 0x80000000 | (15 << 8)     # eEventToggle = 15
code = []
# idle state code: wait a frame, loop
IDLE = len(code)
code += [anim_wait(1), branch(-2)]
# event service routine
ESR = len(code)
code += [
    ins(0x11, LIT(1), REG(MEM0)),           # memory[0] = 0x100 (the routine ran)
    ins(0x04, POOL(1), FPVAR(-2)),          # push event == GOOL_EVENT_FROM_EE(eEventToggle)
    ret_nostate_if_pop(),                   # yes: handled here, no state change
    RETURN,                                 # no: let the event map decide
]
# hit state code: answer the sender, count, then idle
HIT = len(code)
code += [
    ins(0x11, LIT(2), PUSHPOP),             # push 0x200 (argument)
    (0x87 << 24) | (7 << 21) | (1 << 18) | (0 << 12) | POOL(2),  # send pool[2] (EAT) to interrupter
    ins(0x00, LIT(1), REG(MEM1)),           # push memory[1] + 0x100
    ins(0x11, PUSHPOP, REG(MEM1)),          # memory[1] = pop
    anim_wait(1), branch(-2),
]

EVENT_MAP_SIZE = 0x2C
event_map = [0xFF] * EVENT_MAP_SIZE
event_map[0x300 >> 8] = 1                   # GOOL_EVENT_HIT -> state 1 (hit)
subtype_map = [0, 0xFF]
maps = event_map + subtype_map

def state(flags, status_c, extern_idx, pc_event, pc_trans, pc_code):
    return u32(flags, status_c) + u16(extern_idx, pc_event, pc_trans, pc_code)
states = state(0, 0, 0, ESR, 0x3FFF, IDLE) + state(0, 0, 0, ESR, 0x3FFF, HIT)

header = u32(EXEC_IDX, 0x300, 0, 127, EVENT_MAP_SIZE, 0)   # type (its exec map index), category (enemy), -, init_sp, subtype map index
pool = u32(GOOL_EID, FROM_EE_TOGGLE, 0x1400)          # own EID (states' code), toggle, GOOL_EVENT_EAT
anims = bytes([2, 0, 1, 0]) + u32(EID_NONE) + u32(0, 0)  # one sprite frame

def entry(eid_, type_, items):
    n = len(items)
    hdr_size = 16 + 4 * (n + 1)
    offsets, body, off = [], b'', hdr_size
    for it in items:
        it = pad4(it)
        offsets.append(off); body += it; off += len(it)
    offsets.append(off)
    return u32(0x100FFFF, eid_, type_, n) + u32(*offsets) + body

gool = entry(GOOL_EID, 11, [header, u32(*code), pool, u16(*maps), states, anims])

# ---------------------------------------------------------------- zone
RECT = (100, 200, 300)
ENTITY_ID = 5
PT = (10, 20, 30)
zone_header = b''.join([
    u32(1),                          # world_count
    u32(WGEO_EID, 0, 0, 0, 0, 0, 0, 0, *([0] * 8)),  # worlds[0]
    b''.join(u32(0, 0, 0, 0, 0, 0, 0, 0, *([0] * 8)) for _ in range(7)),  # worlds
    u32(2, 0, 1, 1),                 # paths_idx, path_count, entity_count, neighbor_count
    u32(ZONE_EID, *([EID_NONE] * 7)), # neighbors: itself
    u32(0, 0) + u32(*([0] * 8)) + u32(*([0] * 32)),  # loadlist
    u32(0),                          # display_flags
    u32(0, 0, 0, 0, 0, 0, 0, 0x4, 0, EID_NONE, 0),   # gfx words (flags: has water -> no box counter)
    bytes([1, 2, 3, 0, 4, 5, 6, 0, 7, 8, 9, 0]),    # sky/ground/far colors
    u16(*range(0x100, 0x100 + 24)),  # object colors
    u16(*range(0x200, 0x200 + 24)),  # player colors
])
# octree: depth 1 in each axis; root (byte offset 36) has 8 children, index x*4 + y*2 + z.
# The lower half (y) is solid scenery (leaf 1); the upper +x,-z child is a wall (leaf 5).
OCT = [1, 1, 0, 0, 1, 1, 0, 0]
OCT[1 * 4 + 1 * 2 + 0] = 5
zone_rect = s32(*RECT) + u32(1000, 1000, 1000, 0) + u16(36, 1, 1, 1) + u16(*OCT)
entity = u32(0) + u16(1, 3, ENTITY_ID, 1) + s16(0, 0, 0) + bytes([EXEC_IDX, 0]) + s16(*PT)
zone = entry(ZONE_EID, 7, [zone_header, zone_rect, entity])

# ---------------------------------------------------------------- world geometry
def colinfo(r, g, b, textured, semi, clut_x=0, no_cull=0):
    return r | (g << 8) | (b << 16) | (clut_x << 24) | (no_cull << 28) | (semi << 29) | (textured << 31)
def rgninfo(uv_idx, color_mode, segment, offs_x, clut_y, offs_y):
    return offs_y | (clut_y << 6) | (offs_x << 13) | (segment << 18) | (color_mode << 20) | (uv_idx << 22)
W_TRANS = (100, 200, 300)
TEX_COL = colinfo(0x40, 0x50, 0x60, 1, 3, clut_x=1)
TEX_RGN = rgninfo(6, 0, 0, 1, 2, 3)   # 8x8, 4-bit, page x 8, y 12, CLUT (16, 2)
FLAT_COL = colinfo(10, 20, 30, 0, 3)
W_VERTS = [(0, 0, 0, 1, 2, 3), (10, 0, 0, 4, 5, 6), (0, -5, 300, 7, 8, 9), (10, 5, 1000, 10, 11, 12)]
def wvert(x, y, z, r, g, b):
    z8, z2, z3 = z & 0xFF, (z >> 8) & 3, (z >> 10) & 7
    return bytes([r, g, b, z8]) + u16(((x & 0x1FFF) << 3) | (z2 << 1), ((y & 0x1FFF) << 3) | z3)
def wpoly(a, b, c, tinf, tpag):
    return u32((c << 20) | (tinf << 8) | (tpag << 5), (a << 20) | (b << 8))
wgeo_header = s32(*W_TRANS) + u32(2, 4, 2, 1, 0) + u32(TPAG_EID, *([0] * 7)) + u32(TEX_COL, TEX_RGN, FLAT_COL)
wgeo = entry(WGEO_EID, 3, [wgeo_header, wpoly(0, 1, 2, 0, 0) + wpoly(1, 3, 2, 2, 0),
                           b''.join(wvert(*v) for v in W_VERTS)])

# ---------------------------------------------------------------- model
M_FRAME = (130, 120, 128)  # frame offsets (vertex = (offs - 128 + v) * 4)
M_VERTS = [(0, 0, 0, 0, 127, 0), (10, 0, 0, 0, 127, 0), (0, 20, 5, 0, 127, 0)]
tgeo = entry(TGEO_EID, 2, [u32(1, 0x1000, 0x1000, 0x2000, 1) + u32(FLAT_COL),
                           u16(0, 6, 12, 0x8000 | 0)])   # flat shaded, texinfo word 0
svtx_frame = (u32(9, TGEO_EID) + s32(*M_FRAME) + s32(0, 0, 0, 0, 0, 0, 0, 0, 0)
              + b''.join(bytes([x, y, z, nx & 0xFF, ny & 0xFF, nz & 0xFF]) for x, y, z, nx, ny, nz in M_VERTS))
svtx = entry(SVTX_EID, 1, [svtx_frame])

# ---------------------------------------------------------------- texture page
# Pixels and CLUTs are raw VRAM data: little-endian whatever the order of the fields.
tpage = bytearray(0x10000)
tpage[0:16] = u16(0x1234, 1) + u32(TPAG_EID, 5, 0)
CLUT = [0x0000, 0x001F, 0x8000 | 0x03E0, 0x7C00]
for i, c in enumerate(CLUT):
    struct.pack_into('<H', tpage, (1 * 16 + 2 * 256 + i) * 2, c)
for y in range(8):
    for x in range(8):
        px, py = 8 + x, 12 + y
        idx = (x + y) % 4
        off = py * 512 + px // 2
        tpage[off] |= idx << (4 * (px & 1))
tpage = bytes(tpage)

# ---------------------------------------------------------------- pages
def page(pgid, entries):
    n = len(entries)
    off = 16 + 4 * (n + 1)
    offs, body = [], b''
    for en in entries:
        offs.append(off); body += en; off += len(en)
    offs.append(off)
    data = u16(0x1234, 0) + u32(pgid, n, 0) + u32(*offs) + body
    assert len(data) <= 0x10000
    return data + b'\0' * (0x10000 - len(data))

def compress(page_data):
    """LZ format of NSPageDecompress: literal runs (< 0x80) and back references."""
    length = len(page_data.rstrip(b'\0'))
    length = min(0x10000, (length + 0x3F) & ~0x3F)
    src = page_data[:length]
    out = bytearray()
    i = 0
    lit = bytearray()
    def flush():
        nonlocal lit
        while lit:
            chunk = lit[:0x7F]; lit = lit[0x7F:]
            out.append(len(chunk)); out.extend(chunk)
    while i < len(src):
        best_len, best_seek = 0, 0
        for seek in range(1, min(i, 0xFFF) + 1):
            l = 0
            while l < 0x40 and i + l < len(src) and src[i + l] == src[i + l - seek]:
                l += 1
            if l > best_len:
                best_len, best_seek = l, seek
            if best_len == 0x40:
                break
        if best_len >= 3:
            span = 0x40 if best_len == 0x40 else min(best_len, 9)
            code_ = 7 if span == 0x40 else span - 3
            flush()
            data = 0x8000 | (best_seek << 3) | code_
            out += bytes([data >> 8, data & 0xFF])
            i += span
        else:
            lit.append(src[i]); i += 1
    flush()
    skip = 0
    return u16(0x1235, 0) + u32(length, skip) + bytes(out) + page_data[length:]

pg0 = page(1, [gool])
pg1 = page(3, [zone, wgeo, tgeo, svtx])
nsf = pg0 + compress(pg1) + tpage

# ---------------------------------------------------------------- nsd
ptes = sorted([(1, GOOL_EID), (3, ZONE_EID), (3, WGEO_EID), (3, TGEO_EID), (3, SVTX_EID), (5, TPAG_EID)],
              key=lambda p: (p[1] >> 15) & 0xFF)
buckets = []
for b in range(256):
    idx = next((i for i, p in enumerate(ptes) if ((p[1] >> 15) & 0xFF) >= b), len(ptes))
    buckets.append(idx)
exec_map = [EID_NONE] * 64
exec_map[EXEC_IDX] = GOOL_EID
nsd = (u32(*buckets) + u32(3, len(ptes), 0, 0, 0, 0, 0, 0) + u32(*([0] * 64))
       + b''.join(u32(pg, e) for pg, e in ptes)
       + u32(1, LID, ZONE_EID, 0, 0) + u32(*exec_map) + u32(0))

open(out + '.nsd', 'wb').write(nsd)
open(out + '.nsf', 'wb').write(nsf)
with open(out + '.h', 'w') as f:
    def arr(name, data):
        f.write('static const unsigned char %s[%d] __attribute__((aligned(32))) = {\n' % (name, len(data)))
        for i in range(0, len(data), 24):
            f.write('  ' + ','.join(str(b) for b in data[i:i + 24]) + ',\n')
        f.write('};\n')
    arr('kNSD', nsd)
    arr('kNSF', nsf)
    f.write('#define T_GOOL_EID 0x%08Xu\n#define T_ZONE_EID 0x%08Xu\n#define T_EXEC_IDX %d\n#define T_LID 0x%X\n'
            % (GOOL_EID, ZONE_EID, EXEC_IDX, LID))
    f.write('#define T_RECT_X %d\n#define T_RECT_Y %d\n#define T_RECT_Z %d\n' % RECT)
    f.write('#define T_PT_X %d\n#define T_PT_Y %d\n#define T_PT_Z %d\n#define T_ENTITY_ID %d\n' % (PT + (ENTITY_ID,)))
    f.write('#define T_NSF_COMPRESSED_BYTES %d\n' % (len(nsf) - 0x20000))
    f.write('#define T_WGEO_EID 0x%08Xu\n#define T_TPAG_EID 0x%08Xu\n#define T_SVTX_EID 0x%08Xu\n' % (WGEO_EID, TPAG_EID, SVTX_EID))
    f.write('#define T_TEX_COL 0x%08Xu\n#define T_TEX_RGN 0x%08Xu\n#define T_FLAT_COL 0x%08Xu\n' % (TEX_COL, TEX_RGN, FLAT_COL))
print(order, 'nsd', len(nsd), 'nsf', len(nsf), 'compressed page', len(nsf) - 0x20000)
