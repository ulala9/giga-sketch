/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_LASSO_SMOOTHER_TEST_H
#define GIGA_LASSO_SMOOTHER_TEST_H

#include <QObject>

class GigaLassoSmootherTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testNoneKeepsPoints();
    void testModesSmoothNoisyCircle_data();
    void testModesSmoothNoisyCircle();
    void testFinishAtPen_data();
    void testFinishAtPen();
    void testStabilizerRestCatchesUp();
    void testStabilizerDelayHoldsLine();
};

#endif
