/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaNote.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QDomDocument>
#include <QDomElement>
#include <QElapsedTimer>
#include <QPainter>
#include <QPainterPath>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextLayout>

#include <klocalizedstring.h>
#include <KoSelection.h>
#include <KoShapeManager.h>
#include <SvgUtil.h>
#include <libs/flake/svg/parsers/SvgTransformParser.h>
#include <kis_dom_utils.h>

#include "KisDocument.h"
#include "KisPart.h"
#include "KisReferenceImagesLayer.h"
#include "kis_config.h"
#include "GigaMotion.h"

namespace
{
// Layout in note units (about one screen pixel at the zoom the note was
// made at).
constexpr qreal STRIP = 14.0;      ///< height of the darker top band
constexpr qreal PAD = 10.0;        ///< left/right/bottom padding
constexpr qreal PAD_TOP = 7.0;     ///< gap between the band and the text
constexpr qreal CARD_BAR = 5.0;    ///< Card: colored bar on the left
constexpr qreal TAIL = 12.0;       ///< Bubble: height of the tail under the body
const char *CONFIG_STYLE = "gigaNoteStyle";
constexpr qreal MIN_WIDTH = 80.0;
constexpr qreal DEFAULT_WIDTH = 220.0;
constexpr qreal INDENT = 18.0;     ///< list indent (Qt's default is 40)

const char *CONFIG_SHOWN = "gigaShowAnnotations";

bool s_shownLoaded = false;
bool s_shown = true;

qreal pixelSizeFor(int textSize)
{
    switch (textSize) {
    case GigaNote::Small: return 12.0;
    case GigaNote::Large: return 20.0;
    default: return 15.0;
    }
}
} // namespace

struct GigaNote::Private {
    QString html;
    QColor color = GigaNote::defaultColor();
    int textSize = GigaNote::Medium;
    bool collapsed = false;
    bool keepReadable = false;
    int style = GigaNote::Sticky;
    qreal scale = 1.0; ///< document points per note unit
    qreal minHeight = 0.0; ///< note units, 0 = follow the text
    bool editing = false;
    bool hovered = false;
    QElapsedTimer appear; ///< runs while the appear animation plays
    GigaNote::EditView *editView = nullptr;

    // Layout cache (never copied, rebuilt on demand).
    mutable QScopedPointer<QTextDocument> doc;
    mutable bool docDirty = true;
};

// ---- StateCommand --------------------------------------------------------------

GigaNote::StateCommand::StateCommand(const KUndo2MagicString &text, const QVector<GigaNote *> &notes,
                                     const QVector<State> &before, const QVector<State> &after,
                                     KUndo2Command *parent)
    : KUndo2Command(text, parent)
    , m_notes(notes)
    , m_before(before)
    , m_after(after)
{
}

void GigaNote::StateCommand::redo()
{
    if (m_skipRedo) {
        m_skipRedo = false;
        return;
    }
    for (int i = 0; i < m_notes.size(); ++i) m_notes[i]->setState(m_after[i]);
}

void GigaNote::StateCommand::undo()
{
    for (int i = 0; i < m_notes.size(); ++i) m_notes[i]->setState(m_before[i]);
}

// ---- GigaNote ------------------------------------------------------------------

GigaNote::GigaNote()
    : KisReferenceImage()
    , m_d(new Private())
{
    // The width is free; the height follows the text.
    setKeepAspectRatio(false);
    setName(i18n("Note"));
    KoShape::setSize(QSizeF(DEFAULT_WIDTH, STRIP + PAD_TOP + PAD + pixelSizeFor(Medium) * 1.4));
}

GigaNote::GigaNote(const GigaNote &rhs)
    : KisReferenceImage(rhs)
    , m_d(new Private())
{
    m_d->html = rhs.m_d->html;
    m_d->color = rhs.m_d->color;
    m_d->textSize = rhs.m_d->textSize;
    m_d->collapsed = rhs.m_d->collapsed;
    m_d->keepReadable = rhs.m_d->keepReadable;
    m_d->style = rhs.m_d->style;
    m_d->scale = rhs.m_d->scale;
    m_d->minHeight = rhs.m_d->minHeight;
    // editing is a per-shape interface state, not copied
}

GigaNote::~GigaNote()
{
}

KoShape *GigaNote::cloneShape() const
{
    return new GigaNote(*this);
}

