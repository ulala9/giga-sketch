/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

// Giga Sketch: tests for sketch layers (GigaSketchLayer): the tint keeps
// transparency, the image shows the layer tinted while the layer keeps its
// pixels, and the fill tools' merged reference leaves sketch layers out.

#include <simpletest.h>

#include <KoColor.h>
#include <KoColorSpace.h>
#include <KoColorSpaceRegistry.h>

#include "GigaSketchLayer.h"
#include "commands_new/KisMergeLabeledLayersCommand.h"
#include "kis_group_layer.h"
#include "kis_image.h"
#include "kis_paint_device.h"
#include "kis_paint_layer.h"
#include "kis_meta_data_merge_strategy_registry.h"

#include "kistest.h"

class TestGigaSketchLayer : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testTintKeepsTransparency();
    void testProjectionTinted();
    void testMergedReferenceSkipsSketch();
    void testMergeDownKeepsRealColors();
};

namespace {
QColor pixelAt(KisPaintDeviceSP dev, int x, int y)
{
    QColor c;
    dev->pixel(x, y, &c);
    return c;
}

void setSketch(KisNodeSP node, bool on)
{
    node->setNodeProperty(GigaSketchLayer::propertyId().id(), on);
}
}

void TestGigaSketchLayer::testTintKeepsTransparency()
{
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    KisPaintDeviceSP dev = new KisPaintDevice(cs);
    dev->fill(QRect(0, 0, 10, 10), KoColor(Qt::black, cs));
    dev->fill(QRect(10, 0, 10, 10), KoColor(Qt::white, cs));
    QColor halfBlack(Qt::black);
    halfBlack.setAlpha(128);
    dev->fill(QRect(20, 0, 10, 10), KoColor(halfBlack, cs));
    // x 30..39 stays transparent

    GigaSketchLayer::applyTint(dev, QRect(0, 0, 40, 10));

    const QColor tint = GigaSketchLayer::settings().tint;
    const QColor black = pixelAt(dev, 5, 5);
    QCOMPARE(black.rgb(), tint.rgb());          // screen(black, tint) = tint
    QCOMPARE(black.alpha(), 255);
    QCOMPARE(pixelAt(dev, 15, 5), QColor(Qt::white)); // white stays white
    QCOMPARE(pixelAt(dev, 25, 5).alpha(), 128);       // alpha untouched
    QCOMPARE(pixelAt(dev, 35, 5).alpha(), 0);         // transparent stays so
}

