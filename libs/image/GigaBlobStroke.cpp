/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaBlobStroke.h"

#include <QScopedPointer>

#include <KoColorConversionTransformation.h>
#include <KoColorModelStandardIds.h>
#include <KoColorSpace.h>
#include <KoColorSpaceRegistry.h>

#include "kis_paint_device.h"
#include "kis_properties_configuration.h"
#include "KisRegion.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace {

// Output tile size. Each tile reads (tile + 2 * margin)^2 pixels into float
// buffers, so this keeps the memory of one job small (a few MB).
const int TileSize = 256;
// Devices store pixels in 64 px tiles: tiles aligned to it never share one.
const int DeviceTile = 64;

const QString EnabledKey = QStringLiteral("GigaBlob/Enabled");
const QString DistanceKey = QStringLiteral("GigaBlob/MergeDistance");
const QString SoftnessKey = QStringLiteral("GigaBlob/EdgeSoftness");
const QString AmountKey = QStringLiteral("GigaBlob/Amount");
const QString ColorKey = QStringLiteral("GigaBlob/ColorBlend");

// Pixels with less alpha than this count as "not painted" (1/255 = 8-bit noise).
const float Eps = 1.0f / 255.0f;

/**
 * Moves pixels between a device's color space and the renderer's float RGBA.
 *
 * Krita's shared convertPixelsTo() is not thread-safe, and the tiles run in
 * parallel, so the common formats (RGBA 8 bit, 16 bit, 32 bit float) are read
 * directly and anything else gets its own converter, made per tile. Channel order
 * does not matter (colors are only averaged) as long as alpha ends up at index 3,
 * which is true for Krita's RGBA formats (B,G,R,A for integers, R,G,B,A for float).
 */
class PixelIO
{
public:
    explicit PixelIO(const KoColorSpace *cs)
    {
        const bool rgba = cs->colorModelId() == RGBAColorModelID;
        const QString depth = cs->colorDepthId().id();
        if (rgba && depth == Integer8BitsColorDepthID.id()) {
            m_kind = U8;
        } else if (rgba && depth == Integer16BitsColorDepthID.id()) {
            m_kind = U16;
        } else if (rgba && depth == Float32BitsColorDepthID.id()) {
            m_kind = F32;
        } else {
            m_kind = Convert;
            const KoColorSpace *f32 = KoColorSpaceRegistry::instance()->colorSpace(
                RGBAColorModelID.id(), Float32BitsColorDepthID.id(),
                rgba ? cs->profile() : nullptr);
            m_toFloat.reset(cs->createColorConverter(f32,
                KoColorConversionTransformation::internalRenderingIntent(),
                KoColorConversionTransformation::internalConversionFlags()));
            m_fromFloat.reset(f32->createColorConverter(cs,
                KoColorConversionTransformation::internalRenderingIntent(),
                KoColorConversionTransformation::internalConversionFlags()));
        }
    }

    void toFloat(const quint8 *src, float *dst, size_t n) const
    {
        switch (m_kind) {
        case U8:
            for (size_t i = 0; i < n * 4; i++) dst[i] = src[i] * (1.0f / 255.0f);
            break;
        case U16: {
            const quint16 *s = reinterpret_cast<const quint16 *>(src);
            for (size_t i = 0; i < n * 4; i++) dst[i] = s[i] * (1.0f / 65535.0f);
            break;
        }
        case F32:
            std::memcpy(dst, src, n * 4 * sizeof(float));
            break;
        case Convert:
            m_toFloat->transform(src, reinterpret_cast<quint8 *>(dst), qint32(n));
            break;
        }
    }

    void fromFloat(const float *src, quint8 *dst, size_t n) const
    {
        switch (m_kind) {
        case U8:
            for (size_t i = 0; i < n * 4; i++) {
                dst[i] = quint8(qBound(0.0f, src[i], 1.0f) * 255.0f + 0.5f);
            }
            break;
        case U16: {
            quint16 *d = reinterpret_cast<quint16 *>(dst);
            for (size_t i = 0; i < n * 4; i++) {
                d[i] = quint16(qBound(0.0f, src[i], 1.0f) * 65535.0f + 0.5f);
            }
            break;
        }
        case F32:
            std::memcpy(dst, src, n * 4 * sizeof(float));
            break;
        case Convert:
            m_fromFloat->transform(reinterpret_cast<const quint8 *>(src), dst, qint32(n));
            break;
        }
    }

private:
    enum Kind { U8, U16, F32, Convert };
    Kind m_kind = Convert;
    QScopedPointer<KoColorConversionTransformation> m_toFloat;
    QScopedPointer<KoColorConversionTransformation> m_fromFloat;
};