GigaNote *GigaNote::create(const QPointF &documentPos, qreal pointsPerScreenPixel, const QString &plainText)
{
    GigaNote *note = new GigaNote();
    note->m_d->scale = pointsPerScreenPixel > 0.0 ? pointsPerScreenPixel : 1.0;
    note->m_d->style = defaultStyle();
    note->m_d->keepReadable = true; // same size on screen at any zoom (can be turned off per note)
    if (!plainText.isEmpty()) {
        QTextDocument doc;
        doc.setPlainText(plainText);
        note->m_d->html = doc.toHtml();
    }
    note->KoShape::setSize(QSizeF(DEFAULT_WIDTH * note->m_d->scale, 10.0));
    note->relayout();
    note->setPosition(documentPos);
    note->setOnBoard(false); // applies View > Show Annotations
    return note;
}

QString GigaNote::html() const
{
    return m_d->html;
}

void GigaNote::setHtml(const QString &html)
{
    if (m_d->html == html) return;
    m_d->html = html;
    m_d->docDirty = true;
    relayout();
}

QString GigaNote::plainText() const
{
    return layoutDocument()->toPlainText();
}

bool GigaNote::isEmpty() const
{
    return plainText().trimmed().isEmpty();
}

QColor GigaNote::color() const
{
    return m_d->color;
}

void GigaNote::setColor(const QColor &color)
{
    if (color.isValid()) m_d->color = color;
}

namespace
{
qreal luminance(const QColor &c)
{
    return 0.2126 * c.redF() + 0.7152 * c.greenF() + 0.0722 * c.blueF();
}
} // namespace

QColor GigaNote::fillColor() const
{
    switch (m_d->style) {
    case Card: {
        // A light card tinted by the note color (the color itself is the bar).
        const QColor c = m_d->color;
        return QColor((c.red() + 3 * 252) / 4, (c.green() + 3 * 252) / 4, (c.blue() + 3 * 250) / 4);
    }
    case Outline:
        return QColor(0, 0, 0, 115); // smoked glass: the art shows through, the text stays readable
    default:
        return m_d->color;
    }
}

QColor GigaNote::textColor() const
{
    if (m_d->style == Outline) {
        // The text is drawn in the note color, lightened until it reads on the dark glass.
        QColor c = m_d->color;
        for (int i = 0; i < 6 && luminance(c) < 0.55; ++i) c = c.lighter(135);
        return c;
    }
    // Relative luminance (sRGB weights) decides dark or light text.
    return luminance(fillColor()) > 0.5 ? QColor(32, 32, 32) : QColor(244, 244, 244);
}

int GigaNote::style() const
{
    return m_d->style;
}

void GigaNote::setStyle(int style)
{
    style = qBound<int>(Sticky, style, Outline);
    if (m_d->style == style) return;
    update();
    m_d->style = style;
    relayout();
    update();
}

QStringList GigaNote::styleNames()
{
    return {i18nc("note style", "Sticky"), i18nc("note style", "Card"), i18nc("note style", "Speech Bubble"),
            i18nc("note style", "Outline")};
}

int GigaNote::defaultStyle()
{
    KisConfig cfg(true);
    return qBound<int>(Sticky, cfg.readEntry<int>(CONFIG_STYLE, Sticky), Outline);
}

void GigaNote::setDefaultStyle(int style)
{
    KisConfig cfg(false);
    cfg.writeEntry<int>(CONFIG_STYLE, qBound<int>(Sticky, style, Outline));
}

QMarginsF GigaNote::insets() const
{
    switch (m_d->style) {
    case Sticky:
        return QMarginsF(PAD, STRIP + PAD_TOP, PAD, PAD);
    case Card:
        return QMarginsF(PAD + CARD_BAR, PAD, PAD, PAD);
    case Bubble:
        return QMarginsF(PAD + 2.0, PAD, PAD + 2.0, PAD + TAIL);
    default:
        return QMarginsF(PAD, PAD, PAD, PAD);
    }
}

int GigaNote::textSize() const
{
    return m_d->textSize;
}

void GigaNote::setTextSize(int size)
{
    size = qBound<int>(Small, size, Large);
    if (m_d->textSize == size) return;
    m_d->textSize = size;
    m_d->docDirty = true;
    relayout();
}

bool GigaNote::isCollapsed() const
{
    return m_d->collapsed;
}