void TestGigaSketchLayer::testProjectionTinted()
{
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    KisImageSP image = new KisImage(0, 64, 64, cs, "sketch");
    KisPaintLayerSP layer = new KisPaintLayer(image, "sketch", OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    layer->paintDevice()->fill(QRect(0, 0, 32, 32), KoColor(Qt::black, cs));
    image->initialRefreshGraph();

    QCOMPARE(pixelAt(image->projection(), 5, 5), QColor(Qt::black));

    setSketch(layer, true);
    QVERIFY(GigaSketchLayer::isSketch(layer));
    layer->setDirty();
    image->waitForDone();

    const QColor shown = pixelAt(image->projection(), 5, 5);
    QVERIFY2(shown.blue() > shown.red(), qPrintable(shown.name(QColor::HexArgb)));
    // Blended at the sketch opacity (default 50%) over a transparent image
    QVERIFY2(qAbs(shown.alpha() - GigaSketchLayer::sketchOpacity(255)) <= 1, qPrintable(shown.name(QColor::HexArgb)));
    // The layer itself keeps its pixels and its projection
    QCOMPARE(pixelAt(layer->paintDevice(), 5, 5), QColor(Qt::black));
    QCOMPARE(pixelAt(layer->projection(), 5, 5), QColor(Qt::black));

    setSketch(layer, false);
    layer->setDirty();
    image->waitForDone();
    QCOMPARE(pixelAt(image->projection(), 5, 5), QColor(Qt::black));
}

void TestGigaSketchLayer::testMergedReferenceSkipsSketch()
{
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    KisImageSP image = new KisImage(0, 64, 64, cs, "sketch");

    // bottom: red line art (x 0..9), group with a sketch (x 10..19) and a
    // normal layer (x 20..29), top: sketch (x 30..39)
    KisPaintLayerSP ink = new KisPaintLayer(image, "ink", OPACITY_OPAQUE_U8);
    image->addNode(ink, image->root());
    ink->paintDevice()->fill(QRect(0, 0, 10, 64), KoColor(Qt::red, cs));

    KisGroupLayerSP group = new KisGroupLayer(image, "group", OPACITY_OPAQUE_U8);
    image->addNode(group, image->root());
    KisPaintLayerSP groupSketch = new KisPaintLayer(image, "group sketch", OPACITY_OPAQUE_U8);
    image->addNode(groupSketch, group);
    groupSketch->paintDevice()->fill(QRect(10, 0, 10, 64), KoColor(Qt::black, cs));
    setSketch(groupSketch, true);
    KisPaintLayerSP groupInk = new KisPaintLayer(image, "group ink", OPACITY_OPAQUE_U8);
    image->addNode(groupInk, group);
    groupInk->paintDevice()->fill(QRect(20, 0, 10, 64), KoColor(Qt::green, cs));

    KisPaintLayerSP sketch = new KisPaintLayer(image, "sketch", OPACITY_OPAQUE_U8);
    image->addNode(sketch, image->root());
    sketch->paintDevice()->fill(QRect(30, 0, 10, 64), KoColor(Qt::black, cs));
    setSketch(sketch, true);

    image->initialRefreshGraph();

    QVERIFY(KisMergeLabeledLayersCommand::gigaAllLayersNeedsMerge(image));

    KisPaintDeviceSP ref = KisMergeLabeledLayersCommand::createRefPaintDevice(image);
    KisMergeLabeledLayersCommand cmd(image, ref, KisMergeLabeledLayersCommand::gigaAllLayersLabels(),
                                     KisMergeLabeledLayersCommand::GroupSelectionPolicy_SelectIfColorLabeled);
    cmd.redo();

    QCOMPARE(pixelAt(ref, 5, 5), QColor(Qt::red));
    QCOMPARE(pixelAt(ref, 15, 5).alpha(), 0);   // sketch inside the group: left out
    QCOMPARE(pixelAt(ref, 25, 5), QColor(Qt::green));
    QCOMPARE(pixelAt(ref, 35, 5).alpha(), 0);   // top sketch: left out

    // Hidden sketch layers don't force the merged path
    sketch->setVisible(false);
    groupSketch->setVisible(false);
    QVERIFY(!KisMergeLabeledLayersCommand::gigaAllLayersNeedsMerge(image));
}

void TestGigaSketchLayer::testMergeDownKeepsRealColors()
{
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    KisImageSP image = new KisImage(0, 64, 64, cs, "sketch");
    KisPaintLayerSP ink = new KisPaintLayer(image, "ink", OPACITY_OPAQUE_U8);
    image->addNode(ink, image->root());
    ink->paintDevice()->fill(QRect(0, 0, 10, 64), KoColor(Qt::red, cs));
    KisPaintLayerSP sketch = new KisPaintLayer(image, "sketch", OPACITY_OPAQUE_U8);
    image->addNode(sketch, image->root());
    sketch->paintDevice()->fill(QRect(10, 0, 10, 64), KoColor(Qt::black, cs));
    setSketch(sketch, true);
    image->initialRefreshGraph();

    image->mergeDown(sketch, KisMetaData::MergeStrategyRegistry::instance()->get("Drop"));
    image->waitForDone();

    QCOMPARE(image->root()->childCount(), 1u);
    KisNodeSP merged = image->root()->firstChild();
    QCOMPARE(pixelAt(merged->paintDevice(), 5, 5), QColor(Qt::red));
    QCOMPARE(pixelAt(merged->paintDevice(), 15, 5), QColor(Qt::black)); // no tint baked in
}

KISTEST_MAIN(TestGigaSketchLayer)

#include "TestGigaSketchLayer.moc"
