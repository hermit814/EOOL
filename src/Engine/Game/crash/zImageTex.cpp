#include "xCommon.h"
#include "crash/zImageTex.h"

#include "crash/lodepng.h"
#include "crash/zGoolLog.h"
#include "iAsync.h"
#include "xString.h"
#include "xstransvc.h"

#include <rwcore.h>
#include <stdio.h>
#include <string.h>

// Present in the GameCube RenderWare library (RwTextureRead uses them) but not declared by
// the decomp's headers
extern "C" {
RwImage* RwImageFindRasterFormat(RwImage* ipImage, RwInt32 nRasterType, RwInt32* npWidth, RwInt32* npHeight,
                                 RwInt32* npDepth, RwInt32* npFormat);
RwTexture* RwTextureSetName(RwTexture* texture, const RwChar* name);
}

#define IMG_MAX_SIZE 1024

// ----------------------------------------------------------------------------
// LodePNG's allocators: RenderWare's memory functions
// ----------------------------------------------------------------------------

void* lodepng_malloc(size_t size)
{
    return RWSRCGLOBAL(memoryFuncs).rwmalloc(size ? size : 1, 0);
}

void* lodepng_realloc(void* ptr, size_t new_size)
{
    if (!ptr)
        return lodepng_malloc(new_size);
    return RWSRCGLOBAL(memoryFuncs).rwrealloc(ptr, new_size ? new_size : 1, 0);
}

void lodepng_free(void* ptr)
{
    if (ptr)
        RWSRCGLOBAL(memoryFuncs).rwfree(ptr);
}

// ----------------------------------------------------------------------------
// Decoded images
// ----------------------------------------------------------------------------

struct zImageRGBA
{
    S32 w, h;
    U8* px; // w * h * 4, R G B A, top row first
};

static S32 ImageAlloc(zImageRGBA* img, S32 w, S32 h)
{
    img->w = w;
    img->h = h;
    img->px = NULL;
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384)
        return 0;
    img->px = (U8*)lodepng_malloc((size_t)w * h * 4);
    return img->px != NULL;
}

static void ImageFree(zImageRGBA* img)
{
    lodepng_free(img->px);
    img->px = NULL;
}

static U32 ReadLE16(const U8* p)
{
    return p[0] | (p[1] << 8);
}

static U32 ReadLE32(const U8* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((U32)p[3] << 24);
}