void GigaNote::setCollapsed(bool collapsed)
{
    if (m_d->collapsed == collapsed) return;
    m_d->collapsed = collapsed;
    relayout();
}

qreal GigaNote::contentScale() const
{
    return m_d->scale;
}

void GigaNote::setContentScale(qreal pointsPerUnit)
{
    if (pointsPerUnit <= 0.0 || qFuzzyCompare(pointsPerUnit, m_d->scale)) return;
    const qreal widthUnits = size().width() / m_d->scale;
    m_d->scale = pointsPerUnit;
    KoShape::setSize(QSizeF(widthUnits * m_d->scale, size().height()));
    relayout();
}

bool GigaNote::keepReadable() const
{
    return m_d->keepReadable;
}

void GigaNote::setKeepReadable(bool keep)
{
    m_d->keepReadable = keep;
}

GigaNote::State GigaNote::state() const
{
    State s;
    s.html = m_d->html;
    s.color = m_d->color;
    s.textSize = m_d->textSize;
    s.collapsed = m_d->collapsed;
    s.keepReadable = m_d->keepReadable;
    s.style = m_d->style;
    s.width = size().width() / m_d->scale;
    s.minHeight = m_d->minHeight;
    return s;
}

void GigaNote::setState(const State &s)
{
    update(); // old area
    m_d->html = s.html;
    m_d->color = s.color.isValid() ? s.color : defaultColor();
    m_d->textSize = qBound<int>(Small, s.textSize, Large);
    m_d->collapsed = s.collapsed;
    m_d->keepReadable = s.keepReadable;
    m_d->style = qBound<int>(Sticky, s.style, Outline);
    m_d->minHeight = qMax<qreal>(0.0, s.minHeight);
    m_d->docDirty = true;
    if (s.width > 0.0) KoShape::setSize(QSizeF(s.width * m_d->scale, size().height()));
    relayout();
    update(); // new area
}

void GigaNote::setEditing(bool editing)
{
    if (m_d->editing == editing) return;
    update(); // old area (a collapsed note opens up while it is edited)
    m_d->editing = editing;
    relayout();
    update();
}

bool GigaNote::isEditing() const
{
    return m_d->editing;
}

void GigaNote::setEditView(EditView *view)
{
    if (m_d->editView == view) return;
    update();
    m_d->editView = view;
    relayout();
    update();
}

GigaNote::EditView *GigaNote::editView() const
{
    return m_d->editView;
}

void GigaNote::setHovered(bool hovered)
{
    if (m_d->hovered == hovered) return;
    m_d->hovered = hovered;
    update();
}

bool GigaNote::isHovered() const
{
    return m_d->hovered;
}

namespace
{
constexpr int APPEAR_MS = 170;
}

void GigaNote::startAppear()
{
    if (GigaMotion::enabled()) m_d->appear.start();
}

qreal GigaNote::appearProgress() const
{
    if (!m_d->appear.isValid()) return 1.0;
    const qint64 ms = m_d->appear.elapsed();
    if (ms >= APPEAR_MS) {
        m_d->appear.invalidate();
        return 1.0;
    }
    return qreal(ms) / APPEAR_MS;
}

qreal GigaNote::minHeightUnits() const
{
    return m_d->minHeight;
}

void GigaNote::setMinHeightUnits(qreal units)
{
    units = qMax<qreal>(0.0, units);
    if (qFuzzyCompare(units + 1.0, m_d->minHeight + 1.0)) return;
    update();
    m_d->minHeight = units;
    relayout();
    update();
}

void GigaNote::setSize(const QSizeF &newSize)
{
    // Only the width is the user's; relayout() derives the height.
    const qreal minWidth = MIN_WIDTH * m_d->scale;
    KoShape::setSize(QSizeF(qMax(minWidth, newSize.width()), size().height()));
    relayout();
}

qreal GigaNote::textPixelSize() const
{
    return pixelSizeFor(m_d->textSize);
}

qreal GigaNote::textWidthUnits() const
{
    const QMarginsF m = insets();
    // Whole units: QTextEdit wraps at a whole number of pixels.
    return qMax<qreal>(1.0, qRound(size().width() / m_d->scale - m.left() - m.right()));
}

QPointF GigaNote::textPointAt(const QPointF &shapePoint) const
{
    const QMarginsF m = insets();
    return shapePoint / m_d->scale - QPointF(m.left(), m.top());
}

