/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

// Giga Sketch: tests for the Blob Brush maths (GigaBlobRenderer) and the stroke
// reshaping done on pen lift (GigaBlobStroke).

#include <simpletest.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include <KoColor.h>
#include <KoColorSpace.h>
#include <KoColorSpaceRegistry.h>

#include "GigaBlobStroke.h"
#include "GigaBlobRenderer.h"
#include "kis_group_layer.h"
#include "kis_image.h"
#include "kis_paint_device.h"
#include "kis_painter.h"
#include "kis_properties_configuration.h"

#include "kistest.h"

class TestGigaBlobRenderer : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testNoJoinAtZero();
    void testJoinsBelowDistance();
    void testJoinIndependentOfSize();
    void testEvenTone();
    void testColorBlend();
    void testThinStrokeKept();
    void testMarginIsEnough();
    void testStrokeJoinsOldPaint();
    void testStrokeKeepsOldPaint();
    void testStrokeEvenTone();
    void testOptionsRoundTrip();
};

namespace {

struct Canvas {
    int w, h;
    std::vector<float> px;
    Canvas(int w_, int h_) : w(w_), h(h_), px(size_t(w_) * h_ * 4, 0.0f) {}

    // a hard disk painted "over" what is there, straight alpha
    void disk(float cx, float cy, float rad, float r, float g, float b, float opacity = 1.0f)
    {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                const float d = std::hypot(x + 0.5f - cx, y + 0.5f - cy);
                const float a = std::clamp(rad - d + 0.5f, 0.0f, 1.0f) * opacity;
                if (a <= 0.0f) continue;
                float *p = &px[(size_t(y) * w + x) * 4];
                const float A = p[3];
                const float na = a + A * (1.0f - a);
                const float col[3] = {r, g, b};
                for (int c = 0; c < 3; c++) p[c] = (col[c] * a + p[c] * A * (1.0f - a)) / na;
                p[3] = na;
            }
        }
    }

    std::vector<float> render(const GigaBlobRenderer::Settings &s) const
    {
        std::vector<float> out(px.size());
        GigaBlobRenderer::render(px.data(), w, h, out.data(), 0, 0, w, h, s);
        return out;
    }

    const float *at(const std::vector<float> &buf, int x, int y) const
    {
        return &buf[(size_t(y) * w + x) * 4];
    }
};

GigaBlobRenderer::Settings distance(float d)
{
    GigaBlobRenderer::Settings s;
    s.mergeDistance = d;
    return s;
}

// two disks of radius rad side by side with @p gap pixels between their edges;
// returns the result alpha in the middle of the gap
float gapAlpha(float rad, float gap, float mergeDistance)
{
    Canvas c(int(4 * rad + gap + 200), int(2 * rad + 100));
    const float cy = c.h / 2.0f;
    const float mid = c.w / 2.0f;
    c.disk(mid - gap / 2 - rad, cy, rad, 1, 0, 0);
    c.disk(mid + gap / 2 + rad, cy, rad, 1, 0, 0);
    const std::vector<float> out = c.render(distance(mergeDistance));
    return c.at(out, int(mid), int(cy))[3];
}

// two long vertical strokes (12 px wide, like brush strokes) with @p gap pixels
// between them; returns the result alpha in the middle of the gap, halfway down
float strokeGapAlpha(float gap, float mergeDistance)
{
    Canvas c(int(gap + 160), 260);
    const float mid = c.w / 2.0f;
    for (int y = 30; y < 230; y++) {
        c.disk(mid - gap / 2 - 6, y, 6, 1, 0, 0);
        c.disk(mid + gap / 2 + 6, y, 6, 1, 0, 0);
    }
    const std::vector<float> out = c.render(distance(mergeDistance));
    return c.at(out, int(mid), 130)[3];
}

} // namespace

void TestGigaBlobRenderer::testNoJoinAtZero()
{
    QCOMPARE(gapAlpha(20, 3, 0), 0.0f);
    QCOMPARE(gapAlpha(20, 10, 0), 0.0f);
}

void TestGigaBlobRenderer::testJoinsBelowDistance()
{
    // strokes join when the gap between them is smaller than the Merge distance
    for (float gap : {4.0f, 10.0f, 30.0f, 70.0f}) {
        QVERIFY2(strokeGapAlpha(gap, gap + 3) > 0.99f, qPrintable(QString("gap %1 joins").arg(gap)));
        QVERIFY2(strokeGapAlpha(gap, gap - 3) < 0.01f, qPrintable(QString("gap %1 stays open").arg(gap)));
    }
    QCOMPARE(gapAlpha(20, 10, 16), 1.0f);
    QCOMPARE(gapAlpha(20, 10, 6), 0.0f);
}

void TestGigaBlobRenderer::testJoinIndependentOfSize()
{
    // A blur would thin small dabs until they stop joining at large distances; the
    // closing must not. (Small round dabs need a somewhat larger distance than long
    // strokes: the grown shape can partly go around them.)
    for (float rad : {4.0f, 15.0f, 60.0f}) {
        for (float d : {20.0f, 60.0f, 100.0f}) {
            QVERIFY2(gapAlpha(rad, 8, d) > 0.99f, qPrintable(QString("radius %1, distance %2").arg(rad).arg(d)));
        }
        QVERIFY2(gapAlpha(rad, 8, 4) < 0.01f, qPrintable(QString("radius %1").arg(rad)));
    }
}

