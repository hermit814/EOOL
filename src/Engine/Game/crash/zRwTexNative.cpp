#include "crash/zRwTexNative.h"
#include "crash/zBspConvert.h" // zBspAlloc, zBspFree

#include <string.h>

#define RWID_STRUCT 0x01
#define RWID_STRING 0x02

#define RAS_C1555 0x100
#define RAS_C565 0x200
#define RAS_C4444 0x300
#define RAS_LUM8 0x400
#define RAS_C8888 0x500
#define RAS_C888 0x600
#define RAS_C555 0xA00
#define RAS_PAL8 0x2000
#define RAS_PAL4 0x4000

// Direct3D 9 formats
#define D3D_A8R8G8B8 21
#define D3D_X8R8G8B8 22
#define D3D_R8G8B8 20
#define D3D_R5G6B5 23
#define D3D_X1R5G5B5 24
#define D3D_A1R5G5B5 25
#define D3D_A4R4G4B4 26
#define D3D_A8 28
#define D3D_P8 41
#define D3D_L8 50
#define D3D_A8L8 51
#define D3D_A4L4 52
#define FOURCC(a, b, c, d) ((U32)(a) | ((U32)(b) << 8) | ((U32)(c) << 16) | ((U32)(d) << 24))

static U32 LE32(const U8* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((U32)p[3] << 24);
}

static U32 LE16(const U8* p)
{
    return p[0] | (p[1] << 8);
}

static U32 ChunkVersion(U32 libraryID)
{
    if (!(libraryID & 0xFFFF0000))
        return libraryID << 8;
    return (((libraryID >> 14) & 0x3FF00) + 0x30000) | ((libraryID >> 16) & 0x3F);
}

struct zTChunk
{
    U32 type;
    U32 size;
    U32 version;
    const U8* data;
    const U8* end;
};

static S32 ReadChunk(const U8* p, const U8* end, zTChunk* c)
{
    if (p + 12 > end)
        return 0;
    c->type = LE32(p);
    c->size = LE32(p + 4);
    c->version = ChunkVersion(LE32(p + 8));
    c->data = p + 12;
    if (c->size > (U32)(end - c->data))
        return 0;
    c->end = c->data + c->size;
    return 1;
}

static S32 Fail(char* err, U32 errSize, const char* msg)
{
    if (err && errSize) {
        strncpy(err, msg, errSize - 1);
        err[errSize - 1] = 0;
    }
    return ZRWTEX_FAIL;
}

void zRwImage_Free(zRwImage* img)
{
    zBspFree(img->rgba);
    img->rgba = NULL;
}

U32 zRwTexNative_Platform(const U8* body, U32 size)
{
    zTChunk st;
    if (!ReadChunk(body, body + size, &st) || st.type != RWID_STRUCT || st.size < 4)
        return 0;
    return LE32(st.data);
}

// ----------------------------------------------------------------------------
// Pixels
// ----------------------------------------------------------------------------

static U8 Expand(U32 v, S32 bits)
{
    switch (bits) {
    case 1:
        return v ? 255 : 0;
    case 4:
        return (U8)(v * 17);
    case 5:
        return (U8)((v << 3) | (v >> 2));
    case 6:
        return (U8)((v << 2) | (v >> 4));
    }
    return (U8)v;
}

// A 16-bit Direct3D pixel (or a palette's 32-bit entry, given as RGBA bytes) to RGBA
static void Pixel16(U32 v, U32 fmt, U8* o)
{
    switch (fmt) {
    case D3D_A1R5G5B5:
    case D3D_X1R5G5B5:
        o[0] = Expand((v >> 10) & 31, 5);
        o[1] = Expand((v >> 5) & 31, 5);
        o[2] = Expand(v & 31, 5);
        o[3] = fmt == D3D_A1R5G5B5 ? Expand(v >> 15, 1) : 255;
        break;
    case D3D_R5G6B5:
        o[0] = Expand((v >> 11) & 31, 5);
        o[1] = Expand((v >> 5) & 63, 6);
        o[2] = Expand(v & 31, 5);
        o[3] = 255;
        break;
    case D3D_A4R4G4B4:
        o[0] = Expand((v >> 8) & 15, 4);
        o[1] = Expand((v >> 4) & 15, 4);
        o[2] = Expand(v & 15, 4);
        o[3] = Expand(v >> 12, 4);
        break;
    case D3D_A8L8:
        o[0] = o[1] = o[2] = (U8)v;
        o[3] = (U8)(v >> 8);
        break;
    default:
        o[0] = o[1] = o[2] = 0;
        o[3] = 255;
        break;
    }
}