static U32 ReadBE32(const U8* p)
{
    return ((U32)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

// ----------------------------------------------------------------------------
// PNG
// ----------------------------------------------------------------------------

static S32 DecodePNG(const U8* data, U32 size, zImageRGBA* img, U32 aid)
{
    unsigned char* out = NULL;
    unsigned w = 0, h = 0;
    unsigned err = lodepng_decode32(&out, &w, &h, data, size);

    if (err) {
        zGoolLog("PNG 0x%08X: %s", aid, lodepng_error_text(err));
        lodepng_free(out);
        return 0;
    }
    img->w = (S32)w;
    img->h = (S32)h;
    img->px = out;
    return 1;
}

// ----------------------------------------------------------------------------
// BMP (Windows and OS/2 bitmaps: 1, 4, 8, 16, 24 and 32 bits, uncompressed, RLE4, RLE8
// and bitfields)
// ----------------------------------------------------------------------------

static S32 MaskShift(U32 mask)
{
    S32 s = 0;
    if (!mask)
        return 0;
    while (!(mask & 1)) {
        mask >>= 1;
        s++;
    }
    return s;
}

static U8 MaskValue(U32 v, U32 mask)
{
    U32 max;
    if (!mask)
        return 255;
    v = (v & mask) >> MaskShift(mask);
    max = mask >> MaskShift(mask);
    return (U8)(max ? (v * 255 + max / 2) / max : 0);
}

static S32 DecodeBMP(const U8* data, U32 size, zImageRGBA* img, U32 aid)
{
    U32 pixOffset, hdrSize, compression = 0, colors = 0, rmask = 0, gmask = 0, bmask = 0, amask = 0;
    S32 w, h, bpp, topDown = 0, x, y, palEntry, anyAlpha = 0;
    const U8* hdr;
    U8 pal[256][4];

    if (size < 26 || data[0] != 'B' || data[1] != 'M') {
        zGoolLog("BMP 0x%08X: not a bitmap", aid);
        return 0;
    }
    pixOffset = ReadLE32(data + 10);
    hdr = data + 14;
    hdrSize = ReadLE32(hdr);
    if (hdrSize == 12) { // OS/2 core header
        w = (S32)ReadLE16(hdr + 4);
        h = (S32)(S16)ReadLE16(hdr + 6);
        bpp = ReadLE16(hdr + 10);
        palEntry = 3;
    } else if (hdrSize >= 40 && 14 + hdrSize <= size) {
        w = (S32)ReadLE32(hdr + 4);
        h = (S32)ReadLE32(hdr + 8);
        bpp = ReadLE16(hdr + 14);
        compression = ReadLE32(hdr + 16);
        colors = ReadLE32(hdr + 32);
        palEntry = 4;
        if (compression == 3 || compression == 6) { // bitfields
            const U8* m = hdrSize >= 52 ? hdr + 40 : data + 14 + hdrSize;
            if (m + 12 > data + size)
                return 0;
            rmask = ReadLE32(m);
            gmask = ReadLE32(m + 4);
            bmask = ReadLE32(m + 8);
            if (hdrSize >= 56 || compression == 6)
                amask = ReadLE32(m + 12);
        }
    } else {
        zGoolLog("BMP 0x%08X: unknown header (%d bytes)", aid, hdrSize);
        return 0;
    }
    if (h < 0) {
        h = -h;
        topDown = 1;
    }
    if (bpp == 16 && compression == 0) { // 5:5:5
        rmask = 0x7C00;
        gmask = 0x03E0;
        bmask = 0x001F;
    }
    if (bpp == 32 && compression == 0) {
        rmask = 0x00FF0000;
        gmask = 0x0000FF00;
        bmask = 0x000000FF;
        amask = 0xFF000000;
    }

    // palette
    if (bpp <= 8) {
        const U8* p = data + 14 + hdrSize + ((compression == 3) && hdrSize < 52 ? 12 : 0);
        S32 n = colors ? (S32)colors : (1 << bpp);
        S32 i;
        if (n > 256)
            n = 256;
        memset(pal, 0, sizeof(pal));
        for (i = 0; i < n && p + palEntry <= data + size; i++, p += palEntry) {
            pal[i][0] = p[2];
            pal[i][1] = p[1];
            pal[i][2] = p[0];
            pal[i][3] = 255;
        }
    }

    if (!ImageAlloc(img, w, h) || pixOffset >= size)
        return 0;
    memset(img->px, 0, (size_t)w * h * 4);

    if (compression == 1 || compression == 2) { // RLE8 / RLE4
        const U8* p = data + pixOffset;
        const U8* end = data + size;
        S32 rle4 = compression == 2;
        x = 0;
        y = 0; // from the bottom
        while (p + 1 < end && y < h) {
            U32 n = p[0], c = p[1];
            p += 2;
            if (n) { // a run
                U32 i;
                for (i = 0; i < n && x < w; i++, x++) {
                    U32 idx = rle4 ? ((i & 1) ? (c & 0xF) : (c >> 4)) : c;
                    U8* d = img->px + ((size_t)(topDown ? y : h - 1 - y) * w + x) * 4;
                    memcpy(d, pal[idx & 0xFF], 4);
                }
            } else if (c == 0) { // end of line
                x = 0;
                y++;
            } else if (c == 1) { // end of bitmap
                break;
            } else if (c == 2) { // delta
                if (p + 1 >= end)
                    break;
                x += p[0];
                y += p[1];
                p += 2;
            } else { // absolute run of c pixels
                U32 i, bytes = rle4 ? (c + 1) / 2 : c;
                for (i = 0; i < c && p + (rle4 ? i / 2 : i) < end; i++) {
                    U32 idx = rle4 ? ((i & 1) ? (p[i / 2] & 0xF) : (p[i / 2] >> 4)) : p[i];
                    if (x < w) {
                        U8* d = img->px + ((size_t)(topDown ? y : h - 1 - y) * w + x) * 4;
                        memcpy(d, pal[idx & 0xFF], 4);
                    }
                    x++;
                }
                p += (bytes + 1) & ~1u; // word aligned
            }
        }
        return 1;
    }

    {
        U32 stride = ((U32)w * bpp + 31) / 32 * 4;
        for (y = 0; y < h; y++) {
            const U8* row = data + pixOffset + (size_t)y * stride;
            U8* d = img->px + (size_t)(topDown ? y : h - 1 - y) * w * 4;
            if (row + stride > data + size)
                break;
            for (x = 0; x < w; x++, d += 4) {
                switch (bpp) {
                case 1:
                    memcpy(d, pal[(row[x >> 3] >> (7 - (x & 7))) & 1], 4);
                    break;
                case 4:
                    memcpy(d, pal[(row[x >> 1] >> ((x & 1) ? 0 : 4)) & 0xF], 4);
                    break;
                case 8:
                    memcpy(d, pal[row[x]], 4);
                    break;
                case 16: {
                    U32 v = ReadLE16(row + x * 2);
                    d[0] = MaskValue(v, rmask);
                    d[1] = MaskValue(v, gmask);
                    d[2] = MaskValue(v, bmask);
                    d[3] = amask ? MaskValue(v, amask) : 255;
                    break;
                }
                case 24:
                    d[0] = row[x * 3 + 2];
                    d[1] = row[x * 3 + 1];
                    d[2] = row[x * 3];
                    d[3] = 255;
                    break;
                case 32: {
                    U32 v = ReadLE32(row + x * 4);
                    d[0] = MaskValue(v, rmask);
                    d[1] = MaskValue(v, gmask);
                    d[2] = MaskValue(v, bmask);
                    d[3] = amask ? MaskValue(v, amask) : 255;
                    break;
                }
                default:
                    zGoolLog("BMP 0x%08X: %d bits per pixel isn't supported", aid, bpp);
                    ImageFree(img);
                    return 0;
                }
                if (d[3])
                    anyAlpha = 1;
            }
        }
    }
    if (bpp == 32 && !anyAlpha) { // an unused alpha channel (all 0): opaque
        S32 i;
        for (i = 0; i < w * h; i++)
            img->px[i * 4 + 3] = 255;
    }
    return 1;
}

// ----------------------------------------------------------------------------
// Sun raster (RAS): 1, 8, 24 and 32 bits, standard, RGB and byte-encoded (RLE) types,
// with or without a color map
// ----------------------------------------------------------------------------

#define RAS_MAGIC 0x59A66A95
#define RAS_TYPE_OLD 0
#define RAS_TYPE_STANDARD 1
#define RAS_TYPE_ENCODED 2
#define RAS_TYPE_RGB 3

static S32 DecodeRAS(const U8* data, U32 size, zImageRGBA* img, U32 aid)
{
    S32 w, h, depth, type, mapType, mapLength, x, y, n, i;
    U32 rowBytes, need;
    const U8 *map, *src;
    U8* raw = NULL;
    U8 cmap[256][3];
    S32 mapColors = 0;

    if (size < 32 || ReadBE32(data) != RAS_MAGIC) {
        zGoolLog("RAS 0x%08X: not a Sun raster", aid);
        return 0;
    }
    w = (S32)ReadBE32(data + 4);
    h = (S32)ReadBE32(data + 8);
    depth = (S32)ReadBE32(data + 12);
    type = (S32)ReadBE32(data + 20);
    mapType = (S32)ReadBE32(data + 24);
    mapLength = (S32)ReadBE32(data + 28);
    if (depth != 1 && depth != 8 && depth != 24 && depth != 32) {
        zGoolLog("RAS 0x%08X: %d bits per pixel isn't supported", aid, depth);
        return 0;
    }
    if (32 + (U32)mapLength > size)
        return 0;
    map = data + 32;
    if (mapType == 1 && mapLength >= 3) { // RGB: all reds, then greens, then blues
        mapColors = mapLength / 3;
        if (mapColors > 256)
            mapColors = 256;
        for (i = 0; i < mapColors; i++) {
            cmap[i][0] = map[i];
            cmap[i][1] = map[mapLength / 3 + i];
            cmap[i][2] = map[2 * (mapLength / 3) + i];
        }
    }
    src = data + 32 + mapLength;
    rowBytes = (((U32)w * depth + 15) / 16) * 2; // rows are padded to 16 bits
    need = rowBytes * h;

    if (type == RAS_TYPE_ENCODED) { // 0x80 escapes: 80 00 = one 0x80, 80 n v = n + 1 v's
        const U8* p = src;
        const U8* end = data + size;
        U32 o = 0;
        raw = (U8*)lodepng_malloc(need ? need : 1);
        if (!raw)
            return 0;
        while (o < need && p < end) {
            if (*p != 0x80) {
                raw[o++] = *p++;
            } else if (p + 1 < end && p[1] == 0) {
                raw[o++] = 0x80;
                p += 2;
            } else if (p + 2 < end) {
                n = p[1] + 1;
                while (n-- && o < need)
                    raw[o++] = p[2];
                p += 3;
            } else {
                break;
            }
        }
        src = raw;
    } else if (src + need > data + size) {
        zGoolLog("RAS 0x%08X: the image data is short", aid);
        return 0;
    }

    if (!ImageAlloc(img, w, h)) {
        lodepng_free(raw);
        return 0;
    }
    for (y = 0; y < h; y++) {
        const U8* row = src + (size_t)y * rowBytes;
        U8* d = img->px + (size_t)y * w * 4;
        for (x = 0; x < w; x++, d += 4) {
            if (depth == 1) {
                U8 v = (row[x >> 3] >> (7 - (x & 7))) & 1 ? 0 : 255; // 1: black
                d[0] = d[1] = d[2] = v;
            } else if (depth == 8) {
                U8 v = row[x];
                if (mapColors) {
                    d[0] = cmap[v < mapColors ? v : 0][0];
                    d[1] = cmap[v < mapColors ? v : 0][1];
                    d[2] = cmap[v < mapColors ? v : 0][2];
                } else {
                    d[0] = d[1] = d[2] = v; // grayscale
                }
            } else {
                const U8* s = row + x * (depth / 8);
                if (depth == 32)
                    s++; // XBGR / XRGB: the pad byte first
                if (type == RAS_TYPE_RGB) {
                    d[0] = s[0];
                    d[1] = s[1];
                    d[2] = s[2];
                } else { // standard and old rasters store BGR
                    d[0] = s[2];
                    d[1] = s[1];
                    d[2] = s[0];
                }
            }
            d[3] = 255;
        }
    }
    lodepng_free(raw);
    return 1;
}

// ----------------------------------------------------------------------------
// Image to texture
// ----------------------------------------------------------------------------

static S32 Pow2(S32 v)
{
    S32 p = 1;
    while (p < v && p < IMG_MAX_SIZE)
        p <<= 1;
    return p;
}

// Resizes to powers of two, box-filtering down or sampling up (GameCube textures repeat and
// mipmap only at powers of two)
static S32 ImagePow2(zImageRGBA* img)
{
    S32 nw = Pow2(img->w), nh = Pow2(img->h), x, y;
    zImageRGBA out;

    if (nw == img->w && nh == img->h)
        return 1;
    if (!ImageAlloc(&out, nw, nh))
        return 0;
    for (y = 0; y < nh; y++) {
        S32 y0 = y * img->h / nh, y1 = (y + 1) * img->h / nh;
        if (y1 <= y0)
            y1 = y0 + 1;
        for (x = 0; x < nw; x++) {
            S32 x0 = x * img->w / nw, x1 = (x + 1) * img->w / nw, sx, sy, cnt = 0;
            U32 sum[4] = { 0, 0, 0, 0 };
            if (x1 <= x0)
                x1 = x0 + 1;
            for (sy = y0; sy < y1; sy++) {
                for (sx = x0; sx < x1; sx++) {
                    const U8* s = img->px + ((size_t)sy * img->w + sx) * 4;
                    sum[0] += s[0];
                    sum[1] += s[1];
                    sum[2] += s[2];
                    sum[3] += s[3];
                    cnt++;
                }
            }
            {
                U8* d = out.px + ((size_t)y * nw + x) * 4;
                d[0] = (U8)(sum[0] / cnt);
                d[1] = (U8)(sum[1] / cnt);
                d[2] = (U8)(sum[2] / cnt);
                d[3] = (U8)(sum[3] / cnt);
            }
        }
    }
    ImageFree(img);
    *img = out;
    return 1;
}

// The asset's name without its extension, or its ID
static void TextureName(U32 aid, char* name, S32 size)
{
    const char* n = xSTAssetName(aid);
    S32 i;

    if (n && n[0]) {
        strncpy(name, n, size - 1);
        name[size - 1] = '\0';
        for (i = (S32)strlen(name) - 1; i >= 0; i--) {
            if (name[i] == '.') {
                name[i] = '\0';
                break;
            }
            if (name[i] == '/' || name[i] == '\\')
                break;
        }
    } else {
        sprintf(name, "%08X", aid);
    }
}

static RwTexture* ImageToTexture(zImageRGBA* img, U32 aid, const char* texName = NULL)
{
    RwImage* image;
    RwRaster* raster;
    RwTexture* tex;
    RwInt32 rw, rh, rd, rf;
    S32 y;
    char name[32];

    if (!ImagePow2(img))
        return NULL;

    iAsyncLockRW();
    image = RwImageCreate(img->w, img->h, 32);
    if (!image || !RwImageAllocatePixels(image)) {
        if (image)
            RwImageDestroy(image);
        iAsyncUnlockRW();
        zGoolLog("texture 0x%08X: out of memory for a %dx%d image", aid, img->w, img->h);
        return NULL;
    }
    for (y = 0; y < img->h; y++)
        memcpy(image->cpPixels + (size_t)y * image->stride, img->px + (size_t)y * img->w * 4, img->w * 4);

    RwImageFindRasterFormat(image, rwRASTERTYPETEXTURE, &rw, &rh, &rd, &rf);
    raster = RwRasterCreate(rw, rh, rd, rf);
    if (raster && (rw != img->w || rh != img->h)) { // the driver wants another size
        RwRasterDestroy(raster);
        raster = NULL;
    }
    if (!raster || !RwRasterSetFromImage(raster, image)) {
        if (raster)
            RwRasterDestroy(raster);
        RwImageDestroy(image);
        iAsyncUnlockRW();
        zGoolLog("texture 0x%08X: no raster for a %dx%d image", aid, img->w, img->h);
        return NULL;
    }
    RwImageDestroy(image);

    tex = RwTextureCreate(raster);
    if (tex) {
        if (texName) {
            strncpy(name, texName, sizeof(name) - 1);
            name[sizeof(name) - 1] = '\0';
        } else {
            TextureName(aid, name, sizeof(name));
        }
        RwTextureSetName(tex, name);
        RwTextureSetFilterMode(tex, rwFILTERLINEAR);
        RwTextureAddRef(tex);
    } else {
        RwRasterDestroy(raster);
    }
    iAsyncUnlockRW();
    return tex;
}

typedef S32 (*Decoder)(const U8* data, U32 size, zImageRGBA* img, U32 aid);

static void* ReadImageAsset(Decoder decode, const char* kind, U32 aid, void* indata, U32 insize, U32* outsize)
{
    zImageRGBA img;
    RwTexture* tex = NULL;

    img.px = NULL;
    if (indata && insize && decode((const U8*)indata, insize, &img, aid)) {
        tex = ImageToTexture(&img, aid);
        ImageFree(&img);
    }
    if (!tex) {
        zGoolLog("%s 0x%08X: couldn't be loaded as a texture", kind, aid);
        *outsize = insize;
        return NULL;
    }
    *outsize = sizeof(RwTexture);
    return tex;
}

void* zImageTex_PNG_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    return ReadImageAsset(DecodePNG, "PNG", assetid, indata, insize, outsize);
}

void* zImageTex_BMP_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    return ReadImageAsset(DecodeBMP, "BMP", assetid, indata, insize, outsize);
}