void TestGigaBlobRenderer::testEvenTone()
{
    // two overlapping translucent disks: the overlap is not darker than the rest
    Canvas c(200, 120);
    c.disk(80, 60, 30, 0.2f, 0.4f, 0.9f, 0.6f);
    c.disk(120, 60, 30, 0.2f, 0.4f, 0.9f, 0.6f);
    QVERIFY(c.at(c.px, 100, 60)[3] > c.at(c.px, 60, 60)[3] + 0.1f); // raw: overlap is denser

    for (float d : {0.0f, 20.0f}) {
        const std::vector<float> out = c.render(distance(d));
        QCOMPARE(c.at(out, 60, 60)[3], 1.0f);
        QCOMPARE(c.at(out, 100, 60)[3], 1.0f);
        QCOMPARE(c.at(out, 140, 60)[3], 1.0f);
    }
}

void TestGigaBlobRenderer::testColorBlend()
{
    Canvas c(260, 140);
    c.disk(80, 70, 35, 1, 0, 0);
    c.disk(180, 70, 35, 0, 0, 1);
    // gap = 100 - 70 = 30
    const std::vector<float> out = c.render(distance(40));

    const float *mid = c.at(out, 130, 70);
    QCOMPARE(mid[3], 1.0f);
    QVERIFY2(mid[0] > 0.2f && mid[2] > 0.2f, "the neck blends red and blue");

    const float *red = c.at(out, 70, 70);
    QVERIFY2(red[0] > 0.9f && red[2] < 0.1f, "a stroke keeps its own color away from the joint");
    const float *blue = c.at(out, 190, 70);
    QVERIFY2(blue[2] > 0.9f && blue[0] < 0.1f, "a stroke keeps its own color away from the joint");
}

void TestGigaBlobRenderer::testThinStrokeKept()
{
    Canvas c(200, 100);
    for (int x = 20; x < 180; x++) c.disk(x, 50, 1.2f, 0, 1, 0);
    for (float d : {0.0f, 30.0f, 100.0f}) {
        const std::vector<float> out = c.render(distance(d));
        QVERIFY2(c.at(out, 100, 50)[3] > 0.99f, qPrintable(QString("distance %1").arg(d)));
    }
}

void TestGigaBlobRenderer::testMarginIsEnough()
{
    // Rendering a rect from a buffer that only has margin() around it must give
    // the same pixels as rendering it from a much bigger buffer. If not, update
    // jobs (which render small rects) would leave seams and stale stripes.
    Canvas c(400, 400);
    c.disk(150, 200, 40, 1, 0, 0);
    c.disk(245, 210, 45, 0, 0, 1);
    c.disk(200, 120, 12, 0, 1, 0);
    c.disk(205, 300, 25, 1, 1, 0, 0.7f);

    for (float d : {0.0f, 10.0f, 35.0f, 80.0f}) {
        GigaBlobRenderer::Settings s = distance(d);
        const std::vector<float> full = c.render(s);
        const int m = GigaBlobRenderer::margin(s);

        const QRect probes[] = {QRect(180, 180, 40, 40), QRect(120, 100, 64, 64), QRect(200, 250, 30, 70)};
        for (const QRect &r : probes) {
            const QRect need = r.adjusted(-m, -m, m, m);
            std::vector<float> sub(size_t(need.width()) * need.height() * 4, 0.0f);
            for (int y = 0; y < need.height(); y++) {
                for (int x = 0; x < need.width(); x++) {
                    const int sx = need.x() + x, sy = need.y() + y;
                    if (sx < 0 || sy < 0 || sx >= c.w || sy >= c.h) continue;
                    std::copy_n(&c.px[(size_t(sy) * c.w + sx) * 4], 4, &sub[(size_t(y) * need.width() + x) * 4]);
                }
            }
            std::vector<float> out(size_t(r.width()) * r.height() * 4);
            GigaBlobRenderer::render(sub.data(), need.width(), need.height(),
                                     out.data(), m, m, r.width(), r.height(), s);
            float worst = 0.0f;
            for (int y = 0; y < r.height(); y++) {
                for (int x = 0; x < r.width(); x++) {
                    const float *a = &out[(size_t(y) * r.width() + x) * 4];
                    const float *b = c.at(full, r.x() + x, r.y() + y);
                    // color only matters where there is paint
                    worst = std::max(worst, std::abs(a[3] - b[3]));
                    if (b[3] > 0.0f) {
                        for (int k = 0; k < 3; k++) worst = std::max(worst, std::abs(a[k] - b[k]));
                    }
                }
            }
            QVERIFY2(worst < 1e-3f, qPrintable(QString("distance %1, rect %2,%3: off by %4")
                                               .arg(d).arg(r.x()).arg(r.y()).arg(worst)));
        }
    }
}

