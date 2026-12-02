/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaDocumentTabs.h"

#include <QAbstractButton>
#include <QEvent>
#include <QHelpEvent>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QPainter>
#include <QTabBar>
#include <QVBoxLayout>

#include <klocalizedstring.h>

#include "KisDocument.h"
#include "KisView.h"
#include "kis_config.h"
#include "kis_image.h"

namespace
{
const char kConfigKey[] = "gigaDocumentTabs";
constexpr int kPreviewMax = 220;   ///< px, longest side of the hover picture
constexpr int kPreviewDelayMs = 450;
} // namespace

/**
 * Per-tab button on the right: a dot for unsaved changes, × when the tab is
 * current or hovered, × with a light background when the button itself is
 * hovered. Takes the place of Qt's close button (kept, hidden, and put back
 * when the preference is turned off).
 */
class GigaDocumentTabs::CloseButton : public QAbstractButton
{
public:
    CloseButton(QMdiSubWindow *subWindow, QWidget *originalButton, QWidget *parent)
        : QAbstractButton(parent)
        , m_subWindow(subWindow)
        , m_original(originalButton)
    {
        setObjectName(QStringLiteral("GigaTabCloseButton"));
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::ArrowCursor);
        setToolTip(i18n("Close"));
        setAttribute(Qt::WA_Hover);
        resize(sizeHint());
        connect(this, &QAbstractButton::clicked, this, [this]() {
            if (m_subWindow) m_subWindow->close();
        });
        if (KisDocument *doc = document()) {
            connect(doc, &KisDocument::modified, this, [this](bool) { update(); });
        }
    }

    QSize sizeHint() const override { return QSize(16, 16); }

    KisDocument *document() const
    {
        KisView *view = m_subWindow ? qobject_cast<KisView *>(m_subWindow->widget()) : nullptr;
        return view ? view->document() : nullptr;
    }
    bool modified() const
    {
        KisDocument *doc = document();
        return doc && doc->isModified();
    }
    QMdiSubWindow *subWindow() const { return m_subWindow; }
    QWidget *original() const { return m_original; }

    void setTabHot(bool hot)
    {
        if (hot == m_tabHot) return;
        m_tabHot = hot;
        update();
    }
    bool tabHot() const { return m_tabHot; }

    /// What it draws now: 0 nothing, 1 dot, 2 ×.
    int shown() const
    {
        if (underMouse()) return 2;
        if (modified()) return 1;
        return m_tabHot ? 2 : 0;
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
        const QColor fg = palette().color(QPalette::WindowText);
        switch (shown()) {
        case 1: { // unsaved changes
            p.setPen(Qt::NoPen);
            p.setBrush(fg);
            p.drawEllipse(r.center(), 3.5, 3.5);
            break;
        }
        case 2: {
            if (underMouse()) {
                QColor bg = fg;
                bg.setAlpha(isDown() ? 70 : 40);
                p.setPen(Qt::NoPen);
                p.setBrush(bg);
                p.drawRoundedRect(r, 3, 3);
            }
            QPen pen(fg, 1.3);
            pen.setCapStyle(Qt::RoundCap);
            p.setPen(pen);
            const QRectF x = r.adjusted(4, 4, -4, -4);
            p.drawLine(x.topLeft(), x.bottomRight());
            p.drawLine(x.topRight(), x.bottomLeft());
            break;
        }
        default:
            break;
        }
    }
    bool event(QEvent *e) override
    {
        if (e->type() == QEvent::HoverEnter || e->type() == QEvent::HoverLeave) update();
        return QAbstractButton::event(e);
    }

private:
    QPointer<QMdiSubWindow> m_subWindow;
    QPointer<QWidget> m_original;
    bool m_tabHot {false};
};

bool GigaDocumentTabs::enabled()
{
    return KisConfig(true).readEntry<bool>(kConfigKey, true);
}

void GigaDocumentTabs::setEnabled(bool on)
{
    KisConfig(false).writeEntry<bool>(kConfigKey, on);
}

GigaDocumentTabs::GigaDocumentTabs(QMdiArea *mdiArea, QObject *parent)
    : QObject(parent)
    , m_mdiArea(mdiArea)
{
    m_previewTimer.setSingleShot(true);
    m_previewTimer.setInterval(kPreviewDelayMs);
    connect(&m_previewTimer, &QTimer::timeout, this, [this]() { showPreview(m_hovered); });
}

QMdiSubWindow *GigaDocumentTabs::subWindowAt(int index) const
{
    if (!m_mdiArea || index < 0) return nullptr;
    // QMdiArea keeps its creation-order list in the tabs' order (it follows tab moves).
    const QList<QMdiSubWindow *> windows = m_mdiArea->subWindowList(QMdiArea::CreationOrder);
    return index < windows.size() ? windows.at(index) : nullptr;
}

QWidget *GigaDocumentTabs::closeButton(int index) const
{
    return m_tabBar ? m_tabBar->tabButton(index, QTabBar::RightSide) : nullptr;
}

