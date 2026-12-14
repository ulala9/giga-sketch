/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaDrawingTimerDock.h"

#include <algorithm>

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidgetAction>

#include <klocalizedstring.h>

#include <kis_icon_utils.h>

#include <GigaDrawingTimer.h>

namespace
{
constexpr int MAX_ROWS = 15; // per section, the rest is added up
constexpr int LIST_REFRESH_MS = 2000;
enum Scope { Session, Today, AllTime };
enum Role { SectionId = Qt::UserRole };

QString clockText(qint64 ms)
{
    const qint64 s = ms / 1000;
    return QStringLiteral("%1:%2:%3")
        .arg(s / 3600)
        .arg(s / 60 % 60, 2, 10, QLatin1Char('0'))
        .arg(s % 60, 2, 10, QLatin1Char('0'));
}

QString shortText(qint64 ms)
{
    const int s = int(ms / 1000);
    if (s < 60) return i18nc("duration, seconds", "%1 s", s);
    if (s < 3600) return i18nc("duration, minutes", "%1 min", s / 60);
    return i18nc("duration, hours and minutes", "%1 h %2 min", s / 3600, s / 60 % 60);
}

QString strokesText(int strokes)
{
    return strokes > 0 ? i18ncp("drawing timer", "%1 stroke", "%1 strokes", strokes) : QString();
}

QTreeWidgetItem *addRow(QTreeWidgetItem *parent, const QString &name, const QString &middle, const QString &value)
{
    QTreeWidgetItem *row = new QTreeWidgetItem(parent, {name, middle, value});
    row->setToolTip(0, name);
    row->setTextAlignment(1, int(Qt::AlignRight | Qt::AlignVCenter));
    row->setTextAlignment(2, int(Qt::AlignRight | Qt::AlignVCenter));
    return row;
}

void addItems(QTreeWidgetItem *parent, QList<GigaDrawingTimer::Item> items, bool strokes)
{
    std::stable_sort(items.begin(), items.end(),
                     [](const GigaDrawingTimer::Item &a, const GigaDrawingTimer::Item &b) { return a.ms > b.ms; });
    GigaDrawingTimer::Item rest;
    for (int i = 0; i < items.size(); ++i) {
        // (a single leftover row gets its own line)
        if (i >= MAX_ROWS && items.size() > MAX_ROWS + 1) {
            rest.ms += items[i].ms;
            rest.strokes += items[i].strokes;
            continue;
        }
        addRow(parent, items[i].name, strokes ? strokesText(items[i].strokes) : QString(), shortText(items[i].ms));
    }
    if (items.size() > MAX_ROWS + 1) {
        addRow(parent, i18nc("drawing timer: rows added up", "%1 others", int(items.size()) - MAX_ROWS),
               strokes ? strokesText(rest.strokes) : QString(), shortText(rest.ms));
    }
}
} // namespace