GigaNote::Part GigaNote::partAt(const QPointF &p, qreal pointsPerScreenPixel, bool withGrips) const
{
    const QSizeF s = size();
    const qreal edge = 5.0 * pointsPerScreenPixel;   // grab zone half-width of an edge
    const qreal corner = 12.0 * pointsPerScreenPixel; // corner grip square
    const QRectF box(QPointF(), s);
    if (withGrips) {
        const bool canGrowDown = !m_d->collapsed || m_d->editing;
        const bool nearRight = qAbs(p.x() - s.width()) <= edge && p.y() >= 0.0 && p.y() <= s.height() + edge;
        const bool nearBottom = qAbs(p.y() - s.height()) <= edge && p.x() >= 0.0 && p.x() <= s.width() + edge;
        const bool inCorner = p.x() >= s.width() - corner && p.x() <= s.width() + edge
            && p.y() >= s.height() - corner && p.y() <= s.height() + edge;
        if (inCorner && canGrowDown) return CornerGrip;
        if (nearRight) return RightEdge;
        if (nearBottom && canGrowDown) return BottomEdge;
    }
    if (!box.contains(p)) return NoPart;
    return stripRect().contains(p) ? StripPart : BodyPart;
}

qreal GigaNote::contentHeightUnits() const
{
    QTextDocument *doc = m_d->editView ? m_d->editView->editDocument() : layoutDocument();
    qreal textHeight = doc->size().height();
    const qreal lineHeight = QFontMetricsF(doc->defaultFont()).lineSpacing();
    if (m_d->collapsed && !m_d->editing) {
        textHeight = lineHeight;
        const QTextBlock first = doc->firstBlock();
        if (first.isValid() && first.layout() && first.layout()->lineCount() > 0) {
            textHeight = first.layout()->lineAt(0).height();
        }
    }
    textHeight = qMax(textHeight, lineHeight);
    const QMarginsF m = insets();
    return m.top() + textHeight + m.bottom();
}

QRectF GigaNote::stripRect() const
{
    // The band you double-click to collapse: the top inset (Sticky: its strip).
    const qreal band = m_d->style == Sticky ? STRIP : insets().top();
    return QRectF(0.0, 0.0, size().width(), band * m_d->scale);
}

QRectF GigaNote::textRect() const
{
    const qreal s = m_d->scale;
    const QMarginsF m = insets();
    return QRectF(m.left() * s, m.top() * s,
                  qMax<qreal>(1.0, size().width() - (m.left() + m.right()) * s),
                  qMax<qreal>(1.0, size().height() - (m.top() + m.bottom()) * s));
}

void GigaNote::setupDocument(QTextDocument *doc, int textSize, qreal textWidthUnits)
{
    QFont font = QApplication::font();
    font.setPixelSize(qRound(pixelSizeFor(textSize)));
    // No hinting: the layout then scales linearly, so the editor (drawn at
    // screen size) wraps lines exactly where the note does.
    font.setHintingPreference(QFont::PreferNoHinting);
    doc->setDefaultFont(font);
    doc->setDocumentMargin(0.0);
    doc->setUseDesignMetrics(true);
    doc->setIndentWidth(INDENT);
    doc->setTextWidth(qMax<qreal>(1.0, textWidthUnits));
}

qreal GigaNote::indentUnits()
{
    return INDENT;
}

void GigaNote::normalizeFonts(QTextDocument *doc)
{
    struct Range {
        int start;
        int length;
        QTextCharFormat format;
    };
    QVector<Range> ranges;
    const QVector<int> props = {QTextFormat::FontPointSize, QTextFormat::FontPixelSize,
                                QTextFormat::FontFamilies, QTextFormat::FontStyleName,
                                QTextFormat::FontSizeAdjustment, QTextFormat::ForegroundBrush,
                                QTextFormat::BackgroundBrush};
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            if (!fragment.isValid()) continue;
            QTextCharFormat format = fragment.charFormat();
            bool changed = false;
            for (int p : props) {
                if (format.hasProperty(p)) {
                    format.clearProperty(p);
                    changed = true;
                }
            }
            if (changed) ranges.append({fragment.position(), fragment.length(), format});
        }
    }
    // Applied afterwards: changing formats while walking would merge
    // fragments under the iterator.
    QTextCursor cursor(doc);
    for (const Range &r : ranges) {
        cursor.setPosition(r.start);
        cursor.setPosition(r.start + r.length, QTextCursor::KeepAnchor);
        cursor.setCharFormat(r.format);
    }
}