// The Direct3D format a RenderWare raster format is stored in
static U32 D3DFormatOf(U32 rasterFormat, S32 depth)
{
    if (rasterFormat & (RAS_PAL8 | RAS_PAL4))
        return D3D_P8;
    switch (rasterFormat & 0xF00) {
    case RAS_C1555:
        return D3D_A1R5G5B5;
    case RAS_C565:
        return D3D_R5G6B5;
    case RAS_C4444:
        return D3D_A4R4G4B4;
    case RAS_LUM8:
        return D3D_L8;
    case RAS_C8888:
        return D3D_A8R8G8B8;
    case RAS_C888:
        return depth == 24 ? D3D_R8G8B8 : D3D_X8R8G8B8;
    case RAS_C555:
        return D3D_X1R5G5B5;
    }
    return 0;
}

static S32 BytesPerPixel(U32 fmt)
{
    switch (fmt) {
    case D3D_A8R8G8B8:
    case D3D_X8R8G8B8:
        return 4;
    case D3D_R8G8B8:
        return 3;
    case D3D_R5G6B5:
    case D3D_X1R5G5B5:
    case D3D_A1R5G5B5:
    case D3D_A4R4G4B4:
    case D3D_A8L8:
        return 2;
    case D3D_A8:
    case D3D_P8:
    case D3D_L8:
    case D3D_A4L4:
        return 1;
    }
    return 0;
}

// Linear Direct3D pixels (rows of 'stride' bytes) to RGBA. pal: RGBA entries, or NULL.
// For palettes, rows narrower than a byte per pixel hold 4-bit indices (low nibble first).
static S32 DecodeD3D(const U8* src, U32 srcSize, U32 stride, U32 fmt, const U8* pal, S32 palCount, S32 w, S32 h,
                     U8* out)
{
    S32 x, y, bpp = BytesPerPixel(fmt);
    if (!bpp)
        return 0;
    if (fmt == D3D_P8 && stride < (U32)w) {
        if (stride * 2 < (U32)w || stride * h > srcSize)
            return 0;
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                U32 b = src[y * stride + x / 2];
                U32 i = x & 1 ? b >> 4 : b & 15;
                memcpy(out + (y * w + x) * 4, pal + (i < (U32)palCount ? i : 0) * 4, 4);
            }
        }
        return 1;
    }
    if (stride < (U32)(w * bpp) || stride * (h - 1) + w * bpp > srcSize)
        return 0;
    for (y = 0; y < h; y++) {
        const U8* s = src + y * stride;
        U8* o = out + y * w * 4;
        for (x = 0; x < w; x++, s += bpp, o += 4) {
            switch (fmt) {
            case D3D_A8R8G8B8:
            case D3D_X8R8G8B8:
                o[0] = s[2];
                o[1] = s[1];
                o[2] = s[0];
                o[3] = fmt == D3D_A8R8G8B8 ? s[3] : 255;
                break;
            case D3D_R8G8B8:
                o[0] = s[2];
                o[1] = s[1];
                o[2] = s[0];
                o[3] = 255;
                break;
            case D3D_A8:
                o[0] = o[1] = o[2] = 255;
                o[3] = s[0];
                break;
            case D3D_L8:
                o[0] = o[1] = o[2] = s[0];
                o[3] = 255;
                break;
            case D3D_A4L4:
                o[0] = o[1] = o[2] = Expand(s[0] & 15, 4);
                o[3] = Expand(s[0] >> 4, 4);
                break;
            case D3D_P8:
                memcpy(o, pal + (s[0] < palCount ? s[0] : 0) * 4, 4);
                break;
            default:
                Pixel16(LE16(s), fmt, o);
                break;
            }
        }
    }
    return 1;
}

