/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaGrayscaleView.h"
#include "GigaCanvasTags.h"

#include <QAction>
#include <QImage>
#include <QLabel>
#include <QtMath>

#include <klocalizedstring.h>
#include <kis_icon_utils.h>

#include "KisView.h"
#include "KisViewManager.h"
#include "canvas/kis_canvas2.h"
#include "opengl/kis_opengl_canvas2.h"

namespace
{
const char *TAG_NAME = "gigaGrayscaleTag";

KisOpenGLCanvas2 *glCanvas(KisCanvas2 *canvas)
{
    return canvas ? qobject_cast<KisOpenGLCanvas2 *>(canvas->canvasWidget()) : nullptr;
}

// The small "Grayscale" tag in the canvas's top-left corner. A child label of
// the canvas widget: Qt draws it over the GL canvas, and it ignores the
// mouse/pen so painting under it works as usual.
void showTag(QWidget *canvasWidget, bool on)
{
    QLabel *tag = canvasWidget->findChild<QLabel *>(QLatin1String(TAG_NAME), Qt::FindDirectChildrenOnly);
    if (!on) {
        if (tag) tag->deleteLater();
        return;
    }
    if (!tag) {
        tag = new QLabel(i18nc("@info:canvas tag, the canvas shows in grayscale", "Grayscale"), canvasWidget);
        tag->setObjectName(QLatin1String(TAG_NAME));
        tag->setAttribute(Qt::WA_TransparentForMouseEvents);
        tag->setStyleSheet(QStringLiteral("QLabel { color: #e8e8e8; background: rgba(20,20,20,170);"
                                          " border-radius: 4px; padding: 2px 7px; font-size: 11px; }"));
        tag->adjustSize();
    }
    tag->move(8, 8);
    tag->show();
    tag->raise();
}
} // namespace

bool GigaGrayscaleView::isSupported(KisCanvas2 *canvas)
{
    return glCanvas(canvas) != nullptr;
}

bool GigaGrayscaleView::isOn(KisCanvas2 *canvas)
{
    KisOpenGLCanvas2 *gl = glCanvas(canvas);
    return gl && gl->gigaGrayscale();
}

void GigaGrayscaleView::setOn(KisCanvas2 *canvas, bool on)
{
    KisOpenGLCanvas2 *gl = glCanvas(canvas);
    if (!gl) return;
    gl->gigaSetGrayscale(on);
    // The tag lives in the view's row of canvas tags (GigaCanvasTags) when
    // there is one, next to Mirrored / rotation / Soft Proof.
    if (GigaCanvasTags *tags = GigaCanvasTags::of(canvas->imageView())) {
        showTag(gl, false);
        tags->refresh();
    } else {
        showTag(gl, on);
    }
}

void GigaGrayscaleView::toggle(KisViewManager *viewManager)
{
    KisCanvas2 *canvas = viewManager ? viewManager->canvasBase() : nullptr;
    if (!canvas) return;
    if (!isSupported(canvas)) {
        viewManager->showFloatingMessage(
            i18n("Grayscale View needs canvas acceleration (Preferences > Display)."),
            KisIconUtils::loadIcon(QStringLiteral("warning")));
        return;
    }
    setOn(canvas, !isOn(canvas));
}

void GigaGrayscaleView::syncAction(QAction *action, KisViewManager *viewManager)
{
    if (!action) return;
    KisCanvas2 *canvas = viewManager ? viewManager->canvasBase() : nullptr;
    const bool on = isOn(canvas);
    if (action->isChecked() != on) {
        // Only the check mark; no toggled() side effects.
        const bool blocked = action->blockSignals(true);
        action->setChecked(on);
        action->blockSignals(blocked);
    }
}

QImage GigaGrayscaleView::toGray(const QImage &image)
{
    if (image.isNull()) return image;
    QImage out = image.convertToFormat(QImage::Format_ARGB32);

    // Lookup tables: display value (0..255) -> linear light, and back.
    static const auto tables = []() {
        struct T { float toLinear[256]; quint8 toDisplay[4096]; } t;
        for (int i = 0; i < 256; ++i) t.toLinear[i] = std::pow(i / 255.0f, 2.2f);
        for (int i = 0; i < 4096; ++i) t.toDisplay[i] = quint8(qRound(std::pow(i / 4095.0f, 1.0f / 2.2f) * 255.0f));
        return t;
    }();

    for (int y = 0; y < out.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            const QRgb c = line[x];
            const float lin = 0.2126f * tables.toLinear[qRed(c)] + 0.7152f * tables.toLinear[qGreen(c)]
                + 0.0722f * tables.toLinear[qBlue(c)];
            const int v = tables.toDisplay[qBound(0, int(lin * 4095.0f + 0.5f), 4095)];
            line[x] = qRgba(v, v, v, qAlpha(c));
        }
    }
    return out;
}