QTextDocument *GigaNote::layoutDocument() const
{
    const qreal textWidth = textWidthUnits();
    if (!m_d->doc) {
        m_d->doc.reset(new QTextDocument());
        m_d->docDirty = true;
    }
    if (m_d->docDirty) {
        setupDocument(m_d->doc.data(), m_d->textSize, textWidth);
        if (m_d->html.isEmpty()) {
            m_d->doc->clear();
        } else {
            m_d->doc->setHtml(m_d->html);
            normalizeFonts(m_d->doc.data());
        }
        m_d->docDirty = false;
    } else if (!qFuzzyCompare(m_d->doc->textWidth(), qMax<qreal>(1.0, textWidth))) {
        m_d->doc->setTextWidth(qMax<qreal>(1.0, textWidth));
    }
    return m_d->doc.data();
}

void GigaNote::relayout()
{
    layoutDocument();
    if (m_d->editView) m_d->editView->noteLayoutChanged(); // same width and font in the editor
    qreal heightUnits = contentHeightUnits();
    if (!m_d->collapsed || m_d->editing) heightUnits = qMax(heightUnits, m_d->minHeight);
    KoShape::setSize(QSizeF(size().width(), heightUnits * m_d->scale));
}

void GigaNote::paintNote(QPainter &gc, qreal pointsPerUnit) const
{
    QTextDocument *doc = layoutDocument();

    gc.save();
    gc.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    gc.scale(pointsPerUnit, pointsPerUnit);
    const QRectF box(0.0, 0.0, size().width() / m_d->scale, size().height() / m_d->scale);

    const QColor color = m_d->color;
    QPen border(color.darker(135));
    border.setWidthF(1.0);
    border.setCosmetic(true);

    switch (m_d->style) {
    case Sticky: {
        // Square box with a darker top strip (no shadow, no rounding: user choice).
        const QRectF body = box;
        QPainterPath shape;
        shape.addRect(body);
        gc.fillPath(shape, color);
        gc.save();
        gc.setClipPath(shape);
        gc.fillRect(QRectF(body.left(), body.top(), body.width(), STRIP), color.darker(112));
        gc.restore();
        gc.setPen(border);
        gc.setBrush(Qt::NoBrush);
        gc.drawPath(shape);
        break;
    }
    case Card: {
        // Flat light card with the color as a bar down the left edge.
        QPainterPath shape;
        shape.addRect(box);
        gc.fillPath(shape, fillColor());
        gc.save();
        gc.setClipPath(shape);
        gc.fillRect(QRectF(box.left(), box.top(), CARD_BAR, box.height()), color);
        gc.restore();
        QPen thin(QColor(0, 0, 0, 60));
        thin.setWidthF(1.0);
        thin.setCosmetic(true);
        gc.setPen(thin);
        gc.setBrush(Qt::NoBrush);
        gc.drawPath(shape);
        break;
    }
    case Bubble: {
        // Square body with a tail at the bottom-left.
        const QRectF body = box.adjusted(0.0, 0.0, 0.0, -TAIL);
        QPainterPath shape;
        shape.addRect(body);
        QPainterPath tail;
        const qreal x = body.left() + qMin<qreal>(22.0, body.width() * 0.25);
        tail.moveTo(x, body.bottom() - 1.0);
        tail.lineTo(x - 6.0, box.bottom());
        tail.lineTo(x + 12.0, body.bottom() - 1.0);
        tail.closeSubpath();
        shape = shape.united(tail);
        gc.fillPath(shape, color);
        gc.setPen(border);
        gc.setBrush(Qt::NoBrush);
        gc.drawPath(shape);
        break;
    }
    default: {
        // Outline: see-through dark glass with a colored border.
        QPainterPath shape;
        shape.addRect(box.adjusted(1.0, 1.0, -1.0, -1.0));
        gc.fillPath(shape, fillColor());
        QPen line(textColor());
        line.setWidthF(1.6);
        line.setCosmetic(true);
        gc.setPen(line);
        gc.setBrush(Qt::NoBrush);
        gc.drawPath(shape);
        break;
    }
    }

    // Editing: the box gets an accent border and the corner grip shows
    // (also on hover with other tools).
    const QColor accent = accentColor();
    if (m_d->editing) {
        QPen ring(accent);
        ring.setWidthF(2.0);
        ring.setCosmetic(true);
        gc.setPen(ring);
        gc.setBrush(Qt::NoBrush);
        gc.drawRect(box);
    } else if (m_d->hovered) {
        QPen ring(accent);
        ring.setWidthF(1.0);
        ring.setCosmetic(true);
        gc.setPen(ring);
        gc.setBrush(Qt::NoBrush);
        gc.drawRect(box);
    }
    if (m_d->editing || m_d->hovered) {
        // Three short diagonal lines in the bottom-right corner.
        QColor grip = textColor();
        grip.setAlphaF(0.55);
        QPen pen(grip);
        pen.setWidthF(1.2);
        pen.setCosmetic(true);
        pen.setCapStyle(Qt::RoundCap);
        gc.setPen(pen);
        const QPointF c = box.bottomRight() - QPointF(3.0, 3.0);
        for (int i = 1; i <= 3; ++i) {
            const qreal d = 3.0 * i;
            gc.drawLine(QPointF(c.x() - d, c.y()), QPointF(c.x(), c.y() - d));
        }
    }

    // The text: the note's own layout, or while editing the editor's
    // (same layout, plus caret and selection).
    QTextDocument *shown = doc;
    QTextCursor cursor;
    const bool editingView = m_d->editing && m_d->editView;
    if (editingView) {
        shown = m_d->editView->editDocument();
        cursor = m_d->editView->editCursor();
    }
    if (!m_d->editing || editingView) {
        const QMarginsF m = insets();
        const QRectF text(m.left(), m.top(), box.width() - m.left() - m.right(), box.height() - m.top() - m.bottom());
        gc.translate(text.topLeft());
        const QRectF clip(QPointF(0.0, 0.0), text.size() + QSizeF(0.0, 1.0));
        gc.setClipRect(clip.adjusted(-2.0, 0.0, 2.0, 0.0), Qt::IntersectClip);
        if (shown->isEmpty()) {
            QColor faded = textColor();
            faded.setAlphaF(0.45);
            gc.setPen(faded);
            gc.setFont(shown->defaultFont());
            gc.drawText(clip, Qt::AlignLeft | Qt::AlignTop, editingView ? i18n("Type a note...") : i18n("Note"));
        } else {
            QAbstractTextDocumentLayout::PaintContext context;
            context.palette = QApplication::palette();
            context.palette.setColor(QPalette::Text, textColor());
            context.clip = clip;
            if (editingView && cursor.hasSelection()) {
                QAbstractTextDocumentLayout::Selection selection;
                selection.cursor = cursor;
                QColor highlight = accent;
                highlight.setAlphaF(0.35);
                selection.format.setBackground(highlight);
                context.selections.append(selection);
            }
            shown->documentLayout()->draw(&gc, context);
        }
        if (editingView && m_d->editView->caretVisible()) {
            const QRectF caret = caretRect(shown, cursor);
            QPen pen(textColor());
            pen.setWidthF(1.5);
            pen.setCosmetic(true);
            gc.setPen(pen);
            gc.drawLine(caret.topLeft(), caret.bottomLeft());
        }
        if (!editingView && m_d->collapsed) {
            // "+3": how many more lines a collapsed note hides.
            const int hidden = hiddenLineCount(shown);
            if (hidden > 0) {
                QFont small = shown->defaultFont();
                small.setPixelSize(qMax(8, qRound(small.pixelSize() * 0.8)));
                gc.setFont(small);
                QColor faded = textColor();
                faded.setAlphaF(0.6);
                gc.setPen(faded);
                const QString label = QStringLiteral("+%1").arg(hidden);
                const qreal w = QFontMetricsF(small).horizontalAdvance(label) + 4.0;
                QRectF tag(text.width() - w, 0.0, w, QFontMetricsF(shown->defaultFont()).lineSpacing());
                QColor under = fillColor();
                under.setAlpha(qMax(under.alpha(), 200));
                gc.fillRect(tag, under);
                gc.drawText(tag, Qt::AlignRight | Qt::AlignVCenter, label);
            }
        }
    }
    gc.restore();
}