// ----------------------------------------------------------------------------
// DXT
// ----------------------------------------------------------------------------

static void Color565(U32 v, U8* o)
{
    o[0] = Expand((v >> 11) & 31, 5);
    o[1] = Expand((v >> 5) & 63, 6);
    o[2] = Expand(v & 31, 5);
    o[3] = 255;
}

void zRwDecodeDXT(S32 n, const U8* src, U32 srcSize, S32 w, S32 h, U8* rgba)
{
    S32 bw = (w + 3) / 4, bh = (h + 3) / 4, bx, by, i, blockSize = n == 1 ? 8 : 16;
    for (by = 0; by < bh; by++) {
        for (bx = 0; bx < bw; bx++) {
            const U8* b = src + (by * bw + bx) * blockSize;
            const U8* cb = n == 1 ? b : b + 8;
            U8 pal[4][4], alpha[16];
            U32 c0, c1, bits;
            if ((U32)((by * bw + bx + 1) * blockSize) > srcSize)
                return;
            c0 = LE16(cb);
            c1 = LE16(cb + 2);
            Color565(c0, pal[0]);
            Color565(c1, pal[1]);
            if (n != 1 || c0 > c1) {
                for (i = 0; i < 3; i++) {
                    pal[2][i] = (U8)((2 * pal[0][i] + pal[1][i]) / 3);
                    pal[3][i] = (U8)((pal[0][i] + 2 * pal[1][i]) / 3);
                }
                pal[2][3] = pal[3][3] = 255;
            } else {
                for (i = 0; i < 3; i++) {
                    pal[2][i] = (U8)((pal[0][i] + pal[1][i]) / 2);
                    pal[3][i] = 0;
                }
                pal[2][3] = 255;
                pal[3][3] = 0;
            }
            if (n == 3) {
                for (i = 0; i < 16; i++)
                    alpha[i] = (U8)(((b[i / 2] >> ((i & 1) * 4)) & 15) * 17);
            } else if (n == 5) {
                U8 a[8];
                U32 lo = b[2] | (b[3] << 8) | (b[4] << 16), hi = b[5] | (b[6] << 8) | (b[7] << 16);
                a[0] = b[0];
                a[1] = b[1];
                if (a[0] > a[1]) {
                    for (i = 1; i < 7; i++)
                        a[i + 1] = (U8)(((7 - i) * a[0] + i * a[1]) / 7);
                } else {
                    for (i = 1; i < 5; i++)
                        a[i + 1] = (U8)(((5 - i) * a[0] + i * a[1]) / 5);
                    a[6] = 0;
                    a[7] = 255;
                }
                for (i = 0; i < 16; i++) {
                    U32 idx = i < 8 ? (lo >> (i * 3)) & 7 : (hi >> ((i - 8) * 3)) & 7;
                    alpha[i] = a[idx];
                }
            }
            bits = LE32(cb + 4);
            for (i = 0; i < 16; i++) {
                S32 x = bx * 4 + (i & 3), y = by * 4 + i / 4;
                U8* o;
                if (x >= w || y >= h)
                    continue;
                o = rgba + (y * w + x) * 4;
                memcpy(o, pal[(bits >> (i * 2)) & 3], 4);
                if (n != 1)
                    o[3] = alpha[i];
            }
        }
    }
}

// ----------------------------------------------------------------------------
// Direct3D 8, Direct3D 9, Xbox
// ----------------------------------------------------------------------------

struct zTexHeader
{
    U32 filterAddressing;
    const U8* name;
    const U8* mask;
};