GigaDrawingTimerDock::GigaDrawingTimerDock()
    : QDockWidget(i18nc("@title:window panel name", "Drawing Timer"))
{
    GigaDrawingTimer *timer = GigaDrawingTimer::instance();

    // --- Settings (gear button, or right-click on the clock)
    m_settings = new QMenu(this);
    {
        QWidget *row = new QWidget(m_settings);
        QHBoxLayout *layout = new QHBoxLayout(row);
        layout->setContentsMargins(8, 4, 8, 4);
        QLabel *label = new QLabel(i18nc("@label:spinbox", "Pause after"), row);
        m_pause = new QSpinBox(row);
        m_pause->setObjectName(QStringLiteral("gigaTimerPause"));
        m_pause->setRange(1, 600);
        m_pause->setSuffix(i18nc("suffix: seconds without drawing", " s without drawing"));
        m_pause->setValue(timer->pauseSeconds());
        label->setBuddy(m_pause);
        layout->addWidget(label);
        layout->addWidget(m_pause);
        QWidgetAction *action = new QWidgetAction(m_settings);
        action->setDefaultWidget(row);
        m_settings->addAction(action);
        connect(m_pause, QOverload<int>::of(&QSpinBox::valueChanged), timer, &GigaDrawingTimer::setPauseSeconds);
    }

    auto toolButton = [this](QWidget *parent, const char *icon, const QString &tip) {
        QToolButton *b = new QToolButton(parent);
        b->setIcon(KisIconUtils::loadIcon(QLatin1String(icon)));
        b->setToolTip(tip);
        b->setAutoRaise(true);
        return b;
    };

    // --- Clock
    QWidget *clockPage = new QWidget(this);
    clockPage->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(clockPage, &QWidget::customContextMenuRequested, this, [this, clockPage](const QPoint &pos) {
        m_settings->popup(clockPage->mapToGlobal(pos));
    });

    m_clock = new QLabel(clockPage);
    m_clock->setObjectName(QStringLiteral("gigaTimerClock"));
    m_clock->setAlignment(Qt::AlignCenter);
    QFont font = m_clock->font();
    if (font.pointSizeF() > 0) {
        font.setPointSizeF(font.pointSizeF() * 2.2);
    } else {
        font.setPixelSize(qRound(font.pixelSize() * 2.2));
    }
    m_clock->setFont(font);

    m_status = new QLabel(clockPage);
    m_status->setObjectName(QStringLiteral("gigaTimerStatus"));
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setForegroundRole(QPalette::PlaceholderText);

    m_startStop = new QPushButton(clockPage);
    m_startStop->setObjectName(QStringLiteral("gigaTimerStartStop"));
    m_reset = new QPushButton(i18nc("@action:button drawing timer", "Reset"), clockPage);
    m_reset->setObjectName(QStringLiteral("gigaTimerReset"));
    m_reset->setToolTip(i18n("Start a new session from zero. Today and All Time keep their totals."));
    QToolButton *gear = toolButton(clockPage, "configure", i18n("Auto-pause time"));
    QToolButton *list = toolButton(clockPage, "view-list-details", i18n("Where the time went: brushes, layers, tools..."));
    list->setObjectName(QStringLiteral("gigaTimerDetails"));

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->setSpacing(4);
    buttons->addWidget(m_startStop, 1);
    buttons->addWidget(m_reset, 1);
    buttons->addWidget(gear);
    buttons->addWidget(list);

    QVBoxLayout *clockLayout = new QVBoxLayout(clockPage);
    clockLayout->setContentsMargins(6, 4, 6, 6);
    clockLayout->setSpacing(2);
    clockLayout->addStretch(1);
    clockLayout->addWidget(m_clock);
    clockLayout->addWidget(m_status);
    clockLayout->addSpacing(4);
    clockLayout->addLayout(buttons);
    clockLayout->addStretch(1);

    // --- Listing
    QWidget *listPage = new QWidget(this);
    QToolButton *back = toolButton(listPage, "arrow-left", i18n("Back to the clock"));
    back->setObjectName(QStringLiteral("gigaTimerBack"));
    m_scope = new QComboBox(listPage);
    m_scope->setObjectName(QStringLiteral("gigaTimerScope"));
    m_scope->addItem(i18nc("drawing timer listing", "This Session"));
    m_scope->addItem(i18nc("drawing timer listing", "Today"));
    m_scope->addItem(i18nc("drawing timer listing", "All Time"));

    m_list = new QTreeWidget(listPage);
    m_list->setObjectName(QStringLiteral("gigaTimerList"));
    m_list->setColumnCount(3);
    m_list->setHeaderHidden(true);
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setIndentation(12);
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    m_list->setFocusPolicy(Qt::NoFocus); // keys stay with the canvas
    m_list->setUniformRowHeights(true);
    m_list->setTextElideMode(Qt::ElideMiddle);
    m_list->setMinimumHeight(60);
    m_list->header()->setMinimumSectionSize(10);
    m_list->header()->setStretchLastSection(false);
    m_list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_list->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    QHBoxLayout *top = new QHBoxLayout();
    top->setSpacing(4);
    top->addWidget(back);
    top->addWidget(m_scope, 1);
    QVBoxLayout *listLayout = new QVBoxLayout(listPage);
    listLayout->setContentsMargins(4, 4, 4, 4);
    listLayout->setSpacing(4);
    listLayout->addLayout(top);
    listLayout->addWidget(m_list, 1);

    m_pages = new QStackedWidget(this);
    m_pages->addWidget(clockPage);
    m_pages->addWidget(listPage);
    setWidget(m_pages);

    connect(m_startStop, &QPushButton::clicked, this, [timer]() {
        if (timer->state() == GigaDrawingTimer::Stopped) {
            timer->start();
        } else {
            timer->stop();
        }
    });
    connect(m_reset, &QPushButton::clicked, timer, &GigaDrawingTimer::reset);
    connect(gear, &QToolButton::clicked, this, [this, gear]() {
        m_settings->popup(gear->mapToGlobal(QPoint(0, gear->height())));
    });
    connect(list, &QToolButton::clicked, this, [this]() { showDetails(true); });
    connect(back, &QToolButton::clicked, this, [this]() { showDetails(false); });
    connect(m_scope, QOverload<int>::of(&QComboBox::activated), this, [this]() { fillList(); });
    connect(m_list, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem *item) {
        m_collapsed.insert(item->data(0, SectionId).toString());
    });
    connect(m_list, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem *item) {
        m_collapsed.remove(item->data(0, SectionId).toString());
    });
    connect(timer, &GigaDrawingTimer::changed, this, &GigaDrawingTimerDock::refresh);

    refreshClock();
}