QColor GigaNote::accentColor()
{
    // The accent choice (Preferences > General) is applied to the palette's
    // highlight color by the theme manager.
    return QApplication::palette().color(QPalette::Highlight);
}

QRectF GigaNote::caretRect(QTextDocument *doc, const QTextCursor &cursor)
{
    doc->size(); // lays it out
    const QTextBlock block = cursor.isNull() ? doc->lastBlock() : cursor.block();
    const qreal fallback = QFontMetricsF(doc->defaultFont()).lineSpacing();
    if (!block.isValid() || !block.layout()) return QRectF(0.0, 0.0, 0.0, fallback);
    QTextLayout *layout = block.layout();
    const int rel = cursor.isNull() ? block.length() - 1 : cursor.position() - block.position();
    QTextLine line = layout->lineForTextPosition(rel);
    if (!line.isValid() && layout->lineCount() > 0) line = layout->lineAt(layout->lineCount() - 1);
    const QPointF origin = layout->position();
    if (!line.isValid()) return QRectF(origin.x(), origin.y(), 0.0, fallback);
    const qreal x = line.cursorToX(rel);
    return QRectF(origin.x() + x, origin.y() + line.y(), 0.0, line.height());
}

int GigaNote::hiddenLineCount(QTextDocument *doc)
{
    int lines = 0;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (b.layout()) lines += qMax(1, b.layout()->lineCount());
    }
    return qMax(0, lines - 1);
}