static void SetNames(zRwImage* out, const U8* name, const U8* mask, U32 nameLen, U32 maskLen)
{
    memset(out->name, 0, sizeof(out->name));
    memset(out->mask, 0, sizeof(out->mask));
    memcpy(out->name, name, nameLen < 32 ? nameLen : 32);
    memcpy(out->mask, mask, maskLen < 32 ? maskLen : 32);
}

static void Unswizzle(U8* dst, const U8* src, S32 w, S32 h, S32 bpp)
{
    U32 maskU = 0, maskV = 0, u, v;
    S32 i = 1, j = 1, c, x, y;
    do {
        c = 0;
        if (i < w) {
            maskU |= j;
            j <<= 1;
            c = j;
        }
        if (i < h) {
            maskV |= j;
            j <<= 1;
            c = j;
        }
        i <<= 1;
    } while (c);
    v = 0;
    for (y = 0; y < h; y++) {
        u = 0;
        for (x = 0; x < w; x++) {
            memcpy(&dst[(y * w + x) * bpp], &src[(u | v) * bpp], bpp);
            u = (u - maskU) & maskU;
        }
        v = (v - maskV) & maskV;
    }
}

static S32 DecodePC(const zTChunk* st, U32 platform, zRwImage* out, char* err, U32 errSize)
{
    const U8* p = st->data + 4;
    const U8* end = st->end;
    U32 rasterFormat, d3dFormat = 0, compression = 0, hasAlpha = 1, totalSize = 0;
    S32 w, h, depth, numLevels, palCount = 0, i;
    U8 pal[256 * 4];
    const U8* level;
    U32 levelSize;

    if (st->size < 4 + 4 + 64 + 16 + (platform == ZRW_PLATFORM_XBOX ? 4 : 0))
        return Fail(err, errSize, "texture header too short");
    out->filterAddressing = LE32(p);
    SetNames(out, p + 4, p + 36, 32, 32);
    p += 68;
    rasterFormat = LE32(p);
    if (platform == ZRW_PLATFORM_D3D9) {
        d3dFormat = LE32(p + 4);
        w = LE16(p + 8);
        h = LE16(p + 10);
        depth = p[12];
        numLevels = p[13];
        if (p[15] & 8) { // compressed
            compression = d3dFormat == FOURCC('D', 'X', 'T', '1') ? 1 : d3dFormat == FOURCC('D', 'X', 'T', '5') || d3dFormat == FOURCC('D', 'X', 'T', '4') ? 5 : 3;
        }
        hasAlpha = p[15] & 1;
        if (p[15] & 2)
            return Fail(err, errSize, "cube textures aren't supported");
        p += 16;
    } else if (platform == ZRW_PLATFORM_D3D8) {
        hasAlpha = LE32(p + 4);
        w = LE16(p + 8);
        h = LE16(p + 10);
        depth = p[12];
        numLevels = p[13];
        compression = p[15];
        p += 16;
    } else { // Xbox
        hasAlpha = LE16(p + 4);
        w = LE16(p + 8);
        h = LE16(p + 10);
        depth = p[12];
        numLevels = p[13];
        compression = p[15];
        totalSize = LE32(p + 16);
        p += 20;
        if (compression == 0x0C)
            compression = 1;
        else if (compression == 0x0E || compression == 0x0D)
            compression = 3;
        else if (compression == 0x0F)
            compression = 5;
        else if (compression)
            return Fail(err, errSize, "unknown Xbox texture compression");
    }
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096 || numLevels < 1)
        return Fail(err, errSize, "bad texture size");

    if (!compression && (rasterFormat & (RAS_PAL4 | RAS_PAL8))) {
        S32 stored = rasterFormat & RAS_PAL4 ? 32 : 256; // Direct3D keeps 32 entries for 4-bit palettes
        palCount = rasterFormat & RAS_PAL4 ? 16 : 256;
        if (p + stored * 4 > end)
            return Fail(err, errSize, "texture palette cut short");
        for (i = 0; i < palCount; i++) {
            if (platform == ZRW_PLATFORM_XBOX) { // BGRA
                pal[i * 4 + 0] = p[i * 4 + 2];
                pal[i * 4 + 1] = p[i * 4 + 1];
                pal[i * 4 + 2] = p[i * 4 + 0];
                pal[i * 4 + 3] = p[i * 4 + 3];
            } else {
                memcpy(pal + i * 4, p + i * 4, 4);
            }
        }
        p += stored * 4;
    }

    if (platform == ZRW_PLATFORM_XBOX) {
        level = p;
        levelSize = (U32)(end - p);
        if (totalSize < levelSize)
            levelSize = totalSize;
    } else {
        if (p + 4 > end)
            return Fail(err, errSize, "texture data cut short");
        levelSize = LE32(p);
        level = p + 4;
        if (levelSize > (U32)(end - level))
            return Fail(err, errSize, "texture data cut short");
    }

    out->width = w;
    out->height = h;
    out->rgba = (U8*)zBspAlloc(w * h * 4);
    if (!out->rgba)
        return Fail(err, errSize, "out of memory");

    if (compression) {
        memset(out->rgba, 0, w * h * 4);
        zRwDecodeDXT(compression, level, levelSize, w, h, out->rgba);
        if (compression == 1 && !hasAlpha) {
            for (i = 0; i < w * h; i++)
                out->rgba[i * 4 + 3] = 255;
        }
        return ZRWTEX_DECODED;
    }

    {
        U32 fmt = platform == ZRW_PLATFORM_D3D9 && d3dFormat && !(rasterFormat & (RAS_PAL4 | RAS_PAL8))
                      ? d3dFormat
                      : D3DFormatOf(rasterFormat, depth);
        S32 bpp = BytesPerPixel(fmt), ok;
        if (!bpp) {
            zRwImage_Free(out);
            return Fail(err, errSize, "unsupported raster format");
        }
        if (platform == ZRW_PLATFORM_XBOX) {
            // swizzled, a whole number of bytes per pixel
            U8* lin;
            if ((U32)(w * h * bpp) > levelSize) {
                zRwImage_Free(out);
                return Fail(err, errSize, "texture data cut short");
            }
            lin = (U8*)zBspAlloc(w * h * bpp);
            if (!lin) {
                zRwImage_Free(out);
                return Fail(err, errSize, "out of memory");
            }
            Unswizzle(lin, level, w, h, bpp);
            ok = DecodeD3D(lin, w * h * bpp, w * bpp, fmt, pal, palCount, w, h, out->rgba);
            zBspFree(lin);
        } else {
            ok = DecodeD3D(level, levelSize, levelSize / h, fmt, pal, palCount, w, h, out->rgba);
        }
        if (!ok) {
            zRwImage_Free(out);
            return Fail(err, errSize, "texture data doesn't fit its format");
        }
    }
    return ZRWTEX_DECODED;
}