namespace {

KisPaintDeviceSP disk(const KoColorSpace *cs, const QRectF &r, const QColor &color, KisPaintDeviceSP dev = nullptr)
{
    if (!dev) dev = new KisPaintDevice(cs);
    KisPainter gc(dev);
    gc.setPaintColor(KoColor(color, cs));
    gc.setFillStyle(KisPainter::FillStyleForegroundColor);
    gc.setAntiAliasPolygonFill(true);
    gc.paintEllipse(r);
    gc.end();
    return dev;
}

quint8 alphaAt(KisPaintDeviceSP dev, int x, int y)
{
    KoColor c;
    dev->pixel(x, y, &c);
    return dev->colorSpace()->opacityU8(c.data());
}

GigaBlobRenderer::Settings blobDistance(float d)
{
    GigaBlobRenderer::Settings s;
    s.mergeDistance = d;
    return s;
}

} // namespace

void TestGigaBlobRenderer::testStrokeJoinsOldPaint()
{
    // Old paint on the layer and a new stroke 20 px away: at Merge distance 30 the
    // reshaped stroke reaches over the gap, at 0 it does not.
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    KisPaintDeviceSP layer = disk(cs, QRectF(40, 60, 70, 70), Qt::red);
    KisPaintDeviceSP stroke = disk(cs, QRectF(130, 70, 60, 60), Qt::blue);

    KisPaintDeviceSP joined = new KisPaintDevice(cs);
    GigaBlobStroke::processAll(layer, stroke, joined, blobDistance(30));
    QVERIFY(alphaAt(joined, 120, 95) > 250);

    KisPaintDeviceSP apart = new KisPaintDevice(cs);
    GigaBlobStroke::processAll(layer, stroke, apart, blobDistance(0));
    QCOMPARE(alphaAt(apart, 120, 95), quint8(0));
    // the stroke itself is still there
    QVERIFY(alphaAt(apart, 160, 100) > 250);

    // the tiled result equals one big tile (the margin is enough)
    KisPaintDeviceSP big = new KisPaintDevice(cs);
    const GigaBlobRenderer::Settings s = blobDistance(30);
    GigaBlobStroke::processTile(layer, stroke, big, GigaBlobStroke::affectedRect(stroke, s), s);
    const QRect r = GigaBlobStroke::affectedRect(stroke, s);
    int differing = 0;
    for (int y = r.top(); y <= r.bottom(); y += 3) {
        for (int x = r.left(); x <= r.right(); x += 3) {
            if (std::abs(int(alphaAt(big, x, y)) - int(alphaAt(joined, x, y))) > 1) differing++;
        }
    }
    QCOMPARE(differing, 0);
}

void TestGigaBlobRenderer::testStrokeKeepsOldPaint()
{
    // The result is only the new stroke: far-away old paint is not copied into it,
    // and two old blobs far from the stroke are not joined by it.
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    KisPaintDeviceSP layer = disk(cs, QRectF(20, 20, 40, 40), Qt::red);
    disk(cs, QRectF(75, 20, 40, 40), Qt::red, layer); // 15 px gap, far from the stroke
    KisPaintDeviceSP stroke = disk(cs, QRectF(300, 300, 40, 40), Qt::blue);

    KisPaintDeviceSP out = new KisPaintDevice(cs);
    GigaBlobStroke::processAll(layer, stroke, out, blobDistance(30));
    QCOMPARE(alphaAt(out, 40, 40), quint8(0));
    QCOMPARE(alphaAt(out, 67, 40), quint8(0));
    QVERIFY(alphaAt(out, 320, 320) > 250);
}

void TestGigaBlobRenderer::testStrokeEvenTone()
{
    // A half-transparent soft stroke becomes one solid shape.
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    KisPaintDeviceSP layer = new KisPaintDevice(cs);
    KisPaintDeviceSP stroke = new KisPaintDevice(cs);
    {
        KisPainter gc(stroke);
        QColor c(Qt::black);
        c.setAlpha(170);
        gc.setPaintColor(KoColor(c, cs));
        gc.setFillStyle(KisPainter::FillStyleForegroundColor);
        gc.paintEllipse(QRectF(50, 50, 80, 80));
    }
    KisPaintDeviceSP out = new KisPaintDevice(cs);
    GigaBlobStroke::processAll(layer, stroke, out, blobDistance(10));
    QVERIFY(alphaAt(out, 90, 90) > 250);
    QCOMPARE(alphaAt(out, 20, 20), quint8(0));
}

void TestGigaBlobRenderer::testOptionsRoundTrip()
{
    KisPropertiesConfiguration config;
    QVERIFY(!GigaBlobStroke::read(&config).enabled);

    GigaBlobStroke::Options o = GigaBlobStroke::defaults();
    o.settings.mergeDistance = 42;
    o.settings.colorBlend = 0.6f;
    GigaBlobStroke::write(&config, o);

    const GigaBlobStroke::Options back = GigaBlobStroke::read(&config);
    QVERIFY(back.enabled);
    QCOMPARE(back.settings.mergeDistance, 42.0f);
    QCOMPARE(back.settings.colorBlend, 0.6f);
}

KISTEST_MAIN(TestGigaBlobRenderer)

#include "TestGigaBlobRenderer.moc"