namespace
{
bool s_drawnOnTop = false;
}

void GigaNote::setDrawnOnTop(bool onTop)
{
    s_drawnOnTop = onTop;
}

void GigaNote::paint(QPainter &gc) const
{
    if (s_drawnOnTop) return; // GigaNotesDecoration draws it above the grid
    paintNote(gc, m_d->scale);
}

void GigaNote::paintOnTop(QPainter &gc) const
{
    paintNote(gc, m_d->scale);
}

void GigaNote::paintInRect(QPainter &gc, const QRectF &target) const
{
    if (target.isEmpty() || size().isEmpty()) return;
    // Uniform scale so the text is never stretched; the Board keeps the
    // note's proportions, so this fills the target.
    const qreal f = qMin(target.width() / size().width(), target.height() / size().height());
    gc.save();
    gc.setClipRect(target, Qt::IntersectClip);
    gc.translate(target.topLeft());
    gc.scale(f, f);
    paintNote(gc, m_d->scale);
    gc.restore();
}

// ---- saving ----------------------------------------------------------------------

QString GigaNote::xmlTagName()
{
    return QStringLiteral("giga-note");
}

void GigaNote::saveXml(QDomDocument &document, QDomElement &parentElement, int id)
{
    Q_UNUSED(id);
    QDomElement element = document.createElement(xmlTagName());

    const QSizeF &shapeSize = size();
    element.setAttribute("width", KisDomUtils::toString(shapeSize.width()));
    element.setAttribute("height", KisDomUtils::toString(shapeSize.height()));
    element.setAttribute("transform", SvgUtil::transformToString(transform()));
    element.setAttribute("opacity", KisDomUtils::toString(1.0 - transparency()));
    element.setAttribute("color", m_d->color.name(QColor::HexArgb));
    element.setAttribute("textSize", QString::number(m_d->textSize));
    element.setAttribute("collapsed", m_d->collapsed ? "true" : "false");
    element.setAttribute("style", QString::number(m_d->style));
    if (m_d->keepReadable) element.setAttribute("keepReadable", "true");
    element.setAttribute("scale", KisDomUtils::toString(m_d->scale));
    if (m_d->minHeight > 0.0) element.setAttribute("minHeight", KisDomUtils::toString(m_d->minHeight));

    // Same optional Board attributes as reference images.
    if (isOnBoard()) {
        element.setAttribute("giga-onBoard", "true");
    }
    const QRectF board = boardRect();
    if (board.isValid()) {
        element.setAttribute("giga-boardRect", QString("%1 %2 %3 %4")
                             .arg(KisDomUtils::toString(board.x()), KisDomUtils::toString(board.y()),
                                  KisDomUtils::toString(board.width()), KisDomUtils::toString(board.height())));
    }

    QDomElement text = document.createElement("html");
    text.appendChild(document.createTextNode(m_d->html));
    element.appendChild(text);

    parentElement.appendChild(element);
}

bool GigaNote::saveImage(KoStore *store) const
{
    Q_UNUSED(store);
    return true; // no picture to write
}

bool GigaNote::loadImage(KoStore *store)
{
    Q_UNUSED(store);
    return true; // no picture to read
}