void GigaDocumentTabs::sync()
{
    if (!m_mdiArea) return;
    QTabBar *bar = nullptr;
    for (QObject *child : m_mdiArea->children()) {
        if ((bar = qobject_cast<QTabBar *>(child))) break;
    }
    if (bar != m_tabBar) {
        if (m_tabBar) m_tabBar->removeEventFilter(this);
        m_tabBar = bar;
        if (bar) {
            bar->installEventFilter(this);
            bar->setMouseTracking(true);
            connect(bar, &QTabBar::currentChanged, this, [this]() { setHoveredTab(m_hovered); });
            connect(bar, &QTabBar::tabMoved, this, [this]() { QTimer::singleShot(0, this, &GigaDocumentTabs::sync); });
        }
    }
    if (!m_tabBar) return;

    const bool on = enabled();
    for (int i = 0; i < m_tabBar->count(); ++i) {
        QWidget *current = m_tabBar->tabButton(i, QTabBar::RightSide);
        CloseButton *mine = dynamic_cast<CloseButton *>(current);
        QMdiSubWindow *sub = subWindowAt(i);
        if (!on) {
            if (mine) {
                QWidget *original = mine->original();
                m_tabBar->setTabButton(i, QTabBar::RightSide, original);
                if (original) original->show();
                mine->deleteLater();
            }
            continue;
        }
        if (mine && mine->subWindow() == sub) continue;
        QWidget *original = mine ? mine->original() : current;
        if (mine) mine->deleteLater();
        CloseButton *button = new CloseButton(sub, original, m_tabBar);
        m_tabBar->setTabButton(i, QTabBar::RightSide, button);
        if (original) original->hide();
    }
    setHoveredTab(m_hovered);
}

void GigaDocumentTabs::setHoveredTab(int index)
{
    m_hovered = index;
    if (!m_tabBar) return;
    for (int i = 0; i < m_tabBar->count(); ++i) {
        if (CloseButton *b = dynamic_cast<CloseButton *>(m_tabBar->tabButton(i, QTabBar::RightSide))) {
            b->setTabHot(i == index || i == m_tabBar->currentIndex());
        }
    }
}

void GigaDocumentTabs::showPreview(int index)
{
    QMdiSubWindow *sub = subWindowAt(index);
    KisView *view = sub ? qobject_cast<KisView *>(sub->widget()) : nullptr;
    KisDocument *doc = view ? view->document() : nullptr;
    if (!m_tabBar || !doc || !doc->image() || !enabled()) {
        hidePreview();
        return;
    }
    if (!m_preview) {
        m_preview = new QFrame(m_tabBar->window(), Qt::ToolTip | Qt::FramelessWindowHint);
        m_preview->setObjectName(QStringLiteral("GigaTabPreview"));
        m_preview->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_preview->setStyleSheet(QStringLiteral(
            "#GigaTabPreview { background: rgb(36, 36, 38); border: 1px solid rgba(255, 255, 255, 45); border-radius: 6px; }"
            "#GigaTabPreview QLabel { color: #e8e8e8; background: transparent; }"));
        QVBoxLayout *layout = new QVBoxLayout(m_preview);
        layout->setContentsMargins(8, 8, 8, 6);
        layout->setSpacing(5);
        m_previewImage = new QLabel(m_preview);
        m_previewImage->setAlignment(Qt::AlignCenter);
        m_previewText = new QLabel(m_preview);
        layout->addWidget(m_previewImage);
        layout->addWidget(m_previewText);
    }
    // Krita's own preview: the projection's cached thumbnail, scaled (cheap).
    const QPixmap picture = doc->generatePreview(QSize(kPreviewMax, kPreviewMax));
    m_previewImage->setPixmap(picture);
    const QRect bounds = doc->image()->bounds();
    QString name = doc->caption();
    if (name.isEmpty()) name = i18n("Untitled");
    m_previewText->setText(i18nc("tab preview: name, then width x height", "%1\n%2 × %3 px%4", name,
                                 bounds.width(), bounds.height(),
                                 doc->isModified() ? QStringLiteral(" · ") + i18n("unsaved changes") : QString()));
    m_preview->adjustSize();
    const QRect tab = m_tabBar->tabRect(index);
    m_preview->move(m_tabBar->mapToGlobal(QPoint(tab.left(), tab.bottom() + 4)));
    m_preview->show();
    m_preview->raise();
    m_previewIndex = index;
}

void GigaDocumentTabs::hidePreview()
{
    m_previewTimer.stop();
    m_previewIndex = -1;
    if (m_preview) m_preview->hide();
}

bool GigaDocumentTabs::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_tabBar && m_tabBar) {
        switch (event->type()) {
        case QEvent::MouseMove:
        case QEvent::HoverMove: {
            const QPoint pos = m_tabBar->mapFromGlobal(QCursor::pos());
            const int index = m_tabBar->tabAt(pos);
            if (index != m_hovered) {
                setHoveredTab(index);
                hidePreview();
                if (index >= 0 && m_tabBar->count() > 1 && enabled()) m_previewTimer.start();
            }
            break;
        }
        case QEvent::Leave:
            setHoveredTab(-1);
            hidePreview();
            break;
        case QEvent::MouseButtonPress:
        case QEvent::Wheel:
        case QEvent::Hide:
            hidePreview();
            break;
        case QEvent::ToolTip:
            // Our picture replaces the plain text tooltip.
            if (enabled() && m_tabBar->count() > 1) return true;
            break;
        default:
            break;
        }
    }
    return QObject::eventFilter(watched, event);
}