// Read a rect of a device as float RGBA (straight alpha).
std::vector<float> readFloat(KisPaintDeviceSP dev, const QRect &rc)
{
    const size_t n = size_t(rc.width()) * rc.height();
    std::vector<quint8> bytes(n * dev->pixelSize());
    dev->readBytes(bytes.data(), rc);
    std::vector<float> out(n * 4);
    PixelIO(dev->colorSpace()).toFloat(bytes.data(), out.data(), n);
    return out;
}

bool anyAlpha(const std::vector<float> &buf)
{
    for (size_t i = 3; i < buf.size(); i += 4) {
        if (buf[i] > Eps) return true;
    }
    return false;
}

QRect alignOut(const QRect &rc)
{
    if (rc.isEmpty()) return rc;
    auto down = [](int v) { return int(std::floor(double(v) / DeviceTile)) * DeviceTile; };
    const int x0 = down(rc.left());
    const int y0 = down(rc.top());
    const int x1 = down(rc.right()) + DeviceTile;
    const int y1 = down(rc.bottom()) + DeviceTile;
    return QRect(x0, y0, x1 - x0, y1 - y0);
}

} // namespace

GigaBlobStroke::Options GigaBlobStroke::read(const KisPropertiesConfiguration *config)
{
    Options o = defaults();
    o.enabled = false;
    if (!config) return o;
    o.enabled = config->getBool(EnabledKey, false);
    GigaBlobRenderer::Settings &s = o.settings;
    s.mergeDistance = qBound(0.0f, float(config->getDouble(DistanceKey, s.mergeDistance)),
                             GigaBlobRenderer::MaxMergeDistance);
    s.edgeSoftness = qBound(0.5f, float(config->getDouble(SoftnessKey, s.edgeSoftness)), 20.0f);
    s.blobAmount = qBound(0.0f, float(config->getDouble(AmountKey, s.blobAmount)), 1.0f);
    s.colorBlend = qBound(0.0f, float(config->getDouble(ColorKey, s.colorBlend)), 1.0f);
    return o;
}

void GigaBlobStroke::write(KisPropertiesConfiguration *config, const Options &o)
{
    if (!config) return;
    config->setProperty(EnabledKey, o.enabled);
    config->setProperty(DistanceKey, double(o.settings.mergeDistance));
    config->setProperty(SoftnessKey, double(o.settings.edgeSoftness));
    config->setProperty(AmountKey, double(o.settings.blobAmount));
    config->setProperty(ColorKey, double(o.settings.colorBlend));
}

GigaBlobStroke::Options GigaBlobStroke::defaults()
{
    Options o;
    o.enabled = true;
    o.settings.mergeDistance = 20.0f;
    o.settings.edgeSoftness = 1.0f;
    o.settings.blobAmount = 0.5f;
    o.settings.colorBlend = 0.35f;
    return o;
}

int GigaBlobStroke::nearRadius(const GigaBlobRenderer::Settings &s)
{
    // A neck between the stroke and old paint lies within one Merge distance of
    // the stroke (its far end touches the old paint).
    const int r = int(std::ceil(s.mergeDistance)) + int(std::ceil(s.edgeSoftness)) + 2;
    return std::min(r, GigaBlobRenderer::margin(s));
}

QRect GigaBlobStroke::affectedRect(KisPaintDeviceSP stroke, const GigaBlobRenderer::Settings &s)
{
    const QRect extent = stroke ? stroke->extent() : QRect();
    if (extent.isEmpty()) return QRect();
    const int m = GigaBlobRenderer::margin(s);
    return alignOut(extent.adjusted(-m, -m, m, m));
}

QVector<QRect> GigaBlobStroke::tilesFor(KisPaintDeviceSP stroke, const GigaBlobRenderer::Settings &s)
{
    QVector<QRect> tiles;
    const QRect area = affectedRect(stroke, s);
    if (area.isEmpty()) return tiles;

    // Only tiles that have stroke paint within reach: the stroke's region is a list
    // of its 64 px device tiles, so a long diagonal stroke skips the empty corners
    // of its bounding box.
    const QVector<QRect> painted = stroke->region().rects();
    const int reach = GigaBlobRenderer::margin(s);

    for (int y = area.top(); y <= area.bottom(); y += TileSize) {
        for (int x = area.left(); x <= area.right(); x += TileSize) {
            const QRect tile = QRect(x, y, TileSize, TileSize) & area;
            const QRect grown = tile.adjusted(-reach, -reach, reach, reach);
            bool used = false;
            for (const QRect &rc : painted) {
                if (rc.intersects(grown)) {
                    used = true;
                    break;
                }
            }
            if (used) tiles.append(tile);
        }
    }
    return tiles;
}

