/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaLassoSmootherTest.h"

#include "tool/GigaLassoSmoother.h"

#include <QRandomGenerator>
#include <QtMath>
#include <simpletest.h>

namespace {

using Values = GigaLassoSmoothingSettings::Values;
using Mode = GigaLassoSmoothingSettings::Mode;

Values valuesFor(Mode mode)
{
    Values v;
    v.mode = mode;
    v.weightedDistance = 50.0;
    v.stabilizerSamples = 20;
    v.stabilizerDelay = 0.0;
    v.curveAmount = 0.6;
    v.curveSpeedInfluence = 0.5;
    v.finishAtPen = true;
    return v;
}

// A circle of radius 200 around (300, 300), one sample every ~3 px at 5 ms,
// with +-3 px of seeded random jitter.
QVector<QPointF> noisyCircle(int count = 420)
{
    QRandomGenerator rng(1234);
    QVector<QPointF> points;
    for (int i = 0; i < count; i++) {
        const qreal a = 2 * M_PI * i / count;
        const qreal r = 200 + (rng.generateDouble() * 6.0 - 3.0);
        points << QPointF(300 + r * std::cos(a), 300 + r * std::sin(a));
    }
    return points;
}

QVector<QPointF> run(GigaLassoSmoother &s, const QVector<QPointF> &input)
{
    QVector<QPointF> out;
    s.begin(input.first(), 0, out);
    for (int i = 1; i < input.size(); i++) {
        s.addSample(input[i], i * 5, out);
    }
    s.end(out);
    return out;
}

// How wobbly a line is: standard deviation of its distance to the circle center.
qreal radiusSpread(const QVector<QPointF> &points, int skipFirst = 0)
{
    qreal sum = 0, sum2 = 0;
    int n = 0;
    for (int i = skipFirst; i < points.size(); i++) {
        const qreal r = QLineF(points[i], QPointF(300, 300)).length();
        sum += r;
        sum2 += r * r;
        n++;
    }
    const qreal mean = sum / n;
    return std::sqrt(qMax(0.0, sum2 / n - mean * mean));
}

} // namespace

void GigaLassoSmootherTest::testNoneKeepsPoints()
{
    GigaLassoSmoother s(valuesFor(GigaLassoSmoothingSettings::None), 1.0);
    const QVector<QPointF> input = noisyCircle(50);
    const QVector<QPointF> out = run(s, input);
    QCOMPARE(out, input);
}

void GigaLassoSmootherTest::testModesSmoothNoisyCircle_data()
{
    QTest::addColumn<int>("mode");
    QTest::newRow("weighted") << int(GigaLassoSmoothingSettings::Weighted);
    QTest::newRow("stabilizer") << int(GigaLassoSmoothingSettings::Stabilizer);
    QTest::newRow("curve") << int(GigaLassoSmoothingSettings::SmoothCurve);
}

void GigaLassoSmootherTest::testModesSmoothNoisyCircle()
{
    QFETCH(int, mode);
    GigaLassoSmoother s(valuesFor(Mode(mode)), 1.0);
    const QVector<QPointF> input = noisyCircle();
    const QVector<QPointF> out = run(s, input);

    QVERIFY(out.size() > 20);
    // Skip the start, where the line is still leaving the first point, and
    // the finish toward the pen.
    const int skip = out.size() / 5;
    QVector<QPointF> middle = out.mid(skip, out.size() - 2 * skip);
    const qreal raw = radiusSpread(input);
    const qreal smooth = radiusSpread(middle);
    qDebug() << "raw spread" << raw << "smoothed" << smooth << "points" << out.size();
    QVERIFY2(smooth < raw * 0.6, qPrintable(QString("raw %1 smoothed %2").arg(raw).arg(smooth)));
}

void GigaLassoSmootherTest::testFinishAtPen_data()
{
    QTest::addColumn<int>("mode");
    QTest::newRow("basic") << int(GigaLassoSmoothingSettings::Basic);
    QTest::newRow("weighted") << int(GigaLassoSmoothingSettings::Weighted);
    QTest::newRow("stabilizer") << int(GigaLassoSmoothingSettings::Stabilizer);
    QTest::newRow("curve") << int(GigaLassoSmoothingSettings::SmoothCurve);
}

void GigaLassoSmootherTest::testFinishAtPen()
{
    QFETCH(int, mode);
    const QVector<QPointF> input = noisyCircle(200).mid(0, 120);

    Values v = valuesFor(Mode(mode));
    GigaLassoSmoother on(v, 1.0);
    const QVector<QPointF> outOn = run(on, input);
    QCOMPARE(outOn.last(), input.last());

    if (mode != GigaLassoSmoothingSettings::Basic) {
        v.finishAtPen = false;
        GigaLassoSmoother off(v, 1.0);
        const QVector<QPointF> outOff = run(off, input);
        QVERIFY(QLineF(outOff.last(), input.last()).length() > 1.0);
    }
}

void GigaLassoSmootherTest::testStabilizerRestCatchesUp()
{
    GigaLassoSmoother s(valuesFor(GigaLassoSmoothingSettings::Stabilizer), 1.0);
    QVector<QPointF> out;
    s.begin(QPointF(0, 0), 0, out);
    for (int i = 1; i <= 10; i++) {
        s.addSample(QPointF(i * 10, 0), i * 5, out);
    }
    QVERIFY(QLineF(s.head(), QPointF(100, 0)).length() > 20);
    int steps = 0;
    while (s.restStep(100 + steps * 15, out) && steps < 200) {
        steps++;
    }
    QVERIFY(steps < 200);
    QVERIFY(QLineF(s.head(), QPointF(100, 0)).length() <= 0.75);
}

void GigaLassoSmootherTest::testStabilizerDelayHoldsLine()
{
    Values v = valuesFor(GigaLassoSmoothingSettings::Stabilizer);
    v.stabilizerDelay = 50.0;
    v.finishAtPen = false;
    GigaLassoSmoother s(v, 2.0); // 2 screen px per image px: radius = 25 image px
    QVector<QPointF> out;
    s.begin(QPointF(0, 0), 0, out);
    for (int i = 1; i <= 20; i++) {
        s.addSample(QPointF(i, 0), i * 5, out); // up to 20 image px: inside the dead zone
    }
    QCOMPARE(out.size(), 1);
    s.addSample(QPointF(40, 0), 200, out);
    QVERIFY(out.size() > 1);
}

SIMPLE_TEST_MAIN(GigaLassoSmootherTest)