void* zImageTex_RAS_Read(void*, U32 assetid, void* indata, U32 insize, U32* outsize)
{
    return ReadImageAsset(DecodeRAS, "RAS", assetid, indata, insize, outsize);
}

void zImageTex_Unload(void* userdata, U32)
{
    RwTexture* tex = (RwTexture*)userdata;
    if (tex) {
        tex->refCount = 1; // as TextureRW3_Unload
        RwTextureDestroy(tex);
    }
}

RwTexture* zImageTex_FindByName(const char* name)
{
    static const char* const exts[] = { "png", "bmp", "ras", "PNG", "BMP", "RAS" };
    char tmp[256];
    U32 size, i;

    for (i = 0; i < sizeof(exts) / sizeof(exts[0]); i++) {
        RwTexture* tex;
        sprintf(tmp, "%.240s.%s", name, exts[i]);
        tex = (RwTexture*)xSTFindAsset(xStrHash(tmp), &size);
        if (tex)
            return tex;
    }
    return NULL;
}

RwTexture* zImageTex_Create(const U8* rgba, S32 w, S32 h, const char* name, U32 aid)
{
    zImageRGBA img;
    RwTexture* tex;

    if (!rgba || w <= 0 || h <= 0 || !ImageAlloc(&img, w, h))
        return NULL;
    memcpy(img.px, rgba, (size_t)w * h * 4);
    tex = ImageToTexture(&img, aid, name);
    ImageFree(&img);
    return tex;
}