GigaNote *GigaNote::fromXml(const QDomElement &elem)
{
    GigaNote *note = new GigaNote();
    note->m_d->scale = qMax<qreal>(1e-6, KisDomUtils::toDouble(elem.attribute("scale", "1")));
    const QColor color(elem.attribute("color"));
    if (color.isValid()) note->m_d->color = color;
    note->m_d->textSize = qBound<int>(Small, elem.attribute("textSize", "1").toInt(), Large);
    note->m_d->collapsed = elem.attribute("collapsed").toLower() == "true";
    note->m_d->keepReadable = elem.attribute("keepReadable").toLower() == "true";
    note->m_d->style = qBound<int>(Sticky, elem.attribute("style", "0").toInt(), Outline);
    note->m_d->minHeight = qMax<qreal>(0.0, KisDomUtils::toDouble(elem.attribute("minHeight", "0")));
    note->m_d->html = elem.firstChildElement("html").text();
    note->m_d->docDirty = true;

    const qreal width = KisDomUtils::toDouble(elem.attribute("width", "100"));
    const qreal height = KisDomUtils::toDouble(elem.attribute("height", "40"));
    note->KoShape::setSize(QSizeF(width, height));
    note->relayout();

    note->setTransformation(SvgTransformParser(elem.attribute("transform")).transform());
    note->setTransparency(1.0 - KisDomUtils::toDouble(elem.attribute("opacity", "1")));

    const QStringList boardRect = elem.attribute("giga-boardRect").split(' ', Qt::SkipEmptyParts);
    if (boardRect.size() == 4) {
        const QRectF r(KisDomUtils::toDouble(boardRect[0]), KisDomUtils::toDouble(boardRect[1]),
                       KisDomUtils::toDouble(boardRect[2]), KisDomUtils::toDouble(boardRect[3]));
        if (r.isValid()) note->setBoardRect(r);
    }
    note->setOnBoard(elem.attribute("giga-onBoard").toLower() == "true" && note->boardRect().isValid());
    return note;
}

// ---- presets, global options -----------------------------------------------------------

QVector<QColor> GigaNote::presetColors()
{
    return {QColor(255, 230, 128), QColor(255, 182, 200), QColor(189, 232, 165),
            QColor(168, 212, 255), QColor(213, 189, 255), QColor(212, 212, 212)};
}

QStringList GigaNote::presetColorNames()
{
    return {i18nc("note color", "Yellow"), i18nc("note color", "Pink"), i18nc("note color", "Green"),
            i18nc("note color", "Blue"), i18nc("note color", "Purple"), i18nc("note color", "Gray")};
}

QColor GigaNote::defaultColor()
{
    return presetColors().first();
}

bool GigaNote::notesShown()
{
    if (!s_shownLoaded) {
        KisConfig cfg(true);
        s_shown = cfg.readEntry<bool>(CONFIG_SHOWN, true);
        s_shownLoaded = true;
    }
    return s_shown;
}

void GigaNote::setNotesShown(bool shown, KisReferenceImagesLayer *onlyLayer)
{
    s_shown = shown;
    s_shownLoaded = true;
    {
        KisConfig cfg(false);
        cfg.writeEntry<bool>(CONFIG_SHOWN, shown);
    }

    QVector<KisReferenceImagesLayer *> layers;
    if (onlyLayer) {
        layers.append(onlyLayer);
    } else {
        Q_FOREACH (QPointer<KisDocument> document, KisPart::instance()->documents()) {
            if (document && document->referenceImagesLayer()) layers.append(document->referenceImagesLayer().data());
        }
    }
    for (KisReferenceImagesLayer *layer : layers) {
        for (GigaNote *note : notesOf(layer)) {
            note->update();
            if (!shown && layer->shapeManager()) layer->shapeManager()->selection()->deselect(note);
            note->setOnBoard(note->isOnBoard()); // re-applies the visibility
            note->update();
        }
    }
}

bool GigaNote::hiddenOnCanvas() const
{
    return !notesShown();
}

QVector<GigaNote *> GigaNote::notesOf(KisReferenceImagesLayer *layer)
{
    QVector<GigaNote *> notes;
    if (!layer) return notes;
    for (KisReferenceImage *image : layer->referenceImages()) {
        if (image->isNote()) notes.append(static_cast<GigaNote *>(image));
    }
    return notes;
}