void GigaBlobStroke::processTile(KisPaintDeviceSP layer, KisPaintDeviceSP stroke,
                                 KisPaintDeviceSP result, const QRect &tile,
                                 const GigaBlobRenderer::Settings &s)
{
    if (tile.isEmpty()) return;

    const int m = GigaBlobRenderer::margin(s);
    const QRect in = tile.adjusted(-m, -m, m, m);
    const int w = in.width();
    const int h = in.height();
    const int tw = tile.width();
    const int th = tile.height();

    const std::vector<float> S = readFloat(stroke, in);
    if (!anyAlpha(S)) return;

    // 1. The stroke's own shape: even tone, clean edge, and its own parts joined
    //    (a scribble fuses into one blob).
    std::vector<float> shape(size_t(tw) * th * 4);
    GigaBlobRenderer::render(S.data(), w, h, shape.data(), m, m, tw, th, s);

    // 2. Joins with the paint already on the layer: the same shape maths on the
    //    stroke laid over the old paint. Where that result has more coverage than
    //    old paint + stroke, and it is near the stroke, it is a neck.
    std::vector<float> L = readFloat(layer, in);
    const bool hasOld = anyAlpha(L);

    std::vector<float> joined;
    std::vector<float> C; // stroke over old paint, straight alpha
    std::vector<int> sums; // summed-area table of the stroke mask, (w+1) x (h+1)
    int rn = 0;

    if (hasOld && s.mergeDistance > 0.0f) {
        C.resize(S.size());
        for (size_t i = 0; i < S.size(); i += 4) {
            const float sa = S[i + 3];
            const float la = L[i + 3];
            const float a = sa + la * (1.0f - sa);
            C[i + 3] = a;
            for (int c = 0; c < 3; c++) {
                C[i + c] = a > 0.0f ? (S[i + c] * sa + L[i + c] * la * (1.0f - sa)) / a : 0.0f;
            }
        }
        joined.resize(size_t(tw) * th * 4);
        GigaBlobRenderer::render(C.data(), w, h, joined.data(), m, m, tw, th, s);

        rn = nearRadius(s);
        sums.assign(size_t(w + 1) * (h + 1), 0);
        for (int y = 0; y < h; y++) {
            int row = 0;
            for (int x = 0; x < w; x++) {
                row += S[(size_t(y) * w + x) * 4 + 3] > Eps ? 1 : 0;
                sums[size_t(y + 1) * (w + 1) + (x + 1)] = sums[size_t(y) * (w + 1) + (x + 1)] + row;
            }
        }
    }

    auto nearStroke = [&](int x, int y) {
        // x, y in "in" coordinates; any stroke pixel in the (2rn+1)^2 box?
        const int x0 = std::max(0, x - rn), y0 = std::max(0, y - rn);
        const int x1 = std::min(w, x + rn + 1), y1 = std::min(h, y + rn + 1);
        const int W = w + 1;
        return sums[size_t(y1) * W + x1] - sums[size_t(y0) * W + x1]
             - sums[size_t(y1) * W + x0] + sums[size_t(y0) * W + x0] > 0;
    };

    // 3. The new stroke: its own shape, plus necks. A neck pixel gets the alpha that,
    //    laid over the old paint, gives the joined coverage, and the blended color.
    std::vector<float> out(size_t(tw) * th * 4, 0.0f);
    bool any = false;
    for (int y = 0; y < th; y++) {
        for (int x = 0; x < tw; x++) {
            const size_t o = (size_t(y) * tw + x) * 4;
            float a = shape[o + 3];
            const float *col = &shape[o];

            if (!joined.empty() && nearStroke(x + m, y + m)) {
                const size_t ci = (size_t(y + m) * w + (x + m)) * 4;
                const float target = joined[o + 3];
                const float have = C[ci + 3];
                if (target > have + Eps) {
                    // neck over old paint (alpha la) = target  =>  neck = (target - la) / (1 - la)
                    const float la = std::min(L[ci + 3], 0.999f);
                    const float neck = std::min(1.0f, (target - la) / (1.0f - la));
                    if (neck > a) {
                        a = neck;
                        col = &joined[o];
                    }
                }
            }

            if (a > Eps) {
                out[o + 0] = col[0];
                out[o + 1] = col[1];
                out[o + 2] = col[2];
                out[o + 3] = a;
                any = true;
            }
        }
    }
    if (!any) return;

    std::vector<quint8> bytes(size_t(tw) * th * result->pixelSize());
    PixelIO(result->colorSpace()).fromFloat(out.data(), bytes.data(), size_t(tw) * th);
    result->writeBytes(bytes.data(), tile);
}

void GigaBlobStroke::processAll(KisPaintDeviceSP layer, KisPaintDeviceSP stroke,
                                KisPaintDeviceSP result, const GigaBlobRenderer::Settings &s)
{
    Q_FOREACH (const QRect &tile, tilesFor(stroke, s)) {
        processTile(layer, stroke, result, tile, s);
    }
}