// ----------------------------------------------------------------------------
// PlayStation 2
// ----------------------------------------------------------------------------

#define PS2_NEWSTYLE 0x1
#define PS2_SWIZZLED8 0x2
#define PS2_SWIZZLED4 0x4

static U32 Ps2Swizzle(U32 x, U32 y, U32 logw)
{
#define BX(n) ((x >> (n)) & 1)
#define BY(n) ((y >> (n)) & 1)
    U32 nx, ny, n;
    x ^= (BY(1) ^ BY(2)) << 2;
    nx = (x & 7) | ((x >> 1) & ~7);
    ny = (y & 1) | ((y >> 1) & ~1);
    n = BY(1) | BX(3) << 1;
    return n | nx << 2 | ny << (logw - 1 + 2);
#undef BX
#undef BY
}

static void Ps2MinSize(S32 depth, U32 flags, S32* minw, S32* minh)
{
    *minh = 1;
    *minw = depth == 32 ? 2 : depth == 16 ? 4 : 8;
    if ((flags & PS2_SWIZZLED8) && depth == 8) {
        *minw = 16;
        *minh = 4;
    }
    if ((flags & PS2_SWIZZLED4) && depth == 4) {
        *minw = 32;
        *minh = 4;
    }
}

static U8 Ps2Alpha(U32 a)
{
    a = a * 255 / 128;
    return (U8)(a > 255 ? 255 : a);
}