void GigaDrawingTimerDock::showEvent(QShowEvent *event)
{
    QDockWidget::showEvent(event);
    refreshClock();
    if (m_pages->currentIndex() == 1) fillList();
}

void GigaDrawingTimerDock::showDetails(bool on)
{
    if (on) fillList();
    m_pages->setCurrentIndex(on ? 1 : 0);
}

void GigaDrawingTimerDock::refresh()
{
    if (!isVisible()) return; // showEvent catches up
    refreshClock();
    if (m_pages->currentIndex() != 1) return;
    // While drawing, every other second is plenty
    if (GigaDrawingTimer::instance()->state() == GigaDrawingTimer::Counting
        && m_listAge.isValid() && m_listAge.elapsed() < LIST_REFRESH_MS) {
        return;
    }
    fillList();
}

void GigaDrawingTimerDock::refreshClock()
{
    GigaDrawingTimer *timer = GigaDrawingTimer::instance();
    const GigaDrawingTimer::State state = timer->state();
    m_clock->setText(clockText(timer->session().ms));
    m_clock->setForegroundRole(state == GigaDrawingTimer::Counting ? QPalette::WindowText : QPalette::PlaceholderText);
    m_status->setText(state == GigaDrawingTimer::Counting ? i18nc("drawing timer state", "Drawing")
                      : state == GigaDrawingTimer::Paused ? i18nc("drawing timer state", "Paused, draw to continue")
                                                          : i18nc("drawing timer state", "Stopped"));
    m_startStop->setText(state == GigaDrawingTimer::Stopped ? i18nc("@action:button drawing timer", "Start")
                                                            : i18nc("@action:button drawing timer", "Stop"));
    m_reset->setEnabled(timer->session().ms > 0);
    if (m_pause->value() != timer->pauseSeconds()) {
        QSignalBlocker blocker(m_pause);
        m_pause->setValue(timer->pauseSeconds());
    }
}

QTreeWidgetItem *GigaDrawingTimerDock::addSection(const QString &id, const QString &title)
{
    QTreeWidgetItem *section = new QTreeWidgetItem(m_list, {title});
    section->setData(0, SectionId, id);
    QFont font = m_list->font();
    font.setBold(true);
    section->setFont(0, font);
    return section;
}

