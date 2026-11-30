/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaNotesDecoration.h"

#include <QPainter>
#include <QPointer>
#include <QTimer>
#include <algorithm>

#include "GigaNote.h"
#include "KisDocument.h"
#include "KisReferenceImagesLayer.h"
#include "KisView.h"
#include "kis_coordinates_converter.h"
#include "kis_canvas2.h"

GigaNotesDecoration::GigaNotesDecoration(QPointer<KisView> view)
    : KisCanvasDecoration(QStringLiteral("gigaNotesDecoration"), view)
{
    // Above the grid (0), guides (90) and assistants (95).
    setPriority(100);
    GigaNote::setDrawnOnTop(true);
}

GigaNotesDecoration::~GigaNotesDecoration()
{
}

void GigaNotesDecoration::drawDecoration(QPainter &gc, const QRectF &updateArea, const KisCoordinatesConverter *converter,
                                         KisCanvas2 *canvas)
{
    if (!view() || !view()->document() || !converter) return;
    KisSharedPtr<KisReferenceImagesLayer> layer = view()->document()->referenceImagesLayer();
    if (!layer) return;

    QVector<GigaNote *> notes = GigaNote::notesOf(layer.data());
    std::stable_sort(notes.begin(), notes.end(), [](GigaNote *a, GigaNote *b) { return a->zIndex() < b->zIndex(); });

    const QTransform documentToWidget = converter->documentToWidgetTransform();
    bool appearing = false;
    for (GigaNote *note : notes) {
        if (!note->isVisible()) continue; // hidden (Show Annotations off) or on the Board
        if (!note->boundingRect().intersects(updateArea)) continue; // updateArea is in document coordinates
        gc.save();
        gc.setTransform(note->absoluteTransformation() * documentToWidget, true);
        qreal opacity = m_opacity;
        if (note->isEditing() || note->isHovered()) opacity = 1.0; // the one you work on stays solid
        const qreal appear = note->appearProgress();
        if (appear < 1.0) {
            // A new note grows in from 94% and fades in (ease out).
            appearing = true;
            const qreal t = 1.0 - (1.0 - appear) * (1.0 - appear);
            const QPointF c(note->size().width() / 2.0, note->size().height() / 2.0);
            const qreal k = 0.94 + 0.06 * t;
            gc.translate(c);
            gc.scale(k, k);
            gc.translate(-c);
            opacity *= t;
        }
        gc.setOpacity(gc.opacity() * opacity);
        note->paintOnTop(gc);
        gc.restore();
    }
    if (appearing && canvas && !m_animationQueued) {
        // Next frame of the appear animation (~60 fps, only while one runs).
        m_animationQueued = true;
        QPointer<KisCanvas2> c(canvas);
        QTimer::singleShot(16, this, [this, c]() {
            m_animationQueued = false;
            if (c) c->updateCanvasDecorations();
        });
    }
}

void GigaNotesDecoration::setNotesOpacity(qreal opacity)
{
    m_opacity = qBound<qreal>(0.0, opacity, 1.0);
}