static void Ps2Color16(U32 v, U8* o)
{
    o[0] = Expand(v & 31, 5);
    o[1] = Expand((v >> 5) & 31, 5);
    o[2] = Expand((v >> 10) & 31, 5);
    o[3] = v & 0x8000 ? 255 : 0;
}

static S32 DecodePS2(const U8* body, const U8* bodyEnd, const zTChunk* st, zRwImage* out, char* err, U32 errSize)
{
    zTChunk name, mask, ras, ext, data;
    const U8* p;
    S32 w, h, depth, tw, th, minw, minh, x, y, i, palCount = 0, logw;
    U32 format, version, flags = 0, pixelSize, paletteSize;
    const U8* px;
    const U8* palp = NULL;
    U8 pal[256 * 4];
    U8* idx = NULL;

    if (st->size < 8)
        return Fail(err, errSize, "texture header too short");
    out->filterAddressing = LE32(st->data + 4);
    if (!ReadChunk(st->end, bodyEnd, &name) || name.type != RWID_STRING || !ReadChunk(name.end, bodyEnd, &mask)
        || mask.type != RWID_STRING || !ReadChunk(mask.end, bodyEnd, &ras) || ras.type != RWID_STRUCT
        || !ReadChunk(ras.data, ras.end, &ext) || ext.type != RWID_STRUCT || ext.size < 0x40
        || !ReadChunk(ext.end, ras.end, &data) || data.type != RWID_STRUCT)
        return Fail(err, errSize, "bad PS2 texture");
    SetNames(out, name.data, mask.data, name.size, mask.size);

    p = ext.data;
    w = (S32)LE32(p);
    h = (S32)LE32(p + 4);
    depth = (S32)LE32(p + 8);
    format = LE16(p + 12);
    version = LE16(p + 14);
    pixelSize = LE32(p + 0x30);
    paletteSize = LE32(p + 0x34);
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096)
        return Fail(err, errSize, "bad texture size");
    if (depth != 4 && depth != 8 && depth != 16 && depth != 32)
        return Fail(err, errSize, "unsupported PS2 texture depth");

    // how it was laid out (librw's ps2raster.cpp: rasterCreateTexture, readNativeTexture)
    if (version >= 2 && (w * h * depth / 8 / 0x10) < 0x7FFF) {
        flags |= PS2_NEWSTYLE;
        if (depth == 8)
            flags |= PS2_SWIZZLED8;
        if (depth == 4 && ext.version > 0x31000)
            flags |= PS2_SWIZZLED4;
    } else if (version == 1 || (version >= 2 && depth == 8)) {
        flags |= PS2_SWIZZLED8;
    }

    if (flags & PS2_NEWSTYLE) {
        if (pixelSize + paletteSize > data.size || pixelSize < 0x50 || (paletteSize && paletteSize < 0x50))
            return Fail(err, errSize, "PS2 texture data cut short");
        px = data.data + 0x50;
        if (paletteSize)
            palp = data.data + pixelSize + 0x50;
    } else {
        px = data.data;
        if (format & (RAS_PAL4 | RAS_PAL8)) {
            if (pixelSize > data.size)
                return Fail(err, errSize, "PS2 texture data cut short");
            palp = data.data + pixelSize;
        }
    }

    if (format & (RAS_PAL4 | RAS_PAL8)) {
        S32 entry = (format & 0xF00) == RAS_C8888 ? 4 : 2;
        palCount = format & RAS_PAL4 ? 16 : 256;
        if (!palp || palp + palCount * entry > data.end)
            return Fail(err, errSize, "PS2 texture palette cut short");
        for (i = 0; i < palCount; i++) {
            // 256-color palettes are stored in CLUT order: index bits 3 and 4 swapped
            S32 s = palCount == 256 && (i & 0x18) && (i & 0x18) != 0x18 ? i ^ 0x18 : i;
            if (entry == 4) {
                memcpy(pal + i * 4, palp + s * 4, 3);
                pal[i * 4 + 3] = Ps2Alpha(palp[s * 4 + 3]);
            } else {
                Ps2Color16(LE16(palp + s * 2), pal + i * 4);
            }
        }
    }

    Ps2MinSize(depth, flags, &minw, &minh);
    tw = w > minw ? w : minw;
    th = h > minh ? h : minh;
    if (px + (U32)(tw * th * depth / 8) > data.end)
        return Fail(err, errSize, "PS2 texture data cut short");

    out->width = w;
    out->height = h;
    out->rgba = (U8*)zBspAlloc(w * h * 4);
    if (!out->rgba)
        return Fail(err, errSize, "out of memory");

    if (depth == 4 || depth == 8) {
        // one index per byte, unswizzled
        idx = (U8*)zBspAlloc(tw * th);
        if (!idx) {
            zRwImage_Free(out);
            return Fail(err, errSize, "out of memory");
        }
        logw = 0;
        for (i = 1; i < tw; i *= 2)
            logw++;
        for (y = 0; y < th; y++) {
            for (x = 0; x < tw; x++) {
                U32 a = (U32)(y * tw + x);
                if ((depth == 8 && (flags & PS2_SWIZZLED8)) || (depth == 4 && (flags & PS2_SWIZZLED4))) {
                    // within each band of 4 rows, pixels are in GS block order
                    U32 mask = (1u << (logw + 2)) - 1;
                    U32 s = Ps2Swizzle(x, y, logw) & mask;
                    U32 band = (U32)(y & ~3) << logw;
                    a = band + s;
                }
                if (depth == 8)
                    idx[y * tw + x] = px[a];
                else
                    idx[y * tw + x] = a & 1 ? px[a >> 1] >> 4 : px[a >> 1] & 15;
            }
        }
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                U32 c = idx[y * tw + x];
                memcpy(out->rgba + (y * w + x) * 4, pal + (c < (U32)palCount ? c : 0) * 4, 4);
            }
        }
        zBspFree(idx);
    } else {
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                U8* o = out->rgba + (y * w + x) * 4;
                if (depth == 32) {
                    const U8* s = px + (y * tw + x) * 4;
                    o[0] = s[0];
                    o[1] = s[1];
                    o[2] = s[2];
                    o[3] = (format & 0xF00) == RAS_C888 ? 255 : Ps2Alpha(s[3]);
                } else {
                    Ps2Color16(LE16(px + (y * tw + x) * 2), o);
                    if ((format & 0xF00) == RAS_C555)
                        o[3] = 255;
                }
            }
        }
    }
    return ZRWTEX_DECODED;
}

S32 zRwTexNative_Decode(const U8* body, U32 size, U32, zRwImage* out, char* err, U32 errSize)
{
    zTChunk st;
    U32 platform;

    memset(out, 0, sizeof(*out));
    if (!ReadChunk(body, body + size, &st) || st.type != RWID_STRUCT || st.size < 4)
        return Fail(err, errSize, "bad texture native");
    platform = LE32(st.data);
    switch (platform) {
    case ZRW_PLATFORM_GAMECUBE:
        return ZRWTEX_GAMECUBE;
    case ZRW_PLATFORM_D3D8:
    case ZRW_PLATFORM_D3D9:
    case ZRW_PLATFORM_XBOX:
        return DecodePC(&st, platform, out, err, errSize);
    case ZRW_FOURCC_PS2:
        return DecodePS2(body, body + size, &st, out, err, errSize);
    }
    return Fail(err, errSize, "texture native from an unknown platform");
}