void GigaDrawingTimerDock::fillList()
{
    m_listAge.start();
    GigaDrawingTimer *timer = GigaDrawingTimer::instance();
    const int scope = m_scope->currentIndex();
    const GigaDrawingTimer::Tally &tally = scope == Session ? timer->session()
        : scope == Today                                    ? timer->today()
                                                            : timer->total();

    const int scroll = m_list->verticalScrollBar()->value();
    QSignalBlocker blocker(m_list);
    m_list->setUpdatesEnabled(false);
    m_list->clear();

    QTreeWidgetItem *summary = addSection(QStringLiteral("summary"), i18nc("drawing timer listing", "Summary"));
    addRow(summary, i18nc("drawing timer listing", "Time drawing"), QString(), shortText(tally.ms));
    addRow(summary, i18nc("drawing timer listing", "Strokes"), QString(), QLocale().toString(tally.strokes));
    addRow(summary, i18nc("drawing timer listing", "Undos"), QString(), QLocale().toString(tally.undos));
    addRow(summary, i18nc("drawing timer listing", "Longest without a pause"), QString(), shortText(tally.longest));

    if (!tally.brushes.isEmpty()) {
        addItems(addSection(QStringLiteral("brushes"), i18nc("drawing timer listing", "Brushes")),
                 tally.brushes.values(), true);
    }

    if (!tally.layers.isEmpty()) {
        QMap<QString, QList<GigaDrawingTimer::Item>> byDocument;
        QMap<QString, GigaDrawingTimer::Item> documents;
        for (const GigaDrawingTimer::Item &layer : tally.layers) {
            byDocument[layer.document] << layer;
            GigaDrawingTimer::Item &doc = documents[layer.document];
            doc.name = layer.document;
            doc.ms += layer.ms;
            doc.strokes += layer.strokes;
        }
        addItems(addSection(QStringLiteral("documents"), i18nc("drawing timer listing", "Documents")),
                 documents.values(), true);

        // One group per document, the most drawn on first
        QList<GigaDrawingTimer::Item> order = documents.values();
        std::stable_sort(order.begin(), order.end(),
                         [](const GigaDrawingTimer::Item &a, const GigaDrawingTimer::Item &b) { return a.ms > b.ms; });
        for (int i = 0; i < order.size() && i < MAX_ROWS; ++i) {
            const QString name = order[i].name;
            QTreeWidgetItem *section = addSection(QStringLiteral("layers/") + name,
                                                  i18nc("drawing timer listing, %1: document", "Layers in %1", name));
            section->setToolTip(0, name);
            addItems(section, byDocument.value(name), false);
        }
    }

    if (!tally.tools.isEmpty()) {
        addItems(addSection(QStringLiteral("tools"), i18nc("drawing timer listing", "Tools")), tally.tools.values(), false);
    }

    if (scope == AllTime) {
        QTreeWidgetItem *days = addSection(QStringLiteral("days"), i18nc("drawing timer listing", "Last 7 Days"));
        const QDate today = QDate::currentDate();
        for (int i = 0; i < 7; ++i) {
            const QDate date = today.addDays(-i);
            const qint64 ms = timer->dayMs(date);
            addRow(days, QLocale().toString(date, QStringLiteral("ddd, MMM d")), QString(),
                   ms > 0 ? shortText(ms) : QStringLiteral("–"));
        }
        const QList<GigaDrawingTimer::Summary> &past = timer->pastSessions();
        if (!past.isEmpty()) {
            QTreeWidgetItem *sessions = addSection(QStringLiteral("sessions"), i18nc("drawing timer listing", "Past Sessions"));
            for (int i = 0; i < past.size() && i < MAX_ROWS; ++i) {
                addRow(sessions, QLocale().toString(past[i].start, QStringLiteral("ddd, MMM d, HH:mm")),
                       strokesText(past[i].strokes), shortText(past[i].ms));
            }
        }
    }

    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        QTreeWidgetItem *section = m_list->topLevelItem(i);
        section->setFirstColumnSpanned(true);
        section->setExpanded(!m_collapsed.contains(section->data(0, SectionId).toString()));
    }
    m_list->setUpdatesEnabled(true);
    m_list->doItemsLayout();
    m_list->verticalScrollBar()->setValue(scroll);
}
